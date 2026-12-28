// AWARE — OLED + MPU6050 + toggle + keypad + GPS test (rebuild step 5)
// OLED, MPU, toggle and keypad proven in steps 1-4. Now add ONLY the GPS.
//   OLED (unchanged): VCC 3V3, GND GND, SDA 21, SCL 47
//   MPU6050 (unchanged): VCC 3V3, GND GND, SDA 21, SCL 47, AD0 unconnected
//   Toggle (unchanged): middle pin GPIO 1, side pin GND, other side empty
//                        (GPIO 4 hole is faulty — never use it)
//   Keypad (unchanged): R1-R4 -> GPIO 13/12/14/15, C1-C4 -> GPIO 9/10/11/8
//   GPS NEO-6M, wire by the labels printed on the module:
//     VCC -> 3V3 (share), GND -> GND (share)
//     GPS TX -> GPIO 16 (left header, 8th hole from top)
//     GPS RX -> GPIO 17 (left header, 9th hole from top)
//     (TX and RX cross over: module TX feeds board RX and vice versa.)
// GPIO 19/20 are USB D-/D+ — never use them for sensors.
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX, Keypad (Mark Stanley),
//            TinyGPSPlus
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition.
// Upload via the USB-UART port (beside the GND corner).
// Serial Monitor: 115200.
//
// GPS proof indoors is DATA FLOW, not a fix: the report's gpsChars
// must keep rising. Rising chars = wiring and power proven, even with
// sats=0 and no fix indoors. gpsChars stuck at 0 = no data: check
// VCC, GND, TX->16, RX->17 seating. A fix (lat/lng) needs sky view —
// window or outdoors, can take minutes on first power-up.
// Success: gpsChars rising, everything else still OK, count past 100.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>
#include <TinyGPSPlus.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const int TOGGLE_PIN = 1;            // moved from GPIO 4 — that hole makes no contact
const int GPS_RX_PIN = 16;           // GPS TX -> GPIO 16
const int GPS_TX_PIN = 17;           // GPS RX -> GPIO 17
const uint8_t OLED_ADDR = 0x3C;
const uint8_t MPU_ADDR = 0x68;

const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {13, 12, 14, 15};
byte colPins[COLS] = {9, 10, 11, 8};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

TinyGPSPlus gps;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledPresent = false;
bool oledInitialised = false;
bool mpuPresent = false;
unsigned long lastScan = 0;
unsigned long lastDraw = 0;
unsigned long counter = 0;
int16_t ax = 0, ay = 0, az = 0;
bool moving = false;

bool toggleOn = false;
bool lastRawToggle = false;
unsigned long lastToggleChange = 0;

char pinEntry[5] = "";
int pinLen = 0;
char lastKey = '-';
char pinResult[12] = "";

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
  Serial.println("AWARE OLED + MPU + toggle + keypad + GPS test - rebuild step 5");
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  lastRawToggle = toggleOn;
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("[I2C] SDA 21 / SCL 47, rescanning every 2 s");
  Serial.println("[GPS] Serial2 9600, RX GPIO 16, TX GPIO 17");
  Serial.println("Watch gpsChars in the report: rising = GPS data flowing.");
}

void loop() {
  while (Serial2.available() > 0) {
    gps.encode(Serial2.read());
  }

  char key = keypad.getKey();
  if (key) {
    lastKey = key;
    Serial.print("[KEY] ");
    Serial.println(key);
    if (key == '#') {
      pinLen = 0;
      pinEntry[0] = '\0';
      strcpy(pinResult, "");
      Serial.println("[PIN] cleared");
    } else if (key >= '0' && key <= '9' && pinLen < 4) {
      pinEntry[pinLen++] = key;
      pinEntry[pinLen] = '\0';
      if (pinLen == 4) {
        if (strcmp(pinEntry, "1111") == 0) {
          strcpy(pinResult, "PIN OK");
          Serial.println("[PIN] 1111 accepted - PIN OK");
        } else {
          strcpy(pinResult, "PIN WRONG");
          Serial.print("[PIN] ");
          Serial.print(pinEntry);
          Serial.println(" rejected - PIN WRONG");
        }
        pinLen = 0;
        pinEntry[0] = '\0';
      }
    }
  }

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
    Serial.print(" toggle "); Serial.print(toggleOn ? "ON" : "OFF");
    Serial.print(" key "); Serial.print(lastKey);
    Serial.print(" gpsChars "); Serial.print(gps.charsProcessed());
    Serial.print(" sats ");
    if (gps.satellites.isValid()) Serial.print(gps.satellites.value());
    else Serial.print("-");
    Serial.print(" fix ");
    if (gps.location.isValid()) {
      Serial.print(gps.location.lat(), 5);
      Serial.print(",");
      Serial.print(gps.location.lng(), 5);
    } else {
      Serial.print("none");
    }
    Serial.println();
    if (counter == 10 && gps.charsProcessed() == 0) {
      Serial.println("[GPS] NO DATA after 10 s - check VCC 3V3, GND, GPS TX->GPIO 16, GPS RX->GPIO 17, firm seating");
    }

    if (oledPresent && oledInitialised) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("AWARE GPS TEST");
      oled.print("MPU ");
      oled.print(mpuPresent ? (moving ? "MOVING" : "still") : "MISSING");
      oled.print(" Tog ");
      oled.println(toggleOn ? "ON" : "OFF");
      oled.print("GPS chars ");
      oled.println(gps.charsProcessed());
      oled.print("Sats ");
      if (gps.satellites.isValid()) oled.print(gps.satellites.value());
      else oled.print("-");
      oled.print(" ");
      if (gps.location.isValid()) {
        oled.println("FIX");
        oled.print(gps.location.lat(), 5);
        oled.print(",");
        oled.println(gps.location.lng(), 5);
      } else {
        oled.println("no fix");
      }
      oled.print("Count ");
      oled.println(counter);
      oled.display();
    }
  }
}
