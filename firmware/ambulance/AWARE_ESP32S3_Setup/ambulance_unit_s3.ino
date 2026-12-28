// AWARE — Emergency Vehicle (Ambulance) Unit — ESP32-S3-N16R8
// Built 2026-12-09. This sketch REPLACES the Raspberry Pi design
// (2026-11-21): the Decision Engine now runs ON this ESP32-S3, on the
// ambulance. There is NO Pi and NO USB-serial Decision Engine link.
// This ESP32-S3 is the ambulance's radio + sensors + display + auth
// AND its Decision Engine, in one chip. All links to OTHER units are
// wireless only: ESP-NOW to the Signal Controller / vehicles.
//
// WHAT THIS UNIT DOES, IN ORDER:
//   1. Toggle + keypad auth — emergency only, nothing moves without it.
//   2. GPS (NEO-6M) + IMU (MPU6050) — position, speed, moving/still.
//   3. On-chip decision STUB — conventional ETA (distance / speed)
//      per junction, states from the locked thresholds, broadcast
//      by ESP-NOW to the Signal Controller, which drives the lights
//      and warns V1/V2. V3 is never alerted.
//   4. OLED shows the state, in large text.
//
// WHAT IS *NOT* IN THIS SETUP SKETCH (later steps, do not assume):
//   - Full safety gate: passage verification (3 consecutive updates),
//     stale-data fallback (> 5 s), junction timeout release. The stub
//     below derives states from ETA only.
//   - Random Forest ETA. The stub uses conventional ETA only.
//   - Map-matching. The GPS along-route distance below is a straight-
//     line (haversine) distance from the activation point, which
//     assumes a roughly straight route. Proper map-matching is later.
//
// FINAL PINS — use exactly these, no changes (standing rule 2026-11-19):
//   OLED 0.96" SSD1306: GND->GND, VDD->3V3, SCK->GPIO 22, SDA->GPIO 21, 0x3C
//   MPU6050: GND->GND, VCC->3V3, SCL->GPIO 22, SDA->GPIO 21, 0x68 (same bus)
//   GPS NEO-6M: VCC->3V3, GND->GND, TX->GPIO 16 (S3 RX), RX->GPIO 17 (S3 TX)
//   Keypad 4x4: Rows R1-R4 -> GPIO 13, 12, 14, 27
//              Cols C1-C4 -> GPIO 26, 25, 33, 32
//   Toggle SPDT 3-pin (latching): middle pin -> GPIO 4, one side -> GND,
//              other side unconnected, INPUT_PULLUP, no resistor,
//              ON = switch closed = GPIO 4 LOW
//   TX LED: see TX_LED_PIN below — the old regular-ESP32 sketch used
//              GPIO 2 (plain onboard LED). On S3 dev boards the onboard
//              LED is usually an ADDRESSABLE RGB LED on GPIO 48, which
//              does NOT light with a plain digitalWrite. Change the
//              constant to your board's LED pin, or -1 to disable blink.
//   GPIO 35, 36, 37 are wired to the S3's Octal PSRAM (N16R8) —
//              DO NOT connect any sensor to them, the board crashes.
//   Serial Monitor: 115200
//
// LIBRARIES (Arduino IDE > Tools > Manage Libraries):
//   Keypad by Mark Stanley, Adafruit SSD1306, Adafruit GFX, TinyGPSPlus
//   (ESP-NOW and WiFi are built into the ESP32 Arduino core.)
// BOARD: ESP32S3 Dev Module — see ESP32S3_Setup_Guide.md for settings.
//   USB CDC On Boot: Enabled. Flash Size: 16MB. PSRAM: OPI PSRAM.
//
// ACTIVATION CODE is 0000 — the REAL code (changed from test 1234 on
// 2026-12-01). Do not put 1234 back in.
// FLOW — FINAL:
//   Toggle OFF: SYSTEM OFF, no beacons, no decisions.
//   Toggle ON alone: ENTER PIN, no emergency.
//   Toggle ON + correct code + #: EMERGENCY ACTIVE.
//   Wrong code: no activation. 3 wrong in a row: locked 10 s.
//   Toggle OFF, or 45 s after activation: EMERGENCY ENDED — NORMAL.
//   GPS no fix: SIMULATED position is used for the decision stub
//   (0 m at 10 m/s) and the Serial Monitor + OLED say so clearly.
//   SIMULATED POSITION — NOT A GPS FIX. Never claim it is a fix.

#include <WiFi.h>
#include <esp_now.h>
#include <TinyGPSPlus.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>

// ---------- FINAL CONFIG ----------
const char SECRET_CODE[] = "0000";          // REAL activation code
const int TOGGLE_PIN = 4;
const int TX_LED_PIN = 48;                  // SEE HEADER: S3 onboard LED
                                            // is usually an addressable RGB
                                            // LED on GPIO 48 — plain
                                            // digitalWrite will NOT light it.
                                            // Change to your board's plain
                                            // LED pin, or -1 to disable blink.
