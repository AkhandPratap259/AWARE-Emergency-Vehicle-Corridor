// AWARE — Decision Engine REAL GPS + BEARING GUIDANCE (20 Dec 2026)
// Copy of the proven step-8 GPS sketch; original file untouched.
// ONLY addition: direction guidance to the first unpassed junction
// (target, distance, bearing, GPS course, STRAIGHT / TURN LEFT /
// TURN RIGHT / BEHIND YOU) on OLED and Serial. Engine logic,
// thresholds, staged/latch behaviour, packets, pins: unchanged.
// GPS course is meaningless standing still, so below 0.5 m/s the
// hint says WALK FOR DIR instead of guessing a direction.
// Simulated engine proven in step 7; GPS outdoor test passed 14 Dec
// 2026 (sats 8-9, HDOP 1.1-1.2, walking ~1.0-1.4 m/s). Now the
// engine runs on live GPS distance/ETA to real junction points
// captured from the 14 Dec walked route (127 m straight leg):
//   I1: 25.754731, 82.949409   (east)
//   I2: 25.754701, 82.948824   (middle, 58.7 m from I1)
//   I3: 25.754281, 82.948489   (west, 57.5 m from I2)
// Demo direction: walk EAST -> WEST, I1 -> I2 -> I3.
// Junction unit placed at I3 (west end) per 14 Dec run. Engine
// logic unchanged by unit placement; only ESP-NOW range at the
// east start (~127 m) may be marginal until he walks closer.
//   Wiring: NO CHANGE. Toggle GPIO 1, keypad rows 13/12/14/15
//   cols 9/10/11/8, OLED+MPU I2C 21/47, GPS TX->18 RX->7,
//   TX LED = onboard IO2 (GPIO 2).
//
// Walking-demo scaling (user choice 14 Dec, clean sequencing):
//   ETA thresholds MONITOR <=30 s, PREPARE <=15 s, ACTIVE <=6 s
//   (locked design values are 60/30/12 s for vehicle speed; at
//   walking ~1.2 m/s these give 36/18/7 m trigger distances).
//   Proximity ACTIVE within 8 m regardless of speed.
//   Passage: entered 10 m zone, then distance >= 15 m for
//   3 consecutive updates -> RELEASE (3 s) -> NORMAL.
//   ACTIVE timeout 45 s without passage -> NORMAL (locked value).
// Safety gate (from 14 Dec log: sats 0 / HDOP 100 / STALE segment
// with a bogus position jump on reacquire):
//   GPS data rejected if sats < 4, HDOP > 5, or age > 5000 ms.
//   Invalid data: no escalation. Stale > 5 s during a run:
//   all junctions fail-safe NORMAL until valid fix returns.
//   ETA only when speed >= 0.3 m/s (standing still cannot escalate).
// Advisories: alertV1 = 1 when I1 PREPARE/ACTIVE;
//             alertV2 = 1 when I2 MONITOR/PREPARE/ACTIVE. V3 never.
// Run control: toggle ON + PIN 1111 starts; toggle OFF = fail-safe
//   NORMAL + reset. Wrong PIN x3 = 10 s lockout.
// Beacon + Decision packets every 500 ms, working packet formats.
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
#include <math.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const int TOGGLE_PIN = 1;
const int GPS_RX_PIN = 18;           // GPS TX -> GPIO 18 (final, 13 Dec 2026)
const int GPS_TX_PIN = 7;            // GPS RX -> GPIO 7 (final, 13 Dec 2026)
const int TX_LED_PIN = 2;            // onboard IO2 LED
const uint8_t OLED_ADDR = 0x3C;
const uint8_t MPU_ADDR = 0x68;

// ---- Junction coordinates (captured 14 Dec 2026 walked route) ----
const double J_LAT[3] = {25.754731, 25.754701, 25.754281};
const double J_LNG[3] = {82.949409, 82.948824, 82.948489};
const char* JNAME[3] = {"I1", "I2", "I3"};

