// AWARE — Signal Controller (Junction Unit) — COMPLETE
// Built 2026-11-30. One ESP32 drives all three junctions (I1/I2/I3)
// plus the LED matrix. It receives the Pi's decision by ESP-NOW from
// the ambulance ESP32 and drives the lights. It never decides a state
// itself — the Decision Engine on the ambulance decides; this board
// only carries the decision out, with two safety nets of its own
// (stale fallback, ACTIVE timeout, and a one-ACTIVE safety gate).
//
// WHAT THIS UNIT DOES, IN ORDER:
//   1. Listens by ESP-NOW for the type-10 DecisionPacket from the
//      ambulance (type 1 beacons are counted, not acted on).
//   2. Checks the packet: type must be 10, integrity check must match.
//      A bad packet is counted and ignored — never acted on.
//   3. Applies the three junction states to the traffic modules.
//   4. Drives the LED matrix: scrolling AMBULANCE PASSING while any
//      junction is ACTIVE, CLEAR after a release, AWARE otherwise.
//   5. Safety nets: no valid decision for > 5 s -> all NORMAL (STALE);
//      a junction ACTIVE for > 45 s -> NORMAL (TIMEOUT); more than
//      one ACTIVE in one packet -> only the first stays ACTIVE.
//   6. Optional test button (GPIO 19): runs one local test cycle
//      (PREPARE 1 s -> ACTIVE 6 s -> RELEASE 2.5 s -> NORMAL) without
//      the ambulance, for bench testing.
//
// FINAL PINS — use exactly these, no changes (standing rule 2026-11-19):
//   I1 traffic module (3-in-1): R -> GPIO 25, Y -> GPIO 26, G -> GPIO 27
//   I2 traffic module (3-in-1): R -> GPIO 32, Y -> GPIO 33, G -> GPIO 14
//   I3 traffic module (3-in-1): R -> GPIO 16, Y -> GPIO 17, G -> GPIO 13
//   Traffic modules: 4 pins only — GND, G, Y, R. NO VCC pin. Power comes
//   through the R/Y/G pins from the ESP32. GND -> GND. No resistors
//   (resistors are built into the modules). ACTIVE_HIGH = true.
//   LED matrix (MAX7219 8x8 modules, 2 devices chained): DIN -> GPIO 23,
//   CLK -> GPIO 18, CS -> GPIO 5. VCC -> 5V (or 3V3 if the module
//   allows it — see README), GND -> GND. Second matrix: DIN <- first
//   matrix DOUT, CLK/CS/VCC/GND shared with the first matrix.
//   Test button (OPTIONAL): one pin -> GPIO 19, other pin -> GND,
//   INPUT_PULLUP. If you have no pushbutton, skip the button test.
//   Serial Monitor: 115200.
//
// LIGHTS PER STATE — bench-test rule (user-specified 2026-11-19):
//   NORMAL green, MONITOR green, PREPARE yellow, ACTIVE red,
//   RELEASE yellow. The matrix scrolls AMBULANCE PASSING during ACTIVE.
//
// LIBRARIES (Arduino IDE > Tools > Manage Libraries):
//   MD_Parola, MD_MAX72xx (both by MajicDesigns — matrix text/scroll)
// BOARD: ESP32 Dev Module. Upload, then open Serial Monitor at 115200.
//
// PACKET FORMAT — MUST match ambulance_unit.ino exactly:
//   type 10, i1/i2/i3 (0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE,
//   4 RELEASE), alertV1/alertV2, check = FNV-1a over "AWARE-DEMO-KEY"
//   + packet bytes before "check". Same as the Wokwi builds.

#include <WiFi.h>
#include <esp_now.h>
#include <SPI.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>

