// AWARE — Signal Controller (Junction Unit) — DIRECT SPI, PARALLEL, 4 MATRICES (M4 STEP)
//
// Prepared 2026-12-18 from the M3-step sketch
// AWARE_Signal_Controller_M3.ino. ONLY the matrix count changed:
// M4 added on CS GPIO 15 (the settled plan), display width
// 24 -> 32 columns. Junction pins, packet format, safety gate,
// stale/timeout fallbacks and intensity 3 are unchanged.
// Use ONLY after M3 (CS GPIO 19) is proven on the junction unit
// on USB power with no resets, flicker, dimming or dark matrix.
// The GPIO 19 test button is gone (that pin is now M3 CS); send 't'
// in Serial Monitor for the same local test cycle.
// Built 2026-12-01. Same as signal_controller_direct_spi.ino, but for
// PARALLEL matrix wiring instead of a daisy chain.
//
// WHY THIS VERSION EXISTS:
// The daisy chain (M1 DOUT -> M2 DIN) would not drive M2 in the full
// controller — M2 lit briefly at boot then went dark, and re-seating
// the wires changed nothing. The user then wired BOTH matrices' DIN
// straight to the ESP32 (GPIO 23) and both work — but both show the
// SAME picture, because with one shared CS they both latch the same
// 16 bits. This version fixes that by giving M2 its OWN CS pin
// (GPIO 4). DIN/CLK stay shared (parallel), but each matrix is
// selected separately, so each gets its own 8 columns and together
// they make one 32-wide display. No NOOP, no chain, just 16 bits
// per matrix per write.
//
// WHAT THIS UNIT DOES, IN ORDER:
//   1. Listens by ESP-NOW for the type-10 DecisionPacket from the
//      ambulance (type 1 beacons are counted, not acted on).
//   2. Checks the packet: type must be 10, integrity check must match.
//      A bad packet is counted and ignored — never acted on.
//   3. Applies the three junction states to the traffic modules.
//   4. Drives the LED matrix (direct SPI): scrolling AMBULANCE PASSING
//      while any junction is ACTIVE, CLEAR after a release, AWARE
//      otherwise. All three messages scroll (each is wider than the
//      32-column display).
//   5. Safety nets: no valid decision for > 5 s -> all NORMAL (STALE);
//      a junction ACTIVE for > 45 s -> NORMAL (TIMEOUT); more than
//      one ACTIVE in one packet -> only the first stays ACTIVE.
//   6. Serial 't' test: runs one local test cycle without the
//      ambulance, for bench testing (GPIO 19 is now M3 CS).
//
// FINAL PINS — use exactly these, no changes (standing rule 2026-11-19):
//   I1 traffic module (3-in-1): R -> GPIO 25, Y -> GPIO 26, G -> GPIO 27
//   I2 traffic module (3-in-1): R -> GPIO 32, Y -> GPIO 33, G -> GPIO 14
//   I3 traffic module (3-in-1): R -> GPIO 22, Y -> GPIO 21, G -> GPIO 13
//   (I3 R/Y moved off GPIO 16/17 on 2026-12-09 — the board has no GPIO
//   16/17. GPIO 4 is NOT free: it is M2's matrix CS. G stays GPIO 13.)
//   Traffic modules: 4 pins only — GND, G, Y, R. NO VCC pin. Power comes
//   through the R/Y/G pins from the ESP32. GND -> GND. No resistors
//   (resistors are built into the modules). ACTIVE_HIGH = true.
//   LED matrix (MAX7219 8x8 modules, 4 devices in PARALLEL, NOT chained):
//   DIN -> GPIO 23 (ALL matrices), CLK -> GPIO 18 (ALL matrices),
//   M1 CS -> GPIO 5, M2 CS -> GPIO 4, M3 CS -> GPIO 19,
//   M4 CS -> GPIO 15 (separate CS so
//   each matrix gets its own data). VCC -> 3V3, GND -> GND.
//   Every DIN goes straight to GPIO 23 — never DOUT -> DIN chained.
//   DOUT pins stay unconnected. Remove any old test-button wire from
//   GPIO 19 before wiring M3 CS there.
//   Serial Monitor: 115200.
//
// LIGHTS PER STATE — bench-test rule (user-specified 2026-11-19):
//   NORMAL green, MONITOR green, PREPARE yellow, ACTIVE red,
//   RELEASE yellow.
//
// LIBRARIES (Arduino IDE > Tools > Manage Libraries):
//   NONE for the matrix (direct SPI only). WiFi + esp_now are built in.
// BOARD: ESP32 Dev Module. Upload, then open Serial Monitor at 115200.
//
// PACKET FORMAT — MUST match ambulance_unit.ino exactly:
//   type 10, i1/i2/i3 (0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE,
//   4 RELEASE), alertV1/alertV2, check = FNV-1a over "AWARE-DEMO-KEY"
//   + packet bytes before "check". Same as the Wokwi builds.