// ---- Engine config (walking-demo scaling, see header) ----
const float ETA_MONITOR = 30.0, ETA_PREPARE = 15.0, ETA_ACTIVE = 6.0;
const float PROX_ACTIVE_M = 8.0;     // proximity ACTIVE radius
const float ENTER_ZONE_M = 10.0;     // passage: entered zone
const float EXIT_ZONE_M = 15.0;      // passage: exited beyond this
const int CONFIRM_NEED = 3;          // consecutive updates
const float ACTIVE_TIMEOUT = 45.0;   // s (locked value)
const float RELEASE_HOLD = 3.0;      // s
const float MIN_SPEED_ETA = 0.3;     // m/s, below this ETA invalid
const bool STAGED_ORDER = true;      // staged response (user choice
                                     // 14 Dec): I1 responds first, I2
                                     // only after I1 is ACTIVE (middle
                                     // range), I3 only after I2 is
                                     // ACTIVE (close to unit at I3).
const bool LATCH_ACTIVE = true;      // demo latch (user choice 14 Dec):
                                     // once ACTIVE, a junction stays
                                     // ACTIVE so all 3 are lit when he
                                     // reaches the unit at I3. Passage
                                     // still logged; RELEASE/timeout
                                     // suppressed. Toggle OFF resets.
enum JState { NORMAL = 0, MONITOR = 1, PREPARE = 2, ACTIVE = 3, RELEASE = 4 };
const char* stateName(uint8_t s) {
  switch (s) { case 1: return "MONITOR"; case 2: return "PREPARE";
    case 3: return "ACTIVE"; case 4: return "RELEASE"; default: return "NORMAL"; }
}

