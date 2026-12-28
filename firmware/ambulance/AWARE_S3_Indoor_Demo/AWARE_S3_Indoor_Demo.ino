// AWARE — INDOOR DEMO (mentor/office showing), separate sketch 20 Dec 2026
// Derived from the proven step-7 simulated engine. Same engine,
// same packets, same pins. Only additions: plain narration lines
// for presenting, and distance/ETA on the OLED. The proven
// real-GPS sketch is untouched. No GPS fix or movement needed.
// All units + ESP-NOW link proven in steps 1-6. Now the Decision
// Engine itself, ported from the verified Chunk 1 simulator
// (simulator.py + config.json, passage I1 45 s / I2 85 s / I3 125 s).
//   Wiring: NO CHANGE. Toggle GPIO 1, keypad rows 13/12/14/15
//   cols 9/10/11/8, OLED+MPU I2C 21/47, GPS TX->18 RX->7,
//   TX LED = onboard IO2 (GPIO 2).
//
// Engine (conventional ETA = distance / speed; Random Forest is
// planned, not built — deterministic rules decide the signals):
//   Route 1400 m, junctions I1 400 / I2 800 / I3 1200 m,
//   simulated speed 10 m/s, update 1 step/second, real time.
//   ETA thresholds: MONITOR <=60 s, PREPARE <=30 s, ACTIVE <=12 s.
//   Passage: position >= centre+25 m for 3 consecutive updates
//   -> RELEASE (held 3 s for the junction yellow) -> NORMAL.
//   Safety: ACTIVE longer than 45 s without passage -> timeout
//   release to NORMAL. Toggle OFF at any time -> immediate
//   fail-safe NORMAL and run reset.
//   Advisories: alertV1 = 1 when I1 PREPARE/ACTIVE;
//               alertV2 = 1 when I2 MONITOR/PREPARE/ACTIVE. V3 never.
//
// Run control: toggle ON, then enter PIN 1111 -> run starts.
//   Wrong PIN x3 -> 10 s lockout. Toggle OFF -> stop + reset.
//   (Test PIN 1111; project PIN decision still pending.)
// Beacon + Decision packets broadcast every 500 ms, formats
// byte-for-byte the working ambulance/Signal Controller structs.
//
// Expected run (toggle ON + PIN at t=0, junction powered nearby):
//   I1 MONITOR at once, PREPARE t=10, ACTIVE t=28 (red),
//   PASSAGE_CONFIRMED I1 t=45, RELEASE, NORMAL.
//   I2 MONITOR t=20, PREPARE t=50, ACTIVE t=68, passage t=85.
//   I3 MONITOR t=60, PREPARE t=90, ACTIVE t=108, passage t=125.
//   Run ends t=140, all NORMAL.
// GPS chars still reported but GPS not used yet (next step).
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX, Keypad (Mark Stanley),
//            TinyGPSPlus
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition.
// Upload via the USB-UART port (beside the GND corner).
// Serial Monitor: 115200.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>
#include <TinyGPSPlus.h>
#include <WiFi.h>
#include <esp_now.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const int TOGGLE_PIN = 1;
const int GPS_RX_PIN = 18;           // GPS TX -> GPIO 18 (final, 13 Dec 2026)
const int GPS_TX_PIN = 7;            // GPS RX -> GPIO 7 (final, 13 Dec 2026)
const int TX_LED_PIN = 2;            // onboard IO2 LED
const uint8_t OLED_ADDR = 0x3C;
const uint8_t MPU_ADDR = 0x68;

// ---- Decision Engine config (simulator config.json values) ----
const float ROUTE_END = 1400.0;
const float SIM_SPEED = 10.0;        // m/s
const float BOUNDARY = 25.0;         // passage boundary ±m
const int CONFIRM_NEED = 3;          // consecutive updates
const float ETA_MONITOR = 60.0, ETA_PREPARE = 30.0, ETA_ACTIVE = 12.0;
const float ACTIVE_TIMEOUT = 45.0;   // s
const float RELEASE_HOLD = 3.0;      // s, junction yellow (demo hold)
const float CENTRE[3] = {400.0, 800.0, 1200.0};
const char* JNAME[3] = {"I1", "I2", "I3"};
enum JState { NORMAL = 0, MONITOR = 1, PREPARE = 2, ACTIVE = 3, RELEASE = 4 };
const char* stateName(uint8_t s) {
  switch (s) { case 1: return "MONITOR"; case 2: return "PREPARE";
    case 3: return "ACTIVE"; case 4: return "RELEASE"; default: return "NORMAL"; }
}