#include <WiFi.h>
#include <esp_now.h>
#include <SPI.h>

// ---------- FINAL CONFIG ----------
const int R_PIN[3] = {25, 32, 22};   // I1, I2, I3 red (I3 R was 16)
const int Y_PIN[3] = {26, 33, 21};   // I1, I2, I3 yellow (I3 Y was 17)
const int G_PIN[3] = {27, 14, 13};   // I1, I2, I3 green
const int MATRIX_CS[4] = {4, 5, 19, 15}; // PHYSICAL order left->right as fixed in breadboard 18 Dec: M2(CS4), M1(CS5), M3(CS19), M4(CS15)
const int NUM_MATRICES = 4;
const unsigned long STALE_MS = 5000;
const unsigned long ACTIVE_TIMEOUT_MS = 45000;
const unsigned long TEST_PREPARE_MS = 1000;
const unsigned long TEST_ACTIVE_MS = 15000;
const unsigned long TEST_RELEASE_MS = 8000;
const unsigned long SCROLL_MS = 150;      // one column every 150 ms
const unsigned long REINIT_MS = 2000;     // re-init all chips every 2 s (safety)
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

// ---------- MATRIX — DIRECT SPI ----------
// MAX7219 registers
const uint8_t REG_NOOP      = 0x00;
const uint8_t REG_DECODE    = 0x09;
const uint8_t REG_INTENSITY = 0x0A;
const uint8_t REG_SCANLIMIT = 0x0B;
const uint8_t REG_SHUTDOWN  = 0x0C;
const uint8_t REG_TEST      = 0x0F;

// Write one register on one device.
// PARALLEL wiring: all matrices share DIN (GPIO 23) and CLK (GPIO 18),
// but each has its OWN CS pin (M1 = GPIO 5, M2 = GPIO 4, M3 = GPIO 19, M4 = GPIO 15).
// To write to one matrix, pull only ITS CS LOW, send just 16 bits
// [reg, data], then pull its CS HIGH. The other CS pins stay HIGH, so
// those matrices ignore the data. No NOOP, no chain.
void maxWrite(uint8_t dev, uint8_t reg, uint8_t data) {
  SPI.beginTransaction(SPISettings(100000, MSBFIRST, SPI_MODE0));
  int csPin = MATRIX_CS[dev];
  digitalWrite(csPin, LOW);
  SPI.transfer(reg); SPI.transfer(data);
  digitalWrite(csPin, HIGH);
  SPI.endTransaction();
  delayMicroseconds(50);  // let the lines settle before the next write
}

void maxInit(uint8_t dev) {
  maxWrite(dev, REG_TEST, 0x00);       // display test off
  maxWrite(dev, REG_DECODE, 0x00);     // no decode
  maxWrite(dev, REG_SCANLIMIT, 0x07);  // all 8 digits
  maxWrite(dev, REG_INTENSITY, 0x03);  // intensity 3 (FINAL value)
  maxWrite(dev, REG_SHUTDOWN, 0x01);   // normal operation
  for (uint8_t d = 1; d <= 8; d++) maxWrite(dev, d, 0x00); // clear digits
}

void maxInitAll() {
  for (int dev = 0; dev < NUM_MATRICES; dev++) maxInit(dev);
}

