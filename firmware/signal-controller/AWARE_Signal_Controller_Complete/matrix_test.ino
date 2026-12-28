// AWARE — LED matrix ONLY test (no traffic lights, no ESP-NOW)
// Purpose: prove the matrix, its wiring and its power work, on their own.
//
// Wiring (same as the signal controller):
//   Matrix VCC -> 5V (VIN pin), GND -> GND,
//   DIN -> GPIO 23, CLK -> GPIO 18, CS -> GPIO 5
// Library: MD_MAX72xx by MajicDesigns (already installed).
//
// What you should see: ALL 64 LEDs light up, steady.
//   - All LEDs ON  -> matrix, wiring and power are fine. The fault is
//                      in the signal_controller sketch, not the hardware.
//   - Still dark   -> the fault is in the wiring, the power, or the
//                      module itself. Try the other matrix on the same
//                      wires, and try different jumper wires.

#include <MD_MAX72xx.h>

MD_MAX72XX mx = MD_MAX72XX(MD_MAX72XX::FC16_HW, 5, 1);

void setup() {
  Serial.begin(115200);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 8);
  mx.clear();
  for (uint8_t r = 0; r < 8; r++) {
    for (uint8_t c = 0; c < 8; c++) {
      mx.setPoint(r, c, true);
    }
  }
  Serial.println("Matrix test: all 64 LEDs should be ON");
}

void loop() {
}
