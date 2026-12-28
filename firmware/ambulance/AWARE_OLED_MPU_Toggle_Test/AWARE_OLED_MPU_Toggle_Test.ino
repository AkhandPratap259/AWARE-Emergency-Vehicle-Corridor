// AWARE — OLED + MPU6050 + toggle test (rebuild step 3)
// OLED and MPU proven in steps 1-2. Now add ONLY the toggle.
//   OLED (unchanged): VCC 3V3, GND GND, SDA 21, SCL 47
//   MPU6050 (unchanged): VCC 3V3, GND GND, SDA 21, SCL 47, AD0 unconnected
//   Toggle (3-pin SPDT): middle pin -> GPIO 1
//                        (right header, 3rd hole from the top:
//                         TX, RX, then 1)
//                        GPIO 4 hole is faulty (no contact) — do not use it.
//                        one side pin -> GND, other side pin -> empty
//   INPUT_PULLUP: toggle ON = GPIO 4 LOW, OFF = HIGH.
// GPIO 19/20 are USB D-/D+ — never use them for sensors.
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition.
// Upload via the USB-UART port (beside the GND corner).
// Serial Monitor: 115200.
//
// Rescans I2C every 2 seconds, reports FOUND/LOST live. Toggle changes
// print immediately (debounced). Success: every flip registers once,
// count past 100, OLED and MPU still OK, no LOST line.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const int TOGGLE_PIN = 1;            // moved from GPIO 4 — that header hole makes no contact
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

// Toggle debounce state
bool toggleOn = false;               // accepted (debounced) state
bool lastRawToggle = false;
unsigned long lastToggleChange = 0;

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
  Serial.println("AWARE OLED + MPU6050 + toggle test - rebuild step 3");
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  lastRawToggle = toggleOn;
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("[I2C] SDA 21 / SCL 47, rescanning every 2 s");
  Serial.print("[TOGGLE] starting state: ");
  Serial.println(toggleOn ? "ON" : "OFF");
  Serial.println("Flip the toggle ON and OFF a few times.");
}

void loop() {
  // Toggle read with 50 ms debounce
  bool rawToggle = (digitalRead(TOGGLE_PIN) == LOW);
  if (rawToggle != lastRawToggle) {
    lastRawToggle = rawToggle;
    lastToggleChange = millis();
  }
  if (millis() - lastToggleChange >= 50 && rawToggle != toggleOn) {
    toggleOn = rawToggle;
    Serial.print("[TOGGLE] ");
    Serial.println(toggleOn ? "ON" : "OFF");
  }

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
    Serial.print(" toggle "); Serial.println(toggleOn ? "ON" : "OFF");

    if (oledPresent && oledInitialised) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("AWARE OLED+MPU+TOG");
      oled.print("MPU: ");
      oled.println(mpuPresent ? (moving ? "MOVING" : "still") : "MISSING");
      oled.setTextSize(2);
      oled.print("Tog ");
      oled.println(toggleOn ? "ON" : "OFF");
      oled.setTextSize(1);
      oled.print("Count ");
      oled.println(counter);
      oled.display();
    }
  }
}