// ESP-NOW packets — byte-for-byte the working formats. Do not change.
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
uint8_t broadcastAddr[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
uint16_t beaconSeq = 0;
unsigned long lastBeacon = 0;

// ---- Engine state ----
bool runActive = false;
float simT = 0.0;                    // simulated seconds
float simPos = 0.0;                  // simulated position m
uint8_t jState[3] = {NORMAL, NORMAL, NORMAL};
bool jPassed[3] = {false, false, false};
int confirmCount[3] = {0, 0, 0};
float activeSince[3] = {-1, -1, -1};
float releaseSince[3] = {-1, -1, -1};
unsigned long lastEngineStep = 0;

void engineReset() {
  runActive = false;
  simT = 0.0; simPos = 0.0;
  for (int j = 0; j < 3; j++) {
    jState[j] = NORMAL; jPassed[j] = false;
    confirmCount[j] = 0; activeSince[j] = -1; releaseSince[j] = -1;
  }
}

void engineStep() {
  // One simulated second, same order as simulator.py:
  // passage verification, then states with timeout/fallback.
  for (int j = 0; j < 3; j++) {
    if (!jPassed[j] && simPos >= CENTRE[j] + BOUNDARY) {
      confirmCount[j]++;
      if (confirmCount[j] >= CONFIRM_NEED) {
        jPassed[j] = true;
        Serial.print("[ENGINE] t="); Serial.print(simT, 0);
        Serial.print("s PASSAGE_CONFIRMED "); Serial.print(JNAME[j]);
        Serial.print(" (exit "); Serial.print(CENTRE[j] + BOUNDARY, 0);
        Serial.println(" m, 3 consecutive updates)");
        if (jState[j] == ACTIVE) {
          jState[j] = RELEASE;
          releaseSince[j] = simT;
          Serial.print("[ENGINE] "); Serial.print(JNAME[j]);
          Serial.println(" ACTIVE -> RELEASE -> NORMAL");
          Serial.print("[DEMO] Passage verified at "); Serial.print(JNAME[j]);
          Serial.println(" - entered and exited, 3 consecutive updates. Yellow, then normal green restored.");
        }
      }
    } else if (!jPassed[j] && simPos < CENTRE[j] + BOUNDARY) {
      confirmCount[j] = 0;
    }
  }

  for (int j = 0; j < 3; j++) {
    if (jState[j] == RELEASE) {
      if (simT - releaseSince[j] >= RELEASE_HOLD) jState[j] = NORMAL;
      continue;
    }
    uint8_t s;
    float dist = max(0.0f, CENTRE[j] - simPos);
    float eta = dist / SIM_SPEED;
    if (jPassed[j]) s = NORMAL;
    else if (simPos >= CENTRE[j] - BOUNDARY) s = ACTIVE;
    else if (eta <= ETA_ACTIVE) s = ACTIVE;
    else if (eta <= ETA_PREPARE) s = PREPARE;
    else if (eta <= ETA_MONITOR) s = MONITOR;
    else s = NORMAL;

    if (s == ACTIVE && activeSince[j] < 0) activeSince[j] = simT;
    if (s != ACTIVE) activeSince[j] = -1;
    if (s == ACTIVE && activeSince[j] >= 0 &&
        simT - activeSince[j] > ACTIVE_TIMEOUT) {
      Serial.print("[ENGINE] t="); Serial.print(simT, 0);
      Serial.print("s TIMEOUT fallback "); Serial.print(JNAME[j]);
      Serial.println(": ACTIVE > 45s without passage - released to NORMAL");
      jPassed[j] = true;             // do not falsely confirm; just release
      s = NORMAL;
    }
    if (s != jState[j]) {
      Serial.print("[ENGINE] t="); Serial.print(simT, 0);
      Serial.print("s "); Serial.print(JNAME[j]);
      Serial.print(" "); Serial.print(stateName(jState[j]));
      Serial.print(" -> "); Serial.println(stateName(s));
      if (s == MONITOR) { Serial.print("[DEMO] Ambulance within 60 s of "); Serial.print(JNAME[j]); Serial.println(" - junction watching, lights unchanged."); }
      if (s == PREPARE) { Serial.print("[DEMO] ETA 30 s to "); Serial.print(JNAME[j]); Serial.println(" - yellow, corridor preparing."); }
      if (s == ACTIVE)  { Serial.print("[DEMO] ETA 12 s to "); Serial.print(JNAME[j]); Serial.println(" - RED for cross traffic, matrices AMBULANCE PASSING."); }
      jState[j] = s;
    }
  }

  simPos += SIM_SPEED;               // 1 step = 1 s at 10 m/s
  simT += 1.0;
  if (simPos > ROUTE_END) {
    Serial.println("[ENGINE] Run complete: route end, all NORMAL. Toggle OFF/ON + PIN to run again.");
    engineReset();
  }
}

// ---- Units (proven steps 1-5) ----
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {13, 12, 14, 15};
byte colPins[COLS] = {9, 10, 11, 8};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

TinyGPSPlus gps;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledPresent = false;
bool oledInitialised = false;
bool mpuPresent = false;
unsigned long lastScan = 0;
unsigned long lastDraw = 0;
unsigned long counter = 0;
int16_t ax = 0, ay = 0, az = 0;
bool moving = false;

bool toggleOn = false;
bool lastRawToggle = false;
unsigned long lastToggleChange = 0;

char pinEntry[5] = "";
int pinLen = 0;
int wrongCount = 0;
unsigned long lockUntil = 0;
char lastKey = '-';
char pinResult[12] = "";

bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}
void mpuInit() {
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x6B); Wire.write(0x00);
  Wire.endTransmission();
}
void mpuRead() {
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);
  if (Wire.available() < 6) return;
  ax = (Wire.read() << 8) | Wire.read();
  ay = (Wire.read() << 8) | Wire.read();
  az = (Wire.read() << 8) | Wire.read();
  long mag = labs(ax) + labs(ay) + labs(az);
  moving = labs(mag - 16384) > 2500;
}

