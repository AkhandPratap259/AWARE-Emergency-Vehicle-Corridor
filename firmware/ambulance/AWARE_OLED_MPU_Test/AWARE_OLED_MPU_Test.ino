// AWARE — OLED + MPU6050 test (rebuild step 2)
// OLED proven in step 1. Now add ONLY the MPU6050 onto the same I2C bus.
//   OLED (unchanged, do not disturb): VCC 3V3, GND GND, SDA 21, SCL 47
//   MPU6050: VCC -> 3V3, GND -> GND, SDA -> GPIO 21, SCL -> GPIO 47
//   MPU AD0 pin: leave unconnected (keeps address 0x68)
// Wire by the labels printed on each module, not by position.
// GPIO 19/20 are USB D-/D+ — never use them for sensors.
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition.
// Upload via the USB-UART port (beside the GND corner).
// Serial Monitor: 115200.
//
// Rescans the bus every 2 seconds and reports FOUND/LOST live for both
// devices. The counter rises every second; success is count past 100
// with both devices OK and no LOST line. Lying flat, az reads near
// 16384 (or -16384); tilting or moving the MPU flips it to MOVING.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const uint8_t OLED_ADDR = 0x3C;
const uint8_t MPU_ADDR = 0x68;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledPresent = false;
bool oledInitialised = false;
bool mpuPresent = false;
unsigned long lastScan = 0;
unsigned long lastDraw = 0;
unsigned long counter = 0;
int16_t ax = 0, ay = 0, az = 0;
bool moving = false;

bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}
void mpuInit() {
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x6B); Wire.write(0x00);
  Wire.endTransmission();
}
void mpuRead() {
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);
  if (Wire.available() < 6) return;
  ax = (Wire.read() << 8) | Wire.read();
  ay = (Wire.read() << 8) | Wire.read();
  az = (Wire.read() << 8) | Wire.read();
  long mag = labs(ax) + labs(ay) + labs(az);
  moving = labs(mag - 16384) > 2500;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("AWARE OLED + MPU6050 test - rebuild step 2");
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("[I2C] SDA 21 / SCL 47, rescanning every 2 s");
  Serial.println("[OLED] looking for 0x3C, [MPU] looking for 0x68 ...");
}

void loop() {
  if (millis() - lastScan >= 2000) {
    lastScan = millis();

    bool oFound = i2cPresent(OLED_ADDR);
    if (oFound && !oledPresent) {
      Serial.println("[OLED] FOUND at 0x3C");
      oledInitialised = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
    } else if (!oFound && oledPresent) {
      Serial.println("[OLED] LOST - contact broken");
      oledInitialised = false;
    }
    oledPresent = oFound;

    bool mFound = i2cPresent(MPU_ADDR);
    if (mFound && !mpuPresent) {
      Serial.println("[MPU] FOUND at 0x68");
      mpuInit();
    } else if (!mFound && mpuPresent) {
      Serial.println("[MPU] LOST - contact broken");
    } else if (!mFound) {
      Serial.println("[MPU] not found - check VCC 3V3, GND, SDA 21, SCL 47, AD0 unconnected");
    }
    mpuPresent = mFound;
  }

  if (millis() - lastDraw >= 1000) {
    lastDraw = millis();
    counter++;
    if (mpuPresent) mpuRead();

    Serial.print("[REPORT] count "); Serial.print(counter);
    Serial.print(" OLED "); Serial.print(oledPresent ? "OK" : "missing");
    Serial.print(" MPU "); Serial.print(mpuPresent ? (moving ? "MOVING" : "still") : "missing");
    if (mpuPresent) {
      Serial.print(" ax="); Serial.print(ax);
      Serial.print(" ay="); Serial.print(ay);
      Serial.print(" az="); Serial.print(az);
    }
    Serial.println();

    if (oledPresent && oledInitialised) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("AWARE OLED+MPU");
      oled.print("MPU: ");
      oled.println(mpuPresent ? (moving ? "MOVING" : "still") : "MISSING");
      if (mpuPresent) {
        oled.print("ax "); oled.println(ax);
        oled.print("ay "); oled.println(ay);
        oled.print("az "); oled.println(az);
      }
      oled.print("Count ");
      oled.println(counter);
      oled.display();
    }
  }
}
