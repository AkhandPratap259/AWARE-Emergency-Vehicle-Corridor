// AWARE — Traffic test, 3 x 3-in-1 modules (1 module = 1 junction)
// Built 2026-11-19. FINAL pins — use exactly these, no changes.
// Each module has only 4 pins: GND, G, Y, R. There is NO VCC pin.
// The module gets its power through the R/Y/G pins from the ESP32.
// Only 3 of the 9 purchased modules are used (1 per junction).
// The other 6 are spares.
//
// FINAL WIRING — Signal Controller ESP32:
//   All 3 modules: GND -> GND (only)
//   I1 module: R -> GPIO 25, Y -> GPIO 26, G -> GPIO 27
//   I2 module: R -> GPIO 32, Y -> GPIO 33, G -> GPIO 14
//   I3 module: R -> GPIO 16, Y -> GPIO 17, G -> GPIO 13
//   ACTIVE_HIGH = true (HIGH = LED on)
//   No resistors needed — they are built into the modules.
//   Serial Monitor: 115200
//
// WHAT YOU SHOULD SEE:
//   I1 cycles Red (2s) -> Yellow (1s) -> Green (2s),
//   then I2 does the same, then I3 does the same, then it repeats.
//   Only one colour is on at a time on each module.
//   Serial Monitor prints each step.
//
// If a colour does not light, check that module's R/Y/G wire
// and its GND wire first — do not change the pins above.

const int I1_R = 25, I1_Y = 26, I1_G = 27;
const int I2_R = 32, I2_Y = 33, I2_G = 14;
const int I3_R = 16, I3_Y = 17, I3_G = 13;

void allOff() {
  int pins[] = {I1_R, I1_Y, I1_G, I2_R, I2_Y, I2_G, I3_R, I3_Y, I3_G};
  for (int i = 0; i < 9; i++) digitalWrite(pins[i], LOW);
}

void show(const char *junction, const char *colour, int pin, int ms) {
  Serial.print(junction);
  Serial.print(" ");
  Serial.println(colour);
  allOff();
  digitalWrite(pin, HIGH);
  delay(ms);
}

void cycle(const char *junction, int r, int y, int g) {
  show(junction, "RED", r, 2000);
  show(junction, "YELLOW", y, 1000);
  show(junction, "GREEN", g, 2000);
}

void setup() {
  Serial.begin(115200);
  int pins[] = {I1_R, I1_Y, I1_G, I2_R, I2_Y, I2_G, I3_R, I3_Y, I3_G};
  for (int i = 0; i < 9; i++) pinMode(pins[i], OUTPUT);
  allOff();
  Serial.println("AWARE traffic test — 3 x 3-in-1 modules");
}

void loop() {
  cycle("I1", I1_R, I1_Y, I1_G);
  cycle("I2", I2_R, I2_Y, I2_G);
  cycle("I3", I3_R, I3_Y, I3_G);
}
