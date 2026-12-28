// AWARE — LED matrices ONLY test (no traffic, no WiFi, no ESP-NOW)
// Purpose: prove the two chained matrices work together, on their own,
// and find out exactly where the sync is breaking.
//
// This sketch does NOTHING except drive the two matrices. If this test
// shows the right patterns, the chain and the wiring are correct and
// the fault was in the full signal-controller sketch (or a wire that
// got reseated). If this test shows the WRONG patterns, the fault is
// in the chain wiring or a jumper wire — and the Serial messages below
// will tell you exactly which one.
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
//   match what you see on the matrices.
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

void setup() {
  Serial.begin(115200);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 3);
  mx.clear();
  Serial.println("MATRIX-ONLY TEST — two chained matrices, CS=5, 2 devices");
  Serial.println("The messages below must match what you see on the matrices.");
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

  // C — one dot sweeping left to right across BOTH matrices
  Serial.println("[C] one dot sweeping left to right across BOTH matrices");
  for (uint8_t c = 0; c < 16; c++) {
    mx.clear();
    mx.setPoint(3, c, true);  // middle row, column 0..15 across both
    delay(150);
  }
  mx.clear();
  delay(500);

  // D — BOTH on together
  deviceOn(0); deviceOn(1);
  Serial.println("[D] BOTH matrices all ON together  (3 seconds)");
  delay(3000);
  mx.clear();
  Serial.println("--- repeat ---");
  delay(500);
}
