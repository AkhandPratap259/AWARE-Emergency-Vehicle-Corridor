// AWARE — LED matrices DIRECT SPI test (no library at all)
// Purpose: drive the two chained MAX7219 matrices with raw SPI writes
// only. No MD_MAX72xx, no MD_Parola, no WiFi, no ESP-NOW, no traffic.
// If THIS test works cleanly, the hardware and wiring are proven and
// the MD_MAX72xx library (or its version) was the problem. If THIS
// test fails the same way, the fault is in the hardware (wiring/power).
//
// WIRING — chained, matrices only (traffic modules disconnected):
//   Matrix 1 (first, DIN from the ESP32):
//     VCC -> 5V (VIN pin), GND -> GND,
//     DIN -> GPIO 23, CLK -> GPIO 18, CS -> GPIO 5
//   Matrix 2 (second, DIN from Matrix 1):
//     VCC -> 5V (VIN pin), GND -> GND,
//     DIN -> Matrix 1 DOUT, CLK -> GPIO 18, CS -> GPIO 5
//   Power: laptop USB is enough for this test (intensity 3, small load).
//   Keep the Serial Monitor open at 115200.
//
// BOARD: ESP32 Dev Module. Uses the hardware VSPI bus
// (SCK 18, MISO 19, MOSI 23, CS 5) at 1 MHz, SPI mode 0, MSB first.

#include <SPI.h>

const int CS_PIN = 5;

// MAX7219 registers
const uint8_t REG_NOOP      = 0x00;
const uint8_t REG_DECODE    = 0x09;
const uint8_t REG_INTENSITY = 0x0A;
const uint8_t REG_SCANLIMIT = 0x0B;
const uint8_t REG_SHUTDOWN  = 0x0C;
const uint8_t REG_TEST      = 0x0F;

// Write one register on one device.
// dev 0 = near chip (DIN from ESP32), dev 1 = far chip (DIN from dev 0 DOUT).
// One CS transaction sends 32 bits: the first 16 bits clocked in end up
// in dev 1, the last 16 bits end up in dev 0.
void maxWrite(uint8_t dev, uint8_t reg, uint8_t data) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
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
  SPI.begin(18, 19, 23, CS_PIN);  // SCK, MISO, MOSI, SS (VSPI)
  maxInit(0);
  maxInit(1);
  Serial.println("DIRECT SPI MATRIX TEST — no library, 2 chained matrices");
  Serial.println("LEFT = device 0 (DIN from GPIO 23). RIGHT = device 1 (chained).");
}

void loop() {
  // A — LEFT only
  setAll(1, 0x00); setAll(0, 0xFF);
  Serial.println("[A] LEFT all ON, RIGHT off  (3 seconds)");
  delay(3000);

  // B — RIGHT only
  setAll(0, 0x00); setAll(1, 0xFF);
  Serial.println("[B] LEFT off, RIGHT all ON  (3 seconds)");
  delay(3000);

  // C — one vertical line sweeping left to right across BOTH matrices.
  // For each global column c (0..15): device c/8, local column c%8,
  // bitmask 0x80>>col, written to all 8 digit registers of that device.
  // If the line moves right-to-left instead, that is only the module
  // orientation — what matters is that it crosses from one matrix to
  // the other without jumping or vanishing.
  Serial.println("[C] one vertical line sweeping left to right across BOTH matrices");
  setAll(0, 0x00); setAll(1, 0x00);
  for (uint8_t c = 0; c < 16; c++) {
    uint8_t dev = c / 8;
    uint8_t col = c % 8;
    uint8_t mask = (0x80 >> col);
    setAll(0, 0x00); setAll(1, 0x00);
    for (uint8_t d = 1; d <= 8; d++) maxWrite(dev, d, mask);
    delay(150);
  }
  setAll(0, 0x00); setAll(1, 0x00);
  delay(500);

  // D — BOTH on
  setAll(0, 0xFF); setAll(1, 0xFF);
  Serial.println("[D] BOTH matrices all ON together  (3 seconds)");
  delay(3000);
  setAll(0, 0x00); setAll(1, 0x00);
  Serial.println("--- repeat ---");
  delay(500);
}