// ---------- FINAL CONFIG ----------
const int R_PIN[3] = {25, 32, 16};   // I1, I2, I3 red
const int Y_PIN[3] = {26, 33, 17};   // I1, I2, I3 yellow
const int G_PIN[3] = {27, 14, 13};   // I1, I2, I3 green
const int MATRIX_DIN = 23;
const int MATRIX_CLK = 18;
const int MATRIX_CS = 5;
const int TEST_BTN_PIN = 19;         // optional, GPIO 19 -> GND
const unsigned long STALE_MS = 5000;
const unsigned long ACTIVE_TIMEOUT_MS = 45000;
const unsigned long TEST_PREPARE_MS = 1000;
const unsigned long TEST_ACTIVE_MS = 6000;
const unsigned long TEST_RELEASE_MS = 2500;
const char DEMO_SECRET[] = "AWARE-DEMO-KEY";

// Junction states (must match the Decision Engine)
const uint8_t ST_NORMAL = 0, ST_MONITOR = 1, ST_PREPARE = 2;
const uint8_t ST_ACTIVE = 3, ST_RELEASE = 4;

struct __attribute__((packed)) DecisionPacket {
  uint8_t type;            // 10
  uint8_t i1, i2, i3;      // 0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE, 4 RELEASE
  uint8_t alertV1, alertV2;
  uint16_t check;
};
uint16_t integrityHash(const uint8_t *data, size_t len) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < sizeof(DEMO_SECRET) - 1; i++) {
    h ^= (uint8_t)DEMO_SECRET[i]; h *= 16777619u;
  }
  for (size_t i = 0; i < len; i++) { h ^= data[i]; h *= 16777619u; }
  return (uint16_t)(h ^ (h >> 16));
}

// ---------- STATE ----------
uint8_t jState[3] = {ST_NORMAL, ST_NORMAL, ST_NORMAL};
unsigned long activeSince[3] = {0, 0, 0};
unsigned long lastDecision = 0;
unsigned long decisionsOk = 0, decisionsBad = 0, beaconsSeen = 0;
bool stale = true;

// Test mode (button): 0 = off, 1 = PREPARE, 2 = ACTIVE, 3 = RELEASE
uint8_t testPhase = 0;
unsigned long testPhaseSince = 0;
unsigned long lastBtn = 0;
bool btnPrev = HIGH;

// Matrix: 2 x MAX7219 8x8 modules chained, FC-16 hardware type
MD_Parola matrix = MD_Parola(MD_MAX72XX::FC16_HW, MATRIX_CS, 2);
uint8_t matrixMode = 255;  // 0 = AWARE, 1 = scrolling AMBULANCE PASSING, 2 = CLEAR
// Starts at 255 (not 0): setMatrix(0) returns early when matrixMode is
// already 0, so starting at 0 meant "AWARE" was never drawn and the
// matrix stayed dark. With 255 the first setMatrix(0) really draws it.

// Forward declarations (so the sketch also passes a plain C++ syntax check)
const char* stateName(uint8_t s);
void setLights(int j, uint8_t s);
void applyState(int j, uint8_t s, const char* why);
void setMatrix(uint8_t mode);
void updateMatrix();
void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len);

const char* stateName(uint8_t s) {
  switch (s) {
    case ST_MONITOR: return "MONITOR";
    case ST_PREPARE: return "PREPARE";
    case ST_ACTIVE: return "ACTIVE";
    case ST_RELEASE: return "RELEASE";
    default: return "NORMAL";
  }
}

void setLights(int j, uint8_t s) {
  // Bench-test rule: NORMAL green, MONITOR green, PREPARE yellow,
  // ACTIVE red, RELEASE yellow. Only one colour per junction at a time.
  digitalWrite(R_PIN[j], (s == ST_ACTIVE) ? HIGH : LOW);
  digitalWrite(Y_PIN[j], (s == ST_PREPARE || s == ST_RELEASE) ? HIGH : LOW);
  digitalWrite(G_PIN[j], (s == ST_NORMAL || s == ST_MONITOR) ? HIGH : LOW);
}

