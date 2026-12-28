// AWARE — Emergency Vehicle (Ambulance) Unit — COMPLETE
// Built 2026-11-21. Decision Engine stays WITH the ambulance (user decision
// 2026-11-21): a Raspberry Pi on the ambulance runs the Python Decision
// Engine; this ESP32 is the ambulance's radio + sensors + display + auth.
// The Pi and the ESP32 are ONE unit (the ambulance), so they talk by a
// USB cable, Serial 115200, JSON lines. All links to OTHER units are
// wireless only: ESP-NOW to the Signal Controller / vehicles.
//
// WHAT THIS UNIT DOES, IN ORDER:
//   1. Toggle + keypad auth — emergency only, nothing moves without it.
//   2. GPS (NEO-6M) + IMU (MPU6050) — position, speed, moving/still.
//   3. Sends position + auth to the Pi (USB serial, JSON, every 500 ms).
//   4. Receives the Pi's decision (USB serial, JSON) and broadcasts it
//      by ESP-NOW to the Signal Controller, which drives the lights and
//      warns V1/V2/V3. This ESP32 never decides a junction state itself.
//   5. OLED shows the state, in large text.
//
// FINAL PINS — use exactly these, no changes (standing rule 2026-11-19):
//   OLED 0.96" SSD1306: GND->GND, VDD->3V3, SCK->GPIO 22, SDA->GPIO 21, 0x3C
//   MPU6050: GND->GND, VCC->3V3, SCL->GPIO 22, SDA->GPIO 21, 0x68 (same bus)
//   GPS NEO-6M: VCC->3V3, GND->GND, TX->GPIO 16 (ESP32 RX), RX->GPIO 17 (ESP32 TX)
//   Keypad 4x4: Rows R1-R4 -> GPIO 13, 12, 14, 27
//              Cols C1-C4 -> GPIO 26, 25, 33, 32
//   Toggle SPST (latching): one pin -> GPIO 4, other pin -> GND,
//              INPUT_PULLUP, no resistor, ON = switch closed = GPIO 4 LOW
//   TX LED: onboard LED, GPIO 2 (flashes 40 ms per ESP-NOW send)
//   Pi link: USB cable, Pi <-> ESP32, Serial 115200
//   Serial Monitor: 115200
//
// LIBRARIES (Arduino IDE > Tools > Manage Libraries):
//   Keypad by Mark Stanley, Adafruit SSD1306, Adafruit GFX, TinyGPSPlus
// BOARD: ESP32 Dev Module. Upload, then open Serial Monitor at 115200.
//
// TEST CODE is 0000 — TEST ONLY. Set your own 4-digit code before any demo.
// FLOW — FINAL:
//   Toggle OFF: SYSTEM OFF, no beacons, no decisions.
//   Toggle ON alone: ENTER PIN, no emergency.
//   Toggle ON + correct code + #: EMERGENCY ACTIVE.
//   Wrong code: no activation. 3 wrong in a row: locked 10 s.
//   Toggle OFF, or 45 s after activation: EMERGENCY ENDED — NORMAL.
//   Pi link lost > 5 s: OLED "PI LINK LOST", no decision broadcast.
//   GPS no fix: position is sent as 0.0 / 0.0, speed 0, sats 0 — the Pi
//   uses the simulator route (0 m, 10 m/s) only in --test mode, never
//   as a real position. Never claim a simulated position is a GPS fix.

#include <WiFi.h>
#include <esp_now.h>
#include <TinyGPSPlus.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>

// ---------- FINAL CONFIG ----------
const char SECRET_CODE[] = "0000";          // TEST ONLY — set your own
const int TOGGLE_PIN = 4;
const int TX_LED_PIN = 2;                   // onboard LED
const int GPS_RX_PIN = 16;                  // GPS TX -> ESP32 GPIO 16
const int GPS_TX_PIN = 17;                  // GPS RX -> ESP32 GPIO 17
const unsigned long ACTIVE_TIMEOUT_MS = 45000;
const unsigned long LOCKOUT_MS = 10000;
const unsigned long PI_STALE_MS = 5000;
const unsigned long BEACON_MS = 500;