// ---------- 5x7 FONT ----------
// Each glyph = 5 bytes, one per column (left to right).
// Within a byte, bit 0 = TOP row, bit 6 = BOTTOM row, bit 7 unused.
// Only the characters used by AWARE / AMBULANCE PASSING / CLEAR are here.
const uint8_t FONT_SPACE[5] = {0x00, 0x00, 0x00, 0x00, 0x00};
const uint8_t FONT_A[5] = {0x7E, 0x09, 0x09, 0x09, 0x7E};
const uint8_t FONT_B[5] = {0x7F, 0x49, 0x49, 0x49, 0x36};
const uint8_t FONT_C[5] = {0x3E, 0x41, 0x41, 0x41, 0x41};
const uint8_t FONT_E[5] = {0x7F, 0x49, 0x49, 0x49, 0x49};
const uint8_t FONT_G[5] = {0x3E, 0x41, 0x41, 0x49, 0x39};
const uint8_t FONT_I[5] = {0x41, 0x41, 0x7F, 0x41, 0x41};
const uint8_t FONT_L[5] = {0x7F, 0x40, 0x40, 0x40, 0x40};
const uint8_t FONT_M[5] = {0x7F, 0x02, 0x04, 0x02, 0x7F};
const uint8_t FONT_N[5] = {0x7F, 0x02, 0x04, 0x08, 0x7F};
const uint8_t FONT_P[5] = {0x7F, 0x09, 0x09, 0x09, 0x06};
const uint8_t FONT_R[5] = {0x7F, 0x09, 0x19, 0x29, 0x46};
const uint8_t FONT_S[5] = {0x46, 0x49, 0x49, 0x49, 0x31};
const uint8_t FONT_U[5] = {0x3F, 0x40, 0x40, 0x40, 0x3F};
const uint8_t FONT_W[5] = {0x7F, 0x20, 0x10, 0x20, 0x7F};

const uint8_t* getGlyph(char c) {
  switch (c) {
    case 'A': return FONT_A;
    case 'B': return FONT_B;
    case 'C': return FONT_C;
    case 'E': return FONT_E;
    case 'G': return FONT_G;
    case 'I': return FONT_I;
    case 'L': return FONT_L;
    case 'M': return FONT_M;
    case 'N': return FONT_N;
    case 'P': return FONT_P;
    case 'R': return FONT_R;
    case 'S': return FONT_S;
    case 'U': return FONT_U;
    case 'W': return FONT_W;
    default: return FONT_SPACE;  // space and any unknown char = blank
  }
}

// Render one frame of scrolling text into the framebuffer and write it.
// text: the message. scrollPos: left edge of the 32-column window into
// the text strip (each char = 6 columns: 5 px + 1 spacing). The window
// moves right as scrollPos grows, so the text moves left on the display.
// Display: 32 columns (0-31), 8 rows (0-7, top to bottom).
// fb[row][dev]: digit register for row (row+1) on dev; bit 7 = leftmost
// column of that device, bit 0 = rightmost.
void renderText(const char* text, int scrollPos) {
  uint8_t fb[8][4] = {0};
  int textLen = strlen(text);
  int totalWidth = textLen * 6;
  for (int dispCol = 0; dispCol < 32; dispCol++) {
    int textCol = scrollPos + dispCol;
    if (textCol < 0 || textCol >= totalWidth) continue;
    int charIdx = textCol / 6;
    int colInChar = textCol % 6;
    if (colInChar == 5) continue;  // spacing column, blank
    const uint8_t* glyph = getGlyph(text[charIdx]);
    uint8_t colData = glyph[colInChar];  // 7 bits, bit 0 = top row
    int dev = dispCol / 8;
    int colInDev = dispCol % 8;
    // 18 Dec: matrices fixed in breadboard rotated, text appeared
    // 90 degrees CLOCKWISE. Pre-rotate each 8x8 in software 90 degrees
    // COUNTER-clockwise to cancel it: desired pixel (row, col) is
    // written at software (7-col, row). Nothing else changes.
    for (int row = 0; row < 7; row++) {
      if (colData & (1 << row)) {
        int swRow = 7 - colInDev;
        int swBit = 7 - row;  // software column = desired row
        fb[swRow][dev] |= (1 << swBit);
      }
    }
  }
  for (int row = 0; row < 8; row++) {
    for (int dev = 0; dev < NUM_MATRICES; dev++) {
      maxWrite(dev, row + 1, fb[row][dev]);
    }
  }
}

// ---------- STATE ----------
uint8_t jState[3] = {ST_NORMAL, ST_NORMAL, ST_NORMAL};
unsigned long activeSince[3] = {0, 0, 0};
unsigned long lastDecision = 0;
unsigned long decisionsOk = 0, decisionsBad = 0, beaconsSeen = 0;
bool stale = true;

// Test mode (Serial 't'): 0 = off, 1 = PREPARE, 2 = ACTIVE, 3 = RELEASE
uint8_t testPhase = 0;
unsigned long testPhaseSince = 0;