void applyState(int j, uint8_t s, const char* why) {
  if (jState[j] == s) return;
  if (s == ST_ACTIVE) activeSince[j] = millis();
  jState[j] = s;
  setLights(j, s);
  Serial.print("[I"); Serial.print(j + 1); Serial.print("] -> ");
  Serial.print(stateName(s)); Serial.print(" ("); Serial.print(why);
  Serial.println(")");
}

void setMatrix(uint8_t mode) {
  if (matrixMode == mode) return;
  matrixMode = mode;
  matrix.displayClear();
  if (mode == 1) {
    matrix.displayScroll("AMBULANCE PASSING", PA_LEFT, PA_SCROLL_LEFT, 60);
  } else if (mode == 2) {
    matrix.displayText("CLEAR", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  } else {
    matrix.displayText("AWARE", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  }
}

void updateMatrix() {
  bool anyActive = (jState[0] == ST_ACTIVE || jState[1] == ST_ACTIVE || jState[2] == ST_ACTIVE);
  bool anyRelease = (jState[0] == ST_RELEASE || jState[1] == ST_RELEASE || jState[2] == ST_RELEASE);
  if (anyActive) setMatrix(1);
  else if (anyRelease) setMatrix(2);
  else setMatrix(0);
  if (matrix.displayAnimate()) {
    // Scrolling text finished one pass — restart it so it keeps scrolling
    // while a junction is ACTIVE; static texts just stay put.
    if (matrixMode == 1) matrix.displayReset();
  }
}

void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  (void)info;
  if (len < 1) return;
  if (data[0] == 1) { beaconsSeen++; return; }  // ambulance beacon: count only
  if (data[0] != 10 || len < (int)sizeof(DecisionPacket)) return;
  DecisionPacket d;
  memcpy(&d, data, sizeof(d));
  uint16_t want = integrityHash((uint8_t*)&d, sizeof(d) - sizeof(d.check));
  if (d.check != want) {
    decisionsBad++;
    Serial.print("[ESP-NOW] BAD packet ignored (check mismatch), total bad: ");
    Serial.println(decisionsBad);
    return;
  }
  decisionsOk++;
  lastDecision = millis();
  if (stale) { stale = false; Serial.println("[ESP-NOW] link live again — decisions flowing"); }
  // Safety gate: at most one ACTIVE. Keep the first, demote the rest.
  uint8_t s[3] = {d.i1, d.i2, d.i3};
  bool seenActive = false;
  for (int j = 0; j < 3; j++) {
    if (s[j] > ST_RELEASE) s[j] = ST_NORMAL;  // impossible state -> NORMAL
    if (s[j] == ST_ACTIVE) {
      if (seenActive) { s[j] = ST_PREPARE; Serial.println("[SAFETY GATE] second ACTIVE demoted to PREPARE"); }
      else seenActive = true;
    }
  }
  if (testPhase != 0) {
    Serial.println("[TEST] real decision ignored — test mode running");
    return;
  }
  for (int j = 0; j < 3; j++) applyState(j, s[j], "decision");
  updateMatrix();
}

void selfTest() {
  // Boot check: each junction R -> Y -> G once, 300 ms each, then NORMAL.
  // If a colour does not light, check that module's pin first — do not
  // change the pins.
  Serial.println("[SELF-TEST] each junction R, Y, G in turn");
  for (int j = 0; j < 3; j++) {
    digitalWrite(R_PIN[j], HIGH); delay(300); digitalWrite(R_PIN[j], LOW);
    digitalWrite(Y_PIN[j], HIGH); delay(300); digitalWrite(Y_PIN[j], LOW);
    digitalWrite(G_PIN[j], HIGH); delay(300); digitalWrite(G_PIN[j], LOW);
  }
  for (int j = 0; j < 3; j++) setLights(j, ST_NORMAL);
  setMatrix(0);
  Serial.println("[SELF-TEST] done — all junctions NORMAL, matrix AWARE");
}

void setup() {
  Serial.begin(115200);
  for (int j = 0; j < 3; j++) {
    pinMode(R_PIN[j], OUTPUT); pinMode(Y_PIN[j], OUTPUT); pinMode(G_PIN[j], OUTPUT);
    setLights(j, ST_NORMAL);
  }
  pinMode(TEST_BTN_PIN, INPUT_PULLUP);
  // WiFi + ESP-NOW FIRST: starting the radio draws a short current
  // spike. If the matrix is set up before that spike, the voltage dip
  // can wipe the matrix chips' setup and they wake up random — a
  // different display on every EN press. So the radio starts first,
  // the power settles, and the matrix is set up LAST.
  WiFi.mode(WIFI_STA);
  Serial.print("[WiFi] controller MAC: "); Serial.println(WiFi.macAddress());
  if (esp_now_init() != ESP_OK) { Serial.println("[ESP-NOW] init FAILED"); }
  else { esp_now_register_recv_cb(onReceive); }
  Serial.println("[ESP-NOW] listening for type-10 decisions");
  delay(500);  // let the power rail settle after the radio startup
  matrix.begin();
  matrix.setIntensity(3);  // FINAL value. Two matrices at 8 draw so much
  // current from the USB that the 5 V line sags and the traffic modules
  // go dull. At 3 the matrices stay clearly visible and the traffic
  // modules stay bright. Do not raise this number.
  matrix.displayClear();
  setMatrix(0);
  Serial.println("AWARE SIGNAL CONTROLLER — boot complete");
  Serial.println("Waiting for the ambulance decision (or press TEST button, GPIO 19)");
  selfTest();
}

void loop() {
  // --- Test button (optional): press once for one local test cycle ---
  bool btn = digitalRead(TEST_BTN_PIN);
  if (btn == LOW && btnPrev == HIGH && millis() - lastBtn > 300 && testPhase == 0) {
    lastBtn = millis();
    testPhase = 1; testPhaseSince = millis();
    applyState(0, ST_PREPARE, "TEST button");
    Serial.println("[TEST] test cycle started: I1 PREPARE 1 s -> ACTIVE 6 s -> RELEASE 2.5 s");
  }
  btnPrev = btn;
  if (testPhase == 1 && millis() - testPhaseSince >= TEST_PREPARE_MS) {
    testPhase = 2; testPhaseSince = millis();
    applyState(0, ST_ACTIVE, "TEST button");
    updateMatrix();
  } else if (testPhase == 2 && millis() - testPhaseSince >= TEST_ACTIVE_MS) {
    testPhase = 3; testPhaseSince = millis();
    applyState(0, ST_RELEASE, "TEST button");
    updateMatrix();
  } else if (testPhase == 3 && millis() - testPhaseSince >= TEST_RELEASE_MS) {
    testPhase = 0;
    applyState(0, ST_NORMAL, "TEST button");
    updateMatrix();
    Serial.println("[TEST] test cycle done — I1 NORMAL, listening again");
  }

  // --- Stale fallback: no valid decision for > 5 s -> all NORMAL ---
  if (!stale && testPhase == 0 && millis() - lastDecision > STALE_MS) {
    stale = true;
    Serial.println("[STALE] no decision for 5 s — all junctions NORMAL");
    for (int j = 0; j < 3; j++) applyState(j, ST_NORMAL, "STALE");
    updateMatrix();
  }

  // --- ACTIVE timeout: a junction ACTIVE for > 45 s -> NORMAL ---
  if (testPhase == 0) {
    for (int j = 0; j < 3; j++) {
      if (jState[j] == ST_ACTIVE && activeSince[j] != 0 &&
          millis() - activeSince[j] > ACTIVE_TIMEOUT_MS) {
        Serial.print("[TIMEOUT] I"); Serial.print(j + 1);
        Serial.println(" ACTIVE 45 s without passage — NORMAL");
        applyState(j, ST_NORMAL, "TIMEOUT");
        updateMatrix();
      }
    }
  }

  // --- Matrix animation step (must run every loop) ---
  updateMatrix();
  delay(10);
}
