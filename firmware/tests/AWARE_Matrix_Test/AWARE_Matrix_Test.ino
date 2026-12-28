// AWARE — single LED matrix working-condition test (spare ESP32)
// One new matrix at a time, before it touches the junction unit.
// Same pin convention as the Signal Controller:
//   Matrix VCC -> 3V3   (NOT 5V)
//   Matrix GND -> GND
//   Matrix DIN -> GPIO 23
//   Matrix CLK -> GPIO 18
//   Matrix CS  -> GPIO 5
//   Matrix DOUT -> unconnected
// Direct SPI, no library — same method as the proven junction sketch.
// Intensity 3, same as junction.
// Test cycle repeats: all LEDs ON -> checkerboard -> row by row ->
// column by column -> border -> blank. Every LED must light in the
// all-ON phase; no dead row, no dead column, no flicker.
// Board: ESP32 Dev Module. Serial Monitor 115200.

#include <SPI.h>

const int CS_PIN = 5;

void maxWrite(uint8_t reg, uint8_t data) {
  SPI.beginTransaction(SPISettings(100000, MSBFIRST, SPI_MODE0));
  digitalWrite(CS_PIN, LOW);
  SPI.transfer(reg);
  SPI.transfer(data);
  digitalWrite(CS_PIN, HIGH);
  SPI.endTransaction();
}

void maxInit() {
  maxWrite(0x0C, 0x00);  // shutdown
  maxWrite(0x0F, 0x00);  // display test off
  maxWrite(0x09, 0x00);  // no decode
  maxWrite(0x0B, 0x07);  // scan limit: all 8 rows
  maxWrite(0x0A, 0x03);  // intensity 3 (same as junction)
  for (int r = 1; r <= 8; r++) maxWrite(r, 0x00);
  maxWrite(0x0C, 0x01);  // normal operation
}

void showRows(const uint8_t rows[8]) {
  for (int r = 0; r < 8; r++) maxWrite(r + 1, rows[r]);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(CS_PIN, OUTPUT);
  digitalWrite(CS_PIN, HIGH);
  SPI.begin(18, -1, 23, -1);  // CLK 18, no MISO, DIN/MOSI 23
  maxInit();
  Serial.println("AWARE matrix test ready - watch the matrix, cycle repeats");
}

void loop() {
  // 1. All LEDs ON - dead LED check
  Serial.println("[TEST] all LEDs ON - every LED must light");
  uint8_t allOn[8] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
  showRows(allOn);
  delay(2000);

  // 2. Checkerboard
  Serial.println("[TEST] checkerboard");
  uint8_t check[8] = {0xAA,0x55,0xAA,0x55,0xAA,0x55,0xAA,0x55};
  showRows(check);
  delay(1500);

  // 3. Row by row - dead row check
  Serial.println("[TEST] row by row");
  for (int r = 0; r < 8; r++) {
    uint8_t rows[8] = {0,0,0,0,0,0,0,0};
    rows[r] = 0xFF;
    showRows(rows);
    delay(250);
  }

  // 4. Column by column - dead column check
  Serial.println("[TEST] column by column");
  for (int c = 0; c < 8; c++) {
    uint8_t v = 0x80 >> c;
    uint8_t rows[8] = {v,v,v,v,v,v,v,v};
    showRows(rows);
    delay(250);
  }

  // 5. Border
  Serial.println("[TEST] border");
  uint8_t border[8] = {0xFF,0x81,0x81,0x81,0x81,0x81,0x81,0xFF};
  showRows(border);
  delay(1500);

  // 6. Blank
  uint8_t blank[8] = {0,0,0,0,0,0,0,0};
  showRows(blank);
  delay(500);
  Serial.println("[TEST] cycle complete - repeating");
}
