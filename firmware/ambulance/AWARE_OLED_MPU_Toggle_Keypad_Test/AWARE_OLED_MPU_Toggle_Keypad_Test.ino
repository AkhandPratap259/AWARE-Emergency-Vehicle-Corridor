// AWARE — OLED + MPU6050 + toggle + keypad test (rebuild step 4)
// OLED, MPU and toggle proven in steps 1-3. Now add ONLY the keypad.
//   OLED (unchanged): VCC 3V3, GND GND, SDA 21, SCL 47
//   MPU6050 (unchanged): VCC 3V3, GND GND, SDA 21, SCL 47, AD0 unconnected
//   Toggle (unchanged): middle pin GPIO 1, side pin GND, other side empty
//                        (GPIO 4 hole is faulty — never use it)
//   Keypad ribbon pins 1-8 (keypad facing you, ribbon at the bottom,
//   left to right = R1 R2 R3 R4 C1 C2 C3 C4):
//     R1 -> GPIO 13    R2 -> GPIO 12    R3 -> GPIO 14    R4 -> GPIO 15
//     C1 -> GPIO 9     C2 -> GPIO 10    C3 -> GPIO 11    C4 -> GPIO 8
//   All keypad GPIOs are on the LEFT header. Read the printed label
//   beside each hole. Hole counts from the top of the left header:
//     GPIO 15 = 7th, GPIO 8 = 11th, GPIO 9 = 14th, GPIO 10 = 15th,
//     GPIO 11 = 16th, GPIO 12 = 17th, GPIO 13 = 18th, GPIO 14 = 19th
//     (20th/bottom hole is 5V). Do NOT use the GPIO 3 (12th) or
//     GPIO 46 (13th) holes — strapping pins.
//   If pressed keys print transposed (e.g. pressing 2 prints 4), the
//   ribbon order is columns-first: tell me and I swap the arrays in
//   code — no rewiring needed.
// GPIO 19/20 are USB D-/D+ — never use them for sensors.
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX, Keypad (Mark Stanley)
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition.
// Upload via the USB-UART port (beside the GND corner).
// Serial Monitor: 115200.
//
// Every key press prints immediately and shows on the OLED. Digits
// accumulate as a PIN entry: 4 digits are checked against 1111,
// '#' clears. Success: all 16 keys print their correct label,
// PIN 1111 shows PIN OK, count past 100, no LOST line.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const int TOGGLE_PIN = 1;            // moved from GPIO 4 — that hole makes no contact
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
  Serial.println("AWARE OLED + MPU + toggle + keypad test - rebuild step 4");
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  lastRawToggle = toggleOn;
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("[I2C] SDA 21 / SCL 47, rescanning every 2 s");
  Serial.println("Press every keypad key once: 1 2 3 A / 4 5 6 B / 7 8 9 C / * 0 # D");
  Serial.println("Then enter PIN 1111. '#' clears the entry.");
}

void loop() {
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
    Serial.print(" lastKey "); Serial.println(lastKey);

    if (oledPresent && oledInitialised) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("AWARE KEYPAD TEST");
      oled.print("MPU ");
      oled.print(mpuPresent ? (moving ? "MOVING" : "still") : "MISSING");
      oled.print(" Tog ");
      oled.println(toggleOn ? "ON" : "OFF");
      oled.setTextSize(2);
      oled.print("Key ");
      oled.println(lastKey);
      oled.setTextSize(1);
      oled.print("PIN: ");
      for (int i = 0; i < pinLen; i++) oled.print('*');
      oled.print(" ");
      oled.println(pinResult);
      oled.print("Count ");
      oled.println(counter);
      oled.display();
    }
  }
}
