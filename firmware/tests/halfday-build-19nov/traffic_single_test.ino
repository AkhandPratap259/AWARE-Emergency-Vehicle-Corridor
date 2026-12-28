// AWARE — Traffic test, 1 module ONLY (no OLED)
// Built 2026-11-19. FINAL pins — use exactly these, no changes.
// Your module has only 4 pins: GND, R, Y, G. There is NO VCC pin.
// The module gets its power through the R/Y/G pins from the ESP32.
//
// FINAL WIRING — 1 traffic module (I1):
//   GND -> ESP32 GND
//   R   -> GPIO 25
//   Y   -> GPIO 26
//   G   -> GPIO 27
//   ACTIVE_HIGH = true (HIGH = LED on)
//   Serial Monitor: 115200
//
// WHAT YOU SHOULD SEE:
//   Red ON (2s) -> Yellow ON (1s) -> Green ON (2s), then it repeats.
//   Only one colour is on at a time.
//   Serial Monitor prints each step.
//
// If a colour does not light, check wiring/power first —
// GND wire, and R/Y/G wires on the pins labelled R/Y/G on the module.
// Do not change the pins above.

const int PIN_R = 25;
const int PIN_Y = 26;
const int PIN_G = 27;

void show(const char *colour, int pin, int ms) {
  Serial.print(colour);
  Serial.println(" ON");
  digitalWrite(PIN_R, LOW);
  digitalWrite(PIN_Y, LOW);
  digitalWrite(PIN_G, LOW);
  digitalWrite(pin, HIGH);
  delay(ms);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_Y, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  Serial.println("AWARE traffic test — 1 module only");
}

void loop() {
  show("RED", PIN_R, 2000);
  show("YELLOW", PIN_Y, 1000);
  show("GREEN", PIN_G, 2000);
}
