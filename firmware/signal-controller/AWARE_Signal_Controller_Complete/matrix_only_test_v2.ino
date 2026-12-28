// AWARE — LED matrices ONLY test v2 (no traffic, no WiFi, no ESP-NOW)
// v2: uses ONLY setRow — the call that worked in phases A and B of v1.
// In v1, phases A and B (setRow) worked, then the test stopped in
// phase C, whose dot sweep used setPoint. So v2 does the same dot
// sweep by setting row bits directly with setRow, and keeps everything
// else identical. If v2 runs all the way through and repeats, the
// chain is proven and setPoint was the problem. If v2 also stops,
// the Serial Monitor's last line tells us exactly where.
//
// WIRING — chained, matrices only (traffic modules disconnected):
//   Matrix 1 (first, DIN from the ESP32):
//     VCC -> 5V (VIN pin), GND -> GND,
//     DIN -> GPIO 23, CLK -> GPIO 18, CS -> GPIO 5
//   Matrix 2 (second, DIN from Matrix 1):
//     VCC -> 5V (VIN pin), GND -> GND,
//     DIN -> Matrix 1 DOUT, CLK -> GPIO 18, CS -> GPIO 5
//   Power: laptop USB is enough for this test (intensity 3, small load).
//   Keep the Serial Monitor open at 115200 — the messages below must
//   match what you see on the matrices. If the test stops, tell me
//   the LAST line the Serial Monitor printed.
//
// LIBRARY: MD_MAX72xx by MajicDesigns (already installed).
// BOARD: ESP32 Dev Module.

#include <MD_MAX72xx.h>

// CS = GPIO 5, 2 devices chained, FC-16 hardware type
MD_MAX72XX mx = MD_MAX72XX(MD_MAX72XX::FC16_HW, 5, 2);

void deviceOn(uint8_t dev) {
  for (uint8_t r = 0; r < 8; r++) mx.setRow(dev, r, 0xFF);
}
void deviceOff(uint8_t dev) {
  for (uint8_t r = 0; r < 8; r++) mx.setRow(dev, r, 0x00);
}
void clearAll() {
  for (uint8_t d = 0; d < 2; d++)
    for (uint8_t r = 0; r < 8; r++) mx.setRow(d, r, 0x00);
}

void setup() {
  Serial.begin(115200);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 3);
  clearAll();
  Serial.println("MATRIX-ONLY TEST v2 — setRow only, 2 devices");
  Serial.println("LEFT = the matrix whose DIN goes to GPIO 23.");
  Serial.println("RIGHT = the chained matrix (DIN from the first matrix DOUT).");
}

void loop() {
  // A — LEFT only
  deviceOff(1); deviceOn(0);
  Serial.println("[A] LEFT all ON, RIGHT off  (3 seconds)");
  delay(3000);

  // B — RIGHT only
  deviceOff(0); deviceOn(1);
  Serial.println("[B] LEFT off, RIGHT all ON  (3 seconds)");
  delay(3000);

  // C — one dot sweeping left to right across BOTH matrices.
  // Done with setRow only: the dot is one bit in row 3.
  // Global column c -> device c/8, local column c%8, bit 0x80>>col.
  Serial.println("[C] one dot sweeping left to right across BOTH matrices");
  clearAll();
  for (uint8_t c = 0; c < 16; c++) {
    uint8_t dev = c / 8;
    uint8_t col = c % 8;
    mx.setRow(0, 3, 0x00);
    mx.setRow(1, 3, 0x00);
    mx.setRow(dev, 3, (0x80 >> col));
    delay(150);
  }
  clearAll();
  delay(500);

  // D — BOTH on together
  deviceOn(0); deviceOn(1);
  Serial.println("[D] BOTH matrices all ON together  (3 seconds)");
  delay(3000);
  clearAll();
  Serial.println("--- repeat ---");
  delay(500);
}