// Matrix text: 0 = AWARE, 1 = AMBULANCE PASSING, 2 = CLEAR
uint8_t matrixMode = 255;  // starts at 255 so the first setMatrix(0) draws
const char* matrixText = "AWARE";
int scrollPos = -32;
unsigned long lastScroll = 0;
unsigned long lastReinit = 0;
unsigned long lastBeaconPrint = 0;

// Forward declarations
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
  if (mode == 1) matrixText = "AMBULANCE PASSING";
  else if (mode == 2) matrixText = "CLEAR";
  else matrixText = "AWARE";
  scrollPos = -32;  // restart the scroll so the text enters from the right
  maxInitAll();     // clear any scrambled register on a mode change
  renderText(matrixText, scrollPos);
  lastScroll = millis();
}

void updateMatrix() {
  bool anyActive = (jState[0] == ST_ACTIVE || jState[1] == ST_ACTIVE || jState[2] == ST_ACTIVE);
  bool anyRelease = (jState[0] == ST_RELEASE || jState[1] == ST_RELEASE || jState[2] == ST_RELEASE);
  if (anyActive) setMatrix(1);
  else if (anyRelease) setMatrix(2);
  else setMatrix(0);
  // Scroll one column every SCROLL_MS; re-rendering also corrects any
  // stray pixel from a rare bit error.
  if (millis() - lastScroll >= SCROLL_MS) {
    lastScroll = millis();
    int totalWidth = (int)strlen(matrixText) * 6;
    scrollPos++;
    if (scrollPos > totalWidth) scrollPos = -32;
    renderText(matrixText, scrollPos);
  }
  // Safety re-init every 2 s: clears any control register that got
  // scrambled during the run, then redraws the current frame. (M2 was
  // going dark after 2-3 AWARE cycles and only came back on boot or
  // mode change — both call maxInitAll. A 2 s re-init keeps it alive
  // before it can sleep.)
  if (millis() - lastReinit >= REINIT_MS) {
    lastReinit = millis();
    maxInitAll();
    renderText(matrixText, scrollPos);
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
  for (int dev = 0; dev < NUM_MATRICES; dev++) {
    pinMode(MATRIX_CS[dev], OUTPUT);
    digitalWrite(MATRIX_CS[dev], HIGH);
  }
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
  // SS = -1: no automatic CS pin — all CS pins are driven by hand
  // in maxWrite (M1 = GPIO 5, M2 = GPIO 4, M3 = GPIO 19).
  SPI.begin(18, -1, 23, -1);  // SCK, MISO (none), MOSI, SS (none)
  maxInitAll();
  lastReinit = millis();
  setMatrix(0);
  Serial.println("AWARE SIGNAL CONTROLLER (DIRECT SPI, PARALLEL, 4 MATRICES, ORDER M2-M1-M3-M4, ROTATION FIXED, 2s re-init) — boot complete");
  Serial.println("Waiting for the ambulance decision (or send 't' for a test cycle)");
  selfTest();
}

void loop() {
  // --- Serial 't': one local test cycle (GPIO 19 is M3 CS now) ---
  if (Serial.available() > 0) {
    char c = Serial.read();
    if ((c == 't' || c == 'T') && testPhase == 0) {
      testPhase = 1; testPhaseSince = millis();
      applyState(0, ST_PREPARE, "TEST serial");
      Serial.println("[TEST] test cycle started: I1 PREPARE 1 s -> ACTIVE 15 s -> RELEASE 8 s");
    }
  }
  if (testPhase == 1 && millis() - testPhaseSince >= TEST_PREPARE_MS) {
    testPhase = 2; testPhaseSince = millis();
    applyState(0, ST_ACTIVE, "TEST serial");
    updateMatrix();
  } else if (testPhase == 2 && millis() - testPhaseSince >= TEST_ACTIVE_MS) {
    testPhase = 3; testPhaseSince = millis();
    applyState(0, ST_RELEASE, "TEST serial");
    updateMatrix();
  } else if (testPhase == 3 && millis() - testPhaseSince >= TEST_RELEASE_MS) {
    testPhase = 0;
    applyState(0, ST_NORMAL, "TEST serial");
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

  // --- Link check: every 5 s, report how many ambulance beacons heard ---
  if (millis() - lastBeaconPrint >= 5000) {
    lastBeaconPrint = millis();
    if (beaconsSeen > 0) {
      Serial.print("[ESP-NOW] beacons heard from ambulance: ");
      Serial.println(beaconsSeen);
    }
  }

  // --- Matrix scroll / refresh step (must run every loop) ---
  updateMatrix();
  delay(10);
}