double haversineM(double lat1, double lng1, double lat2, double lng2) {
  const double R = 6371000.0;
  double p1 = lat1 * M_PI / 180.0, p2 = lat2 * M_PI / 180.0;
  double dp = (lat2 - lat1) * M_PI / 180.0;
  double dl = (lng2 - lng1) * M_PI / 180.0;
  double h = sin(dp/2)*sin(dp/2) + cos(p1)*cos(p2)*sin(dl/2)*sin(dl/2);
  return 2 * R * asin(sqrt(h));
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
uint8_t jState[3] = {NORMAL, NORMAL, NORMAL};
bool jPassed[3] = {false, false, false};
bool jEntered[3] = {false, false, false};
int confirmCount[3] = {0, 0, 0};
unsigned long activeSinceMs[3] = {0, 0, 0};
unsigned long releaseSinceMs[3] = {0, 0, 0};
double jDist[3] = {9999, 9999, 9999};
unsigned long lastEngineStep = 0;
unsigned long lastValidGpsMs = 0;
bool gpsStale = false;
bool completeLogged = false;

void engineReset() {
  runActive = false;
  gpsStale = false;
  completeLogged = false;
  for (int j = 0; j < 3; j++) {
    jState[j] = NORMAL; jPassed[j] = false; jEntered[j] = false;
    confirmCount[j] = 0; activeSinceMs[j] = 0; releaseSinceMs[j] = 0;
    jDist[j] = 9999;
  }
}

TinyGPSPlus gps;

bool gpsDataValid() {
  if (!gps.location.isValid()) return false;
  if (gps.location.age() > 5000) return false;
  if (!gps.satellites.isValid() || gps.satellites.value() < 4) return false;
  if (gps.hdop.isValid() && gps.hdop.hdop() > 5.0) return false;
  return true;
}

void engineStep() {
  unsigned long now = millis();
  if (!gpsDataValid()) {
    if (!gpsStale && now - lastValidGpsMs > 5000) {
      gpsStale = true;
      Serial.println("[SAFETY GATE] GPS stale/invalid > 5 s - all junctions fail-safe NORMAL");
      for (int j = 0; j < 3; j++) {
        if (!jPassed[j]) jState[j] = NORMAL;
        activeSinceMs[j] = 0;
      }
    }
    return;  // no escalation on invalid data
  }
  if (gpsStale) {
    gpsStale = false;
    Serial.println("[SAFETY GATE] valid GPS fix restored - engine live again");
  }
  lastValidGpsMs = now;

  double lat = gps.location.lat();
  double lng = gps.location.lng();
  float speed = gps.speed.isValid() ? (float)gps.speed.mps() : 0.0f;

  for (int j = 0; j < 3; j++) {
    jDist[j] = haversineM(lat, lng, J_LAT[j], J_LNG[j]);
  }

  // Passage verification first (entered zone, then exited, confirmed)
  for (int j = 0; j < 3; j++) {
    if (jPassed[j]) continue;
    if (jDist[j] <= ENTER_ZONE_M) jEntered[j] = true;
    if (jEntered[j] && jDist[j] >= EXIT_ZONE_M) {
      confirmCount[j]++;
      if (confirmCount[j] >= CONFIRM_NEED) {
        jPassed[j] = true;
        Serial.print("[ENGINE] PASSAGE_CONFIRMED "); Serial.print(JNAME[j]);
        Serial.print(" (dist "); Serial.print(jDist[j], 1);
        Serial.println(" m, 3 consecutive updates)");
        if (jState[j] == ACTIVE && !LATCH_ACTIVE) {
          jState[j] = RELEASE;
          releaseSinceMs[j] = now;
          Serial.print("[ENGINE] "); Serial.print(JNAME[j]);
          Serial.println(" ACTIVE -> RELEASE -> NORMAL");
        } else if (LATCH_ACTIVE) {
          Serial.print("[ENGINE] "); Serial.print(JNAME[j]);
          Serial.println(" stays ACTIVE (latch mode)");
        }
      }
    } else {
      confirmCount[j] = 0;
    }
  }

  for (int j = 0; j < 3; j++) {
    if (jState[j] == RELEASE) {
      if (now - releaseSinceMs[j] >= (unsigned long)(RELEASE_HOLD * 1000))
        jState[j] = NORMAL;
      continue;
    }
    uint8_t s;
    float eta = (speed >= MIN_SPEED_ETA) ? (float)(jDist[j] / speed) : 9999.0f;
    if (STAGED_ORDER && j > 0 && jState[j - 1] != ACTIVE) s = NORMAL;
    else if (LATCH_ACTIVE && jState[j] == ACTIVE) s = ACTIVE;
    else if (jPassed[j]) s = NORMAL;
    else if (jDist[j] <= PROX_ACTIVE_M) s = ACTIVE;
    else if (eta <= ETA_ACTIVE) s = ACTIVE;
    else if (eta <= ETA_PREPARE) s = PREPARE;
    else if (eta <= ETA_MONITOR) s = MONITOR;
    else s = NORMAL;

    if (s == ACTIVE && activeSinceMs[j] == 0) activeSinceMs[j] = now;
    if (s != ACTIVE) activeSinceMs[j] = 0;
    if (!LATCH_ACTIVE && s == ACTIVE && activeSinceMs[j] != 0 &&
        now - activeSinceMs[j] > (unsigned long)(ACTIVE_TIMEOUT * 1000)) {
      Serial.print("[ENGINE] TIMEOUT fallback "); Serial.print(JNAME[j]);
      Serial.println(": ACTIVE > 45 s without passage - released to NORMAL");
      jPassed[j] = true;             // do not falsely confirm; just release
      s = NORMAL;
    }
    if (s != jState[j]) {
      Serial.print("[ENGINE] "); Serial.print(JNAME[j]);
      Serial.print(" "); Serial.print(stateName(jState[j]));
      Serial.print(" -> "); Serial.print(stateName(s));
      Serial.print(" (dist "); Serial.print(jDist[j], 1);
      Serial.print(" m, speed "); Serial.print(speed, 2);
      Serial.print(" m/s, ETA ");
      if (eta < 9000) Serial.print(eta, 1); else Serial.print("-");
      Serial.println(" s)");
      jState[j] = s;
    }
  }

  if (jPassed[0] && jPassed[1] && jPassed[2]) {
    if (LATCH_ACTIVE) {
      if (!completeLogged) {
        completeLogged = true;
        Serial.println("[ENGINE] Corridor complete: I1, I2, I3 all ACTIVE (latch). Toggle OFF to reset.");
      }
    } else if (jState[0] == NORMAL && jState[1] == NORMAL && jState[2] == NORMAL) {
      Serial.println("[ENGINE] Corridor complete: I1, I2, I3 passed, all NORMAL. Toggle OFF/ON + PIN to run again.");
      engineReset();
    }
  }
}

// ---- Bearing guidance (display only, never decides signals) ----
int targetJunction() {
  for (int j = 0; j < 3; j++) if (!jPassed[j]) return j;
  return -1;
}
const char* guidanceHint(double bearing, double course, float speed) {
  if (speed < 0.5) return "WALK FOR DIR";
  double diff = bearing - course;
  while (diff > 180) diff -= 360;
  while (diff <= -180) diff += 360;
  if (fabs(diff) <= 30) return "STRAIGHT";
  if (fabs(diff) >= 150) return "BEHIND YOU";
  return (diff > 0) ? "TURN RIGHT" : "TURN LEFT";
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
  Serial.println("AWARE Decision Engine (REAL GPS + BEARING GUIDANCE)");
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
  Serial.println("Junction near I2. Start east of I1, toggle ON, PIN 1111, walk west I1 -> I2 -> I3.");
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
            lastValidGpsMs = millis();
            lastEngineStep = millis();
            Serial.println("[ENGINE] PIN accepted - real-GPS run started");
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
    Serial.print(" sats ");
    if (gps.satellites.isValid()) Serial.print(gps.satellites.value());
    else Serial.print("-");
    Serial.print(" speed ");
    if (gps.speed.isValid()) Serial.print(gps.speed.mps(), 2);
    else Serial.print("-");
    Serial.print(" dI1 "); Serial.print(jDist[0], 0);
    Serial.print(" dI2 "); Serial.print(jDist[1], 0);
    Serial.print(" dI3 "); Serial.print(jDist[2], 0);
    Serial.print(" I1 "); Serial.print(stateName(jState[0]));
    Serial.print(" I2 "); Serial.print(stateName(jState[1]));
    Serial.print(" I3 "); Serial.print(stateName(jState[2]));
    int tgt = targetJunction();
    if (runActive && tgt >= 0 && gps.location.isValid()) {
      double brg = TinyGPSPlus::courseTo(gps.location.lat(), gps.location.lng(), J_LAT[tgt], J_LNG[tgt]);
      double crs = gps.course.isValid() ? gps.course.deg() : 0;
      float spd = gps.speed.isValid() ? (float)gps.speed.mps() : 0;
      Serial.print(" target "); Serial.print(JNAME[tgt]);
      Serial.print(" "); Serial.print(jDist[tgt], 0); Serial.print("m");
      Serial.print(" bearing "); Serial.print(brg, 0);
      Serial.print(" course "); Serial.print(crs, 0);
      Serial.print(" "); Serial.print(guidanceHint(brg, crs, spd));
    }
    Serial.println();

    if (oledPresent && oledInitialised) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("AWARE ENGINE GPS");
      if (runActive) {
        oled.print("sats ");
        if (gps.satellites.isValid()) oled.print(gps.satellites.value());
        else oled.print("-");
        oled.print(" spd ");
        if (gps.speed.isValid()) oled.print(gps.speed.mps(), 1);
        else oled.print("-");
        oled.println(" m/s");
      } else {
        oled.println(toggleOn ? "Enter PIN 1111" : "Toggle OFF");
      }
      oled.print("I1 "); oled.print(stateName(jState[0]));
      oled.print(" "); oled.print(jDist[0], 0); oled.println("m");
      oled.print("I2 "); oled.print(stateName(jState[1]));
      oled.print(" "); oled.print(jDist[1], 0); oled.println("m");
      oled.print("I3 "); oled.print(stateName(jState[2]));
      oled.print(" "); oled.print(jDist[2], 0); oled.println("m");
      int tgt2 = targetJunction();
      if (runActive && tgt2 >= 0 && gps.location.isValid() && !gpsStale) {
        double brg = TinyGPSPlus::courseTo(gps.location.lat(), gps.location.lng(), J_LAT[tgt2], J_LNG[tgt2]);
        double crs = gps.course.isValid() ? gps.course.deg() : 0;
        float spd = gps.speed.isValid() ? (float)gps.speed.mps() : 0;
        oled.print(">> "); oled.print(JNAME[tgt2]);
        oled.print(" "); oled.print(jDist[tgt2], 0); oled.print("m ");
        oled.println(guidanceHint(brg, crs, spd));
      }
      if (gpsStale) oled.println("GPS STALE - NORMAL");
      oled.display();
    }
  }
}