// Keypad
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {{'1','2','3','A'},{'4','5','6','B'},
                         {'7','8','9','C'},{'*','0','#','D'}};
byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 32};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// OLED + IMU (shared I2C bus, SDA 21 / SCL 22)
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
TinyGPSPlus gps;
uint8_t broadcastAddr[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};

// ESP-NOW decision packet — MUST match the Signal Controller's struct.
// type 1 = ambulance beacon, type 10 = Pi decision. check = FNV-1a
// over DEMO_SECRET + packet bytes before "check" (same as Wokwi builds).
struct __attribute__((packed)) BeaconPacket {
  uint8_t type; uint16_t seq; float lat; float lon;
  uint8_t speedMs; uint8_t sats; uint16_t check;
};
struct __attribute__((packed)) DecisionPacket {
  uint8_t type;           // 10
  uint8_t i1, i2, i3;     // 0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE, 4 RELEASE
  uint8_t alertV1, alertV2; // 1 = ALERT, 0 = no alert (V3 never alerted)
  uint16_t check;
};
const char DEMO_SECRET[] = "AWARE-DEMO-KEY";
uint16_t integrityHash(const uint8_t *data, size_t len) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < sizeof(DEMO_SECRET) - 1; i++) {
    h ^= (uint8_t)DEMO_SECRET[i]; h *= 16777619u;
  }
  for (size_t i = 0; i < len; i++) { h ^= data[i]; h *= 16777619u; }
  return (uint16_t)(h ^ (h >> 16));
}

// ---------- STATE ----------
enum UnitState { DISARMED, AWAIT_PIN, ACTIVE, LOCKOUT };
UnitState state = DISARMED;
String entered = "";
int wrongCount = 0;
unsigned long lockUntil = 0, activeSince = 0;
unsigned long lastBeacon = 0, lastPiDecision = 0, lastImu = 0;
bool piLinked = false, imuMoving = false;
uint16_t beaconSeq = 0;
uint8_t decI1 = 0, decI2 = 0, decI3 = 0, decV1 = 0, decV2 = 0;
char piLine[256]; int piLen = 0;