void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  // Quiet on success; broadcast has no ACK, junction lights are proof.
  if (status != ESP_NOW_SEND_SUCCESS) {
    Serial.print("[ESP-NOW] seq "); Serial.print(beaconSeq);
    Serial.println(" FAILED (broadcast may still arrive)");
  }
}

void sendPackets() {
  BeaconPacket p; p.type = 1; p.seq = ++beaconSeq;
  p.lat = gps.location.isValid() ? (float)gps.location.lat() : 0.0f;
  p.lon = gps.location.isValid() ? (float)gps.location.lng() : 0.0f;
  p.speedMs = gps.speed.isValid() ? (uint8_t)gps.speed.mps() : 0;
  p.sats = gps.satellites.isValid() ? (uint8_t)gps.satellites.value() : 0;
  p.check = integrityHash((uint8_t*)&p, sizeof(p) - sizeof(p.check));
  esp_now_send(broadcastAddr, (uint8_t*)&p, sizeof(p));

  DecisionPacket d; d.type = 10;
  d.i1 = jState[0]; d.i2 = jState[1]; d.i3 = jState[2];
  d.alertV1 = (jState[0] == PREPARE || jState[0] == ACTIVE) ? 1 : 0;
  d.alertV2 = (jState[1] == MONITOR || jState[1] == PREPARE ||
               jState[1] == ACTIVE) ? 1 : 0;
  d.check = integrityHash((uint8_t*)&d, sizeof(d) - sizeof(d.check));
  esp_now_send(broadcastAddr, (uint8_t*)&d, sizeof(d));

  digitalWrite(TX_LED_PIN, HIGH); delay(40); digitalWrite(TX_LED_PIN, LOW);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("AWARE INDOOR DEMO - virtual ambulance, no GPS/movement needed");
  Serial.println("[DEMO] Route 1400 m, I1 400 / I2 800 / I3 1200 m, 10 m/s, thresholds 60/30/12 s. Full run about 140 s.");
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  pinMode(TX_LED_PIN, OUTPUT);
  toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  lastRawToggle = toggleOn;
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("[ESP-NOW] init FAILED");
  } else {
    esp_now_register_send_cb(onSent);
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, broadcastAddr, 6);
    peer.channel = 0;
    peer.encrypt = false;
    esp_now_add_peer(&peer);
    Serial.println("[ESP-NOW] ready, broadcast peer added");
  }
  engineReset();
  Serial.println("Power the junction nearby. Toggle ON, enter PIN 1111 to start the run.");
}

