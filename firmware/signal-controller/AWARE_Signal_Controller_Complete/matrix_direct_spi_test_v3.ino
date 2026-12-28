// AWARE — LED matrices DIRECT SPI test v3 (no library at all)
// v3: slowest, most robust SPI settings.
// Changes from v2:
//   - SPI clock 100 kHz (was 500 kHz) — the signal gets far more time
//     to settle on the long jumper wires, so a marginal 3.3 V logic
//     level is much less likely to be misread by the 5 V chips.
//   - MISO disabled (no pin) — the MAX7219 never sends data back, so
//     the floating MISO input is removed entirely.
//   - 50 us settle delay after every CS transaction.
//   - Re-init of BOTH chips at the start of every cycle (kept from v2).
//   - Sweep step slowed to 200 ms so the line is easy to follow.
//
// Why: v2 initializes correctly and steps 1 and 2 (LEFT only, RIGHT
// only) always work, but steps 3 (line sweep) and 4 (both on) break
// SOMETIMES, and sometimes the whole cycle is correct. That is an
// intermittent bit error in the SPI data — the more writes a step
// makes, the more likely one is misread. Step 3 makes the most writes,
// so it fails most often. Slowing the clock and letting each write
// settle is the direct fix for a marginal signal.
//
// If v3 runs correctly cycle after cycle, the settings are confirmed
// and the same settings go into the signal controller.
//
// WIRING — chained, matrices only (traffic modules disconnected):
//   Matrix 1 (first, DIN from the ESP32):
//     VCC -> 5V (VIN pin), GND -> GND,
//     DIN -> GPIO 23, CLK -> GPIO 18, CS -> GPIO 5
//   Matrix 2 (second, DIN from Matrix 1):
//     VCC -> 5V (VIN pin), GND -> GND,
//     DIN -> Matrix 1 DOUT, CLK -> GPIO 18, CS -> GPIO 5
//   Power: laptop USB is enough for this test (intensity 3, small load).
//   Keep the Serial Monitor open at 115200 — it prints the cycle number.
//
// BOARD: ESP32 Dev Module. Hardware VSPI bus (SCK 18, MOSI 23, CS 5),
// SPI mode 0, MSB first.

#include <SPI.h>

const int CS_PIN = 5;

// MAX7219 registers
const uint8_t REG_NOOP      = 0x00;
const uint8_t REG_DECODE    = 0x09;
const uint8_t REG_INTENSITY = 0x0A;
const uint8_t REG_SCANLIMIT = 0x0B;
const uint8_t REG_SHUTDOWN  = 0x0C;
const uint8_t REG_TEST      = 0x0F;

unsigned long cycleCount = 0;

// Write one register on one device.
// dev 0 = near chip (DIN from ESP32), dev 1 = far chip (DIN from dev 0 DOUT).
// One CS transaction sends 32 bits: the first 16 bits clocked in end up
// in dev 1, the last 16 bits end up in dev 0.
void maxWrite(uint8_t dev, uint8_t reg, uint8_t data) {
  SPI.beginTransaction(SPISettings(100000, MSBFIRST, SPI_MODE0));
  digitalWrite(CS_PIN, LOW);
  if (dev == 1) {
    SPI.transfer(reg); SPI.transfer(data);        // goes to dev 1
    SPI.transfer(REG_NOOP); SPI.transfer(0x00);   // stays in dev 0
  } else {
    SPI.transfer(REG_NOOP); SPI.transfer(0x00);   // goes to dev 1
    SPI.transfer(reg); SPI.transfer(data);         // stays in dev 0
  }
  digitalWrite(CS_PIN, HIGH);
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

// Set all 8 digit registers of one device to the same value.
void setAll(uint8_t dev, uint8_t val) {
  for (uint8_t d = 1; d <= 8; d++) maxWrite(dev, d, val);
}

void setup() {
  Serial.begin(115200);
  pinMode(CS_PIN, OUTPUT);
  digitalWrite(CS_PIN, HIGH);
  SPI.begin(18, -1, 23, CS_PIN);  // SCK, MISO (none), MOSI, SS (VSPI)
  maxInit(0);
  maxInit(1);
  Serial.println("DIRECT SPI MATRIX TEST v3 — no library, re-init every cycle, 100 kHz");
  Serial.println("LEFT = device 0 (DIN from GPIO 23). RIGHT = device 1 (chained).");
}

void loop() {
  // Re-initialize BOTH chips at the start of every cycle. This clears
  // any control register that got scrambled during the previous cycle.
  cycleCount++;
  maxInit(0);
  maxInit(1);
  Serial.print("--- cycle ");
  Serial.print(cycleCount);
  Serial.println(" ---");

  // Step 1 — LEFT only
  setAll(1, 0x00); setAll(0, 0xFF);
  Serial.println("[1] LEFT all ON, RIGHT off  (3 seconds)");
  delay(3000);

  // Step 2 — RIGHT only
  setAll(0, 0x00); setAll(1, 0xFF);
  Serial.println("[2] LEFT off, RIGHT all ON  (3 seconds)");
  delay(3000);

  // Step 3 — one vertical line sweeping left to right across BOTH matrices.
  // For each global column c (0..15): device c/8, local column c%8,
  // bitmask 0x80>>col, written to all 8 digit registers of that device.
  // If the line moves right-to-left instead, that is only the module
  // orientation — what matters is that it crosses from one matrix to
  // the other without jumping or vanishing.
  Serial.println("[3] one vertical line sweeping left to right across BOTH matrices");
  setAll(0, 0x00); setAll(1, 0x00);
  for (uint8_t c = 0; c < 16; c++) {
    uint8_t dev = c / 8;
    uint8_t col = c % 8;
    uint8_t mask = (0x80 >> col);
    setAll(0, 0x00); setAll(1, 0x00);
    for (uint8_t d = 1; d <= 8; d++) maxWrite(dev, d, mask);
    delay(200);
  }
  setAll(0, 0x00); setAll(1, 0x00);
  delay(500);

  // Step 4 — BOTH on
  setAll(0, 0xFF); setAll(1, 0xFF);
  Serial.println("[4] BOTH matrices all ON together  (3 seconds)");
  delay(3000);
  setAll(0, 0x00); setAll(1, 0x00);
  Serial.println("--- end of cycle ---");
  delay(500);
}