void imuInit() {
  Wire.beginTransmission(0x68); Wire.write(0x6B); Wire.write(0x00);
  Wire.endTransmission();
}
bool imuReadMoving() {
  Wire.beginTransmission(0x68); Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(0x68, 6, true);
  if (Wire.available() < 6) return imuMoving;
  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();
  long mag = labs(ax) + labs(ay) + labs(az);
  return labs(mag - 16384) > 2500;
}
const char* stateName(uint8_t s) {
  switch (s) { case 1: return "MONITOR"; case 2: return "PREPARE";
    case 3: return "ACTIVE"; case 4: return "RELEASE"; default: return "NORMAL"; }
}
void oledShow() {
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1); oled.setCursor(0, 0);
  oled.println("AWARE AMBULANCE"); oled.println("----------------");
  oled.setTextSize(2);
  if (state == DISARMED) { oled.println("SYSTEM"); oled.println("OFF"); }
  else if (state == AWAIT_PIN) {
    oled.println("ENTER PIN:"); for (int i = 0; i < (int)entered.length(); i++) oled.print("*");
    oled.println(); oled.setTextSize(1);
    oled.print("GPS sats: "); oled.println(gps.satellites.value());
  } else if (state == LOCKOUT) {
    oled.println("LOCKED OUT"); oled.setTextSize(1);
    oled.print("Wait "); oled.print((lockUntil - millis()) / 1000 + 1); oled.println(" s");
  } else { // ACTIVE
    oled.println("!!EMERGENCY!!"); oled.setTextSize(1);
    oled.print("I1:"); oled.print(stateName(decI1));
    oled.print(" I2:"); oled.print(stateName(decI2));
    oled.print(" I3:"); oled.println(stateName(decI3));
    if (gps.location.isValid()) {
      oled.print("Lat "); oled.println(gps.location.lat(), 5);
      oled.print("Lon "); oled.println(gps.location.lng(), 5);
      oled.print("Speed "); oled.print(gps.speed.mps(), 1); oled.println(" m/s");
    } else oled.println("GPS: no fix yet");
    oled.print("IMU: "); oled.println(imuMoving ? "MOVING" : "still");
    oled.print("Seq "); oled.println(beaconSeq);
    if (!piLinked) oled.println("PI LINK LOST");
  }
  oled.display();
}
void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("[ESP-NOW] seq "); Serial.print(beaconSeq);
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? " delivered" : " FAILED");
}
void sendBeacon() {
  BeaconPacket p; p.type = 1; p.seq = ++beaconSeq;
  p.lat = gps.location.isValid() ? (float)gps.location.lat() : 0.0f;
  p.lon = gps.location.isValid() ? (float)gps.location.lng() : 0.0f;
  p.speedMs = gps.speed.isValid() ? (uint8_t)gps.speed.mps() : 0;
  p.sats = gps.satellites.isValid() ? (uint8_t)gps.satellites.value() : 0;
  p.check = integrityHash((uint8_t*)&p, sizeof(p) - sizeof(p.check));
  esp_now_send(broadcastAddr, (uint8_t*)&p, sizeof(p));
  // Decision packet (Pi's decision, forwarded by this ESP32)
  DecisionPacket d; d.type = 10; d.i1 = decI1; d.i2 = decI2; d.i3 = decI3;
  d.alertV1 = decV1; d.alertV2 = decV2;
  d.check = integrityHash((uint8_t*)&d, sizeof(d) - sizeof(d.check));
  esp_now_send(broadcastAddr, (uint8_t*)&d, sizeof(d));
  digitalWrite(TX_LED_PIN, HIGH); delay(40); digitalWrite(TX_LED_PIN, LOW);
}
void handlePiLine(char *line) {
  // Pi sends: {"i1":0,"i2":0,"i3":0,"v1":0,"v2":0}
  // Minimal JSON parse — no library, fixed field names, final format.
  auto field = [&](const char *name) -> int {
    char *p = strstr(line, name); if (!p) return 0;
    p = strchr(p, ':'); return p ? atoi(p + 1) : 0;
  };
  if (strstr(line, "\"i1\"") == nullptr) return;
  decI1 = field("\"i1\""); decI2 = field("\"i2\""); decI3 = field("\"i3\"");
  decV1 = field("\"v1\""); decV2 = field("\"v2\"");
  lastPiDecision = millis(); piLinked = true;
}
void sendToPi() {
  // {"auth":"ACTIVE","lat":28.61,"lon":77.20,"speed":11.7,"sats":9,"imu":0,"seq":12}
  Serial.print("{\"auth\":\"");
  Serial.print(state == ACTIVE ? "ACTIVE" : state == AWAIT_PIN ? "AWAIT_PIN" : "DISARMED");
  Serial.print("\",\"lat\":"); Serial.print(gps.location.isValid() ? gps.location.lat() : 0.0, 5);
  Serial.print(",\"lon\":"); Serial.print(gps.location.isValid() ? gps.location.lng() : 0.0, 5);
  Serial.print(",\"speed\":"); Serial.print(gps.speed.isValid() ? gps.speed.mps() : 0.0, 1);
  Serial.print(",\"sats\":"); Serial.print(gps.satellites.isValid() ? (int)gps.satellites.value() : 0);
  Serial.print(",\"imu\":"); Serial.print(imuMoving ? 1 : 0);
  Serial.print(",\"seq\":"); Serial.print(beaconSeq); Serial.println("}");
  // Human-readable speed line for the Serial Monitor (the Pi ignores
  // non-JSON lines, so this does not disturb the Pi link).
  Serial.print("Speed: "); Serial.print(gps.speed.isValid() ? gps.speed.mps() : 0.0, 1); Serial.println(" m/s");
}

