// AWARE — OLED-only test (rebuild step 1)
// One unit at a time. This sketch tests ONLY the SSD1306 OLED on the
// ESP32-S3, direct-wired, no breadboard rows in between.
//   OLED VCC -> 3V3 (left header, top hole)
//   OLED GND -> GND (right header, bottom hole)
//   OLED SDA -> GPIO 21 (right header, 4th hole up from the bottom)
//   OLED SCL -> GPIO 47 (right header, 5th hole up from the bottom)
// Wire by the labels printed on the OLED module, not by position.
// GPIO 19/20 are USB D-/D+ — never use them for sensors.
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition. Upload via the LEFT USB port.
// Serial Monitor: 115200.
//
// The sketch rescans the I2C bus every 2 seconds, so a contact that
// breaks and remakes is seen and reported live — it never reports a
// stale "missing" from a single boot-time scan. The on-screen counter
// rises every second while the OLED is connected, proving the display
// is updating and not showing a frozen frame.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const uint8_t OLED_ADDR = 0x3C;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledPresent = false;
bool oledInitialised = false;
unsigned long lastScan = 0;
unsigned long lastDraw = 0;
unsigned long counter = 0;

bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("AWARE OLED-only test - rebuild step 1");
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("[I2C] SDA 21 / SCL 47, rescanning every 2 s");
  Serial.println("[OLED] looking for 0x3C ...");
}

void loop() {
  if (millis() - lastScan >= 2000) {
    lastScan = millis();
    bool found = i2cPresent(OLED_ADDR);
    if (found && !oledPresent) {
      Serial.println("[OLED] FOUND at 0x3C");
      oledInitialised = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
      Serial.println(oledInitialised ? "[OLED] initialised"
                                     : "[OLED] init failed");
    } else if (!found && oledPresent) {
      Serial.println("[OLED] LOST - contact broken, check SDA 21, SCL 47, VCC 3V3, GND");
      oledInitialised = false;
    } else if (!found) {
      Serial.println("[OLED] not found - check VCC 3V3, GND, SDA 21, SCL 47, firm seating");
    }
    oledPresent = found;
  }

  if (oledPresent && oledInitialised && millis() - lastDraw >= 1000) {
    lastDraw = millis();
    counter++;
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println("AWARE OLED TEST");
    oled.println("SDA 21  SCL 47");
    oled.println("Addr 0x3C  OK");
    oled.setTextSize(2);
    oled.print("Count ");
    oled.println(counter);
    oled.display();
    Serial.print("[OLED] alive, count ");
    Serial.println(counter);
  }
}