void loop() {
  while (Serial2.available() > 0) {
    gps.encode(Serial2.read());
  }

  char key = keypad.getKey();
  if (key) {
    lastKey = key;
    Serial.print("[KEY] ");
    Serial.println(key);
    if (millis() < lockUntil) {
      Serial.println("[PIN] locked out, wait");
    } else if (key == '#') {
      pinLen = 0;
      pinEntry[0] = '\0';
      strcpy(pinResult, "");
      Serial.println("[PIN] cleared");
    } else if (key >= '0' && key <= '9' && pinLen < 4) {
      pinEntry[pinLen++] = key;
      pinEntry[pinLen] = '\0';
      if (pinLen == 4) {
        if (strcmp(pinEntry, "1111") == 0) {
          strcpy(pinResult, "PIN OK");
          wrongCount = 0;
          if (toggleOn && !runActive) {
            engineReset();
            runActive = true;
            lastEngineStep = millis();
            Serial.println("[ENGINE] PIN accepted - simulated run started");
          } else if (!toggleOn) {
            Serial.println("[PIN] 1111 accepted - flip toggle ON first, then re-enter");
          }
        } else {
          strcpy(pinResult, "PIN WRONG");
          wrongCount++;
          Serial.print("[PIN] wrong (");
          Serial.print(wrongCount);
          Serial.println("/3)");
          if (wrongCount >= 3) {
            lockUntil = millis() + 10000;
            wrongCount = 0;
            Serial.println("[PIN] LOCKED OUT 10 s");
          }
        }
        pinLen = 0;
        pinEntry[0] = '\0';
      }
    }
  }

  bool rawToggle = (digitalRead(TOGGLE_PIN) == LOW);
  if (rawToggle != lastRawToggle) {
    lastRawToggle = rawToggle;
    lastToggleChange = millis();
  }
  if (millis() - lastToggleChange >= 50 && rawToggle != toggleOn) {
    toggleOn = rawToggle;
    Serial.print("[TOGGLE] ");
    Serial.println(toggleOn ? "ON - enter PIN 1111" : "OFF - fail-safe NORMAL, run reset");
    if (!toggleOn) engineReset();
  }

  if (runActive && millis() - lastEngineStep >= 1000) {
    lastEngineStep = millis();
    engineStep();
  }

  if (millis() - lastBeacon >= 500) {
    lastBeacon = millis();
    sendPackets();
  }

  if (millis() - lastScan >= 2000) {
    lastScan = millis();

    bool oFound = i2cPresent(OLED_ADDR);
    if (oFound && !oledPresent) {
      Serial.println("[OLED] FOUND at 0x3C");
      oledInitialised = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
    } else if (!oFound && oledPresent) {
      Serial.println("[OLED] LOST - contact broken");
      oledInitialised = false;
    }
    oledPresent = oFound;

    bool mFound = i2cPresent(MPU_ADDR);
    if (mFound && !mpuPresent) {
      Serial.println("[MPU] FOUND at 0x68");
      mpuInit();
    } else if (!mFound && mpuPresent) {
      Serial.println("[MPU] LOST - contact broken");
    }
    mpuPresent = mFound;
  }

  if (millis() - lastDraw >= 1000) {
    lastDraw = millis();
    counter++;
    if (mpuPresent) mpuRead();

    Serial.print("[REPORT] count "); Serial.print(counter);
    Serial.print(" run "); Serial.print(runActive ? "ON" : "off");
    if (runActive) {
      Serial.print(" t="); Serial.print(simT, 0);
      Serial.print(" pos="); Serial.print(simPos, 0);
    }
    Serial.print(" I1 "); Serial.print(stateName(jState[0]));
    Serial.print(" I2 "); Serial.print(stateName(jState[1]));
    Serial.print(" I3 "); Serial.print(stateName(jState[2]));
    Serial.print(" gpsChars "); Serial.println(gps.charsProcessed());

    if (oledPresent && oledInitialised) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("AWARE INDOOR DEMO");
      if (runActive) {
        oled.print("t "); oled.print(simT, 0);
        oled.print("s pos "); oled.print(simPos, 0);
        oled.println("m");
      } else {
        oled.println(toggleOn ? "Enter PIN 1111" : "Toggle OFF");
      }
      oled.print("I1 "); oled.println(stateName(jState[0]));
      oled.print("I2 "); oled.println(stateName(jState[1]));
      oled.print("I3 "); oled.println(stateName(jState[2]));
      int nxt = -1;
      for (int j = 0; j < 3; j++) if (!jPassed[j]) { nxt = j; break; }
      if (runActive && nxt >= 0) {
        float d = CENTRE[nxt] - simPos;
        oled.print("Next "); oled.print(JNAME[nxt]);
        oled.print(" "); oled.print(d > 0 ? d : 0, 0);
        oled.print("m ETA "); oled.print(d > 0 ? d / SIM_SPEED : 0, 0);
        oled.println("s");
      } else {
        oled.println(runActive ? "Route clear" : "Ready");
      }
      oled.display();
    }
  }
}