void setup() {
  Serial.begin(115200);               // USB to Pi + Serial Monitor
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  pinMode(TX_LED_PIN, OUTPUT); digitalWrite(TX_LED_PIN, LOW);
  Wire.begin(21, 22); imuInit();
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    Serial.println("[OLED] not found — check I2C wiring (SDA 21, SCL 22, 0x3C)");
  WiFi.mode(WIFI_STA);
  Serial.print("[WiFi] ambulance MAC: "); Serial.println(WiFi.macAddress());
  if (esp_now_init() != ESP_OK) { Serial.println("[ESP-NOW] init FAILED"); return; }
  esp_now_register_send_cb(onSent);
  esp_now_peer_info_t peer = {}; memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0; peer.encrypt = false; esp_now_add_peer(&peer);
  Serial.println("[ESP-NOW] ready (broadcast)");
  Serial.println("AWARE AMBULANCE UNIT — boot complete");
  Serial.println("Flip the toggle ON, then type PIN 0000 + # (TEST ONLY)");
  oledShow();
}

void loop() {
  while (Serial2.available()) gps.encode(Serial2.read());
  if (millis() - lastImu > 500) { lastImu = millis(); imuMoving = imuReadMoving(); }
  // Pi -> ESP32 (USB serial, one JSON line)
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') { piLine[piLen] = 0; handlePiLine(piLine); piLen = 0; }
    else if (piLen < 250) piLine[piLen++] = c;
  }
  piLinked = (millis() - lastPiDecision < PI_STALE_MS) || (lastPiDecision == 0 && millis() < PI_STALE_MS);

  bool toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  if (!toggleOn) {
    if (state != DISARMED) { state = DISARMED; entered = ""; Serial.println("EMERGENCY ENDED — NORMAL"); oledShow(); }
    return;
  }
  if (state == DISARMED) { state = AWAIT_PIN; Serial.println("[AUTH] toggle ON — enter PIN"); oledShow(); }
  if (state == ACTIVE) {
    if (millis() - activeSince > ACTIVE_TIMEOUT_MS) {
      state = AWAIT_PIN; entered = ""; Serial.println("45 s TIMEOUT — EMERGENCY ENDED — NORMAL"); oledShow(); return;
    }
    if (millis() - lastBeacon >= BEACON_MS) { lastBeacon = millis(); sendBeacon(); sendToPi(); oledShow(); }
    return;
  }
  if (state == LOCKOUT) {
    if (millis() >= lockUntil) { state = AWAIT_PIN; Serial.println("[AUTH] lockout over — enter PIN"); oledShow(); }
    return;
  }
  // AWAIT_PIN: keypad only
  char key = keypad.getKey(); if (!key) return;
  if (key == '#') {
    if (entered == SECRET_CODE) {
      state = ACTIVE; activeSince = millis(); wrongCount = 0; entered = "";
      Serial.println("[AUTH] PIN OK — EMERGENCY ACTIVE");
    } else {
      wrongCount++; entered = "";
      Serial.print("[AUTH] WRONG PIN ("); Serial.print(wrongCount); Serial.println("/3)");
      if (wrongCount >= 3) { wrongCount = 0; lockUntil = millis() + LOCKOUT_MS; state = LOCKOUT;
        Serial.println("LOCKED 10 s — wait, then try again"); }
    }
    oledShow(); return;
  }
  if (key == '*') { entered = ""; oledShow(); return; }
  if (key >= '0' && key <= '9' && entered.length() < 4) { entered += key; Serial.print("[PIN] *"); oledShow(); }
}