const int GPS_RX_PIN = 16;                  // GPS TX -> S3 GPIO 16
const int GPS_TX_PIN = 17;                  // GPS RX -> S3 GPIO 17
const unsigned long ACTIVE_TIMEOUT_MS = 45000;
const unsigned long LOCKOUT_MS = 10000;
const unsigned long BEACON_MS = 500;

// Route + thresholds — locked (standing rule 2026-11-19).
const float ROUTE_LENGTH_M = 1400.0;
const float JUNCTION_M[3] = {400.0, 800.0, 1200.0};  // I1, I2, I3
const float TH_MONITOR_S = 60.0;
const float TH_PREPARE_S = 30.0;
const float TH_ACTIVE_S = 12.0;
const float SIM_SPEED_MPS = 10.0;           // simulated speed, bench only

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

// ESP-NOW packets — MUST match the Signal Controller's struct.
// type 1 = ambulance beacon, type 10 = decision. check = FNV-1a
// over DEMO_SECRET + packet bytes before "check" (same as old sketch).
struct __attribute__((packed)) BeaconPacket {
  uint8_t type; uint16_t seq; float lat; float lon;
  uint8_t speedKmh; uint8_t sats; uint16_t check;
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
unsigned long lastBeacon = 0, lastImu = 0;
bool imuMoving = false;
uint16_t beaconSeq = 0;
uint8_t decI1 = 0, decI2 = 0, decI3 = 0, decV1 = 0, decV2 = 0;

// Decision-stub state
bool simMode = true;               // true until a real GPS fix arrives
double startLat = 0.0, startLon = 0.0;  // route start, fixed at activation
bool startSet = false;
unsigned long simStartMs = 0;      // simulated clock start (ms)
float simPosM = 0.0;               // simulated along-route position (m)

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
void ledBlink() {
  if (TX_LED_PIN < 0) return;
  digitalWrite(TX_LED_PIN, HIGH); delay(40); digitalWrite(TX_LED_PIN, LOW);
}

// ---------- DECISION STUB (conventional ETA only) ----------
// Along-route position in metres from the route start (0 m).
//   GPS fix: haversine distance from the activation point. This assumes
//   a roughly straight route — an approximation, NOT map-matching.
//   No fix: SIMULATED position, 10 m/s from 0 m. Clearly labelled.
float alongRouteM() {
  if (simMode) return simPosM;
  double lat1 = startLat * PI / 180.0, lat2 = gps.location.lat() * PI / 180.0;
  double dLat = (gps.location.lat() - startLat) * PI / 180.0;
  double dLon = (gps.location.lng() - startLon) * PI / 180.0;
  double a = sin(dLat / 2) * sin(dLat / 2)
           + cos(lat1) * cos(lat2) * sin(dLon / 2) * sin(dLon / 2);
  return (float)(6371000.0 * 2 * atan2(sqrt(a), sqrt(1 - a)));
}
float speedMps() {
  if (simMode) return SIM_SPEED_MPS;
  return gps.speed.isValid() ? (float)(gps.speed.kmph() / 3.6) : 0.0f;
}
// Derive one junction state from conventional ETA (distance / speed).
// No passage verification, no stale fallback, no timeout release here —
// those belong to the FULL safety gate, a later step, not this stub.
uint8_t stubState(float distM, float speed) {
  if (distM <= 0.0f) return 0;                 // junction already passed
  if (speed < 0.5f) return 0;                  // stationary / unknown speed
  float eta = distM / speed;
  if (eta <= TH_ACTIVE_S) return 3;            // ACTIVE
  if (eta <= TH_PREPARE_S) return 2;           // PREPARE
  if (eta <= TH_MONITOR_S) return 1;           // MONITOR
  return 0;                                    // NORMAL
}
void runDecisionStub() {
  float pos = alongRouteM();
  float spd = speedMps();
  uint8_t st[3];
  for (int i = 0; i < 3; i++) st[i] = stubState(JUNCTION_M[i] - pos, spd);
  decI1 = st[0]; decI2 = st[1]; decI3 = st[2];
  // Alerts mirror the simulator advisory rules: V1 approaches I1,
  // V2 approaches I2, V3 is on a separate segment — never alerted.
  decV1 = (decI1 == 2 || decI1 == 3) ? 1 : 0;
  decV2 = (decI2 >= 1 && decI2 <= 3) ? 1 : 0;
  if (simMode) {
    Serial.print("[DECISION] SIMULATED POSITION — NOT A GPS FIX | pos ");
    Serial.print(pos, 0); Serial.print(" m, speed "); Serial.print(spd, 1);
    Serial.print(" m/s | I1:"); Serial.print(stateName(decI1));
    Serial.print(" I2:"); Serial.print(stateName(decI2));
    Serial.print(" I3:"); Serial.println(stateName(decI3));
  }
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
    if (simMode) {
      oled.println("SIM POSITION");   // SIMULATED POSITION — NOT A GPS FIX
      oled.print("pos "); oled.print(alongRouteM(), 0); oled.println(" m");
    } else if (gps.location.isValid()) {
      oled.print("Lat "); oled.println(gps.location.lat(), 5);
      oled.print("Lon "); oled.println(gps.location.lng(), 5);
      oled.print("Speed "); oled.print(gps.speed.kmph(), 0); oled.println(" km/h");
    } else oled.println("GPS: no fix yet");
    oled.print("IMU: "); oled.println(imuMoving ? "MOVING" : "still");
    oled.print("Seq "); oled.println(beaconSeq);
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
  p.speedKmh = gps.speed.isValid() ? (uint8_t)gps.speed.kmph() : 0;
  p.sats = gps.satellites.isValid() ? (uint8_t)gps.satellites.value() : 0;
  p.check = integrityHash((uint8_t*)&p, sizeof(p) - sizeof(p.check));
  esp_now_send(broadcastAddr, (uint8_t*)&p, sizeof(p));
  // Decision packet (computed ON this chip — no Pi involved)
  DecisionPacket d; d.type = 10; d.i1 = decI1; d.i2 = decI2; d.i3 = decI3;
  d.alertV1 = decV1; d.alertV2 = decV2;
  d.check = integrityHash((uint8_t*)&d, sizeof(d) - sizeof(d.check));
  esp_now_send(broadcastAddr, (uint8_t*)&d, sizeof(d));
  ledBlink();
}

void setup() {
  Serial.begin(115200);               // USB serial = Serial Monitor only
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  if (TX_LED_PIN >= 0) { pinMode(TX_LED_PIN, OUTPUT); digitalWrite(TX_LED_PIN, LOW); }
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
  Serial.println("AWARE AMBULANCE UNIT (ESP32-S3) — boot complete");
  Serial.println("Decision Engine runs ON this chip. No Pi link.");
  Serial.println("Flip the toggle ON, then type PIN 0000 + #");
  oledShow();
}

void loop() {
  while (Serial2.available()) gps.encode(Serial2.read());
  if (millis() - lastImu > 500) { lastImu = millis(); imuMoving = imuReadMoving(); }

  // GPS fix acquired -> switch from SIMULATED to real position.
  // The activation point (route start) is fixed the first time a fix
  // is seen while ACTIVE; before that, SIM mode stays on.
  if (simMode && gps.location.isValid() && gps.satellites.value() >= 4) {
    simMode = false;
    Serial.println("[GPS] fix acquired — using REAL position from now on");
    if (state == ACTIVE && !startSet) {
      startLat = gps.location.lat(); startLon = gps.location.lng();
      startSet = true;
      Serial.println("[GPS] route start fixed at activation point");
    }
  }
  // Advance the simulated position while in SIM mode (bench demo).
  if (simMode && state == ACTIVE) {
    simPosM = (millis() - simStartMs) / 1000.0f * SIM_SPEED_MPS;
    if (simPosM > ROUTE_LENGTH_M) simPosM = ROUTE_LENGTH_M;
  }

  bool toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  if (!toggleOn) {
    if (state != DISARMED) { state = DISARMED; entered = ""; startSet = false;
      Serial.println("EMERGENCY ENDED — NORMAL"); oledShow(); }
    return;
  }
  if (state == DISARMED) { state = AWAIT_PIN; Serial.println("[AUTH] toggle ON — enter PIN"); oledShow(); }
  if (state == ACTIVE) {
    if (millis() - activeSince > ACTIVE_TIMEOUT_MS) {
      state = AWAIT_PIN; entered = ""; startSet = false;
      Serial.println("45 s TIMEOUT — EMERGENCY ENDED — NORMAL"); oledShow(); return;
    }
    if (millis() - lastBeacon >= BEACON_MS) {
      lastBeacon = millis();
      runDecisionStub();   // on-chip ETA + states (stub, see header)
      sendBeacon();
      oledShow();
    }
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
      // (Re)start the simulated run at 0 m; fix the GPS route start
      // on the first fix while ACTIVE (see loop()).
      simMode = !gps.location.isValid();
      simStartMs = millis(); simPosM = 0.0f; startSet = false;
      Serial.println("[AUTH] PIN OK — EMERGENCY ACTIVE");
      if (simMode) Serial.println("[DECISION] SIMULATED POSITION — NOT A GPS FIX");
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
