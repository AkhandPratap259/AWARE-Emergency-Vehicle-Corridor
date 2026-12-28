// AWARE — ESP32-S3 peripheral test (Step 2)
// Tests each wired part on its own: OLED, MPU6050, GPS, keypad, toggle,
// IO2 LED. No auth, no ESP-NOW, no Decision Engine yet — peripherals only.
// If something does not show up here, it is a wiring/power problem on
// that one part, and we fix that part before adding any logic.
//
// Revised pins for the ESP32-S3 CAM board (camera removed, SD slot empty):
//   OLED SSD1306: SDA -> GPIO 21, SCL -> GPIO 47, address 0x3C, VCC 3V3
//   MPU6050:      SDA -> GPIO 21, SCL -> GPIO 47, address 0x68, VCC 3V3
//   GPS NEO-6M:   TX -> GPIO 16 (S3 RX), RX -> GPIO 17 (S3 TX), 9600 baud
//   Keypad 4x4:   rows -> GPIO 13, 12, 14, 15
//                 cols -> GPIO 9, 10, 11, 8
//   Toggle:       middle pin -> GPIO 4, one side -> GND, other side empty
//                 INPUT_PULLUP, ON = GPIO 4 LOW
//   IO2 LED:      GPIO 2 (flashes on each key press)
//
// LIBRARIES (Arduino IDE > Tools > Manage Libraries):
//   Adafruit SSD1306, Adafruit GFX, TinyGPSPlus, Keypad by Mark Stanley
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED,
//        Flash 16MB, PSRAM OPI PSRAM, 16M partition.
// Upload via the LEFT USB port (USB-UART), Serial Monitor at 115200.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <TinyGPSPlus.h>
#include <Keypad.h>

// ---------- PINS (revised for this board) ----------
const int I2C_SDA = 21;
const int I2C_SCL = 47;            // NOT 20 - GPIO 20 is USB D+, I2C fails on it
const int GPS_RX_PIN = 16;         // GPS TX -> S3 GPIO 16
const int GPS_TX_PIN = 17;         // GPS RX -> S3 GPIO 17
const int TOGGLE_PIN = 4;
const int TX_LED_PIN = 2;          // IO2 LED

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
TinyGPSPlus gps;
bool oledOk = false;
bool mpuOk = false;

// Keypad
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {{'1','2','3','A'},{'4','5','6','B'},
                         {'7','8','9','C'},{'*','0','#','D'}};
byte rowPins[ROWS] = {13, 12, 14, 15};
byte colPins[COLS] = {9, 10, 11, 8};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

char lastKey = '-';
bool lastToggle = false;
unsigned long lastReport = 0;

bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}
void mpuInit() {
  Wire.beginTransmission(0x68); Wire.write(0x6B); Wire.write(0x00);
  Wire.endTransmission();
}
void mpuRead(int16_t &ax, int16_t &ay, int16_t &az) {
  Wire.beginTransmission(0x68); Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(0x68, 6, true);
  ax = ay = az = 0;
  if (Wire.available() < 6) return;
  ax = (Wire.read() << 8) | Wire.read();
  ay = (Wire.read() << 8) | Wire.read();
  az = (Wire.read() << 8) | Wire.read();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("AWARE S3 peripheral test - Step 2");
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  pinMode(TX_LED_PIN, OUTPUT); digitalWrite(TX_LED_PIN, LOW);
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("[I2C] scanning SDA 21 / SCL 47 ...");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    if (i2cPresent(addr)) {
      Serial.print("[I2C] device found at 0x");
      if (addr < 16) Serial.print("0");
      Serial.print(addr, HEX);
      if (addr == 0x3C) Serial.print("  (OLED)");
      if (addr == 0x68) Serial.print("  (MPU6050)");
      Serial.println();
      found++;
    }
  }
  if (found == 0)
    Serial.println("[I2C] NO devices found - check SDA 21, SCL 47, 3V3 rail, GND rail");

  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  Serial.println(oledOk ? "[OLED] OK (0x3C)"
                        : "[OLED] NOT FOUND - check SDA 21, SCL 47, VCC 3V3, GND");
  mpuOk = i2cPresent(0x68);
  if (mpuOk) mpuInit();
  Serial.println(mpuOk ? "[MPU6050] OK (0x68)"
                       : "[MPU6050] NOT FOUND - check SDA 21, SCL 47, VCC 3V3, GND");
  Serial.println("[GPS] listening on RX 16 / TX 17 at 9600 (needs sky view for a fix)");
  Serial.println("[KEYPAD] press any key");
  Serial.println("[TOGGLE] flip the toggle ON/OFF");
  lastToggle = (digitalRead(TOGGLE_PIN) == LOW);
}

void loop() {
  while (Serial2.available()) gps.encode(Serial2.read());

  char key = keypad.getKey();
  if (key) {
    lastKey = key;
    Serial.print("[KEYPAD] key pressed: "); Serial.println(key);
    digitalWrite(TX_LED_PIN, HIGH); delay(40); digitalWrite(TX_LED_PIN, LOW);
  }

  bool toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  if (toggleOn != lastToggle) {
    lastToggle = toggleOn;
    Serial.print("[TOGGLE] "); Serial.println(toggleOn ? "ON" : "OFF");
  }

  if (millis() - lastReport >= 1000) {
    lastReport = millis();
    int16_t ax, ay, az; mpuRead(ax, ay, az);
    long mag = labs(ax) + labs(ay) + labs(az);
    bool moving = mpuOk && (labs(mag - 16384) > 2500);

    Serial.print("[REPORT] toggle="); Serial.print(toggleOn ? "ON" : "OFF");
    Serial.print(" key="); Serial.print(lastKey);
    Serial.print(" MPU="); Serial.print(mpuOk ? (moving ? "MOVING" : "still") : "missing");
    Serial.print(" ax="); Serial.print(ax);
    Serial.print(" ay="); Serial.print(ay);
    Serial.print(" az="); Serial.print(az);
    Serial.print(" GPS sats="); Serial.print(gps.satellites.isValid() ? (int)gps.satellites.value() : 0);
    if (gps.location.isValid()) {
      Serial.print(" lat="); Serial.print(gps.location.lat(), 5);
      Serial.print(" lon="); Serial.print(gps.location.lng(), 5);
      Serial.print(" speed="); Serial.print(gps.speed.mps(), 1); Serial.print(" m/s");
    } else {
      Serial.print(" (no GPS fix yet)");
    }
    Serial.println();

    if (oledOk) {
      oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1); oled.setCursor(0, 0);
      oled.println("AWARE S3 TEST");
      oled.print("Toggle: "); oled.println(toggleOn ? "ON" : "OFF");
      oled.print("Key: "); oled.println(lastKey);
      oled.print("MPU: "); oled.println(mpuOk ? (moving ? "MOVING" : "still") : "MISSING");
      oled.print("GPS sats: "); oled.println(gps.satellites.isValid() ? (int)gps.satellites.value() : 0);
      if (gps.location.isValid()) {
        oled.print("Spd "); oled.print(gps.speed.mps(), 1); oled.println(" m/s");
      } else {
        oled.println("GPS: no fix");
      }
      oled.display();
    }
  }
}
