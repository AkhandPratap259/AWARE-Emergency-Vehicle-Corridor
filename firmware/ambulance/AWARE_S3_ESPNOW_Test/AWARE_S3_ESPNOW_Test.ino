// AWARE — ESP32-S3 ESP-NOW link test (rebuild step 6)
// All five units proven in steps 1-5 (GPS data flow still to fix).
// Now add ONLY ESP-NOW: prove the S3 can talk to the Signal Controller
// using the exact packet formats of the working ambulance sketch.
//   Wiring: NO CHANGE. Everything stays as proven.
//   Toggle GPIO 1, keypad rows 13/12/14/15 cols 9/10/11/8,
//   OLED+MPU I2C 21/47, GPS TX->18 RX->7 (final 13 Dec 2026),
//   TX LED = onboard IO2 (GPIO 2).
//   (GPIO 4 marked working 13 Dec 2026; toggle stays on GPIO 1.)
//
// Behaviour:
//   - BeaconPacket (type 1) broadcast every 500 ms, seq counting up.
//   - DecisionPacket (type 10) sent with every beacon:
//       toggle OFF -> I1/I2/I3 all NORMAL
//       toggle ON  -> I1 cycles MONITOR 5 s -> PREPARE 5 s ->
//                     ACTIVE 5 s -> RELEASE 5 s -> NORMAL 5 s, repeat.
//                     I2/I3 stay NORMAL. alertV1 = 1 in PREPARE/ACTIVE.
//   - IO2 LED blinks on each send. Serial prints delivery status.
//
// To verify: power the Signal Controller (junction unit, working
// I3-fixed sketch) nearby. Toggle ON: I1 lights go green (MONITOR) ->
// yellow (PREPARE) -> red (ACTIVE) -> yellow (RELEASE) -> green
// (NORMAL), matrices follow. Toggle OFF: back to NORMAL timing.
// NOTE: ESP-NOW broadcast delivery status can show FAILED even when
// the junction receives fine (no ACK for broadcast) — the junction
// lights are the real proof.
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX, Keypad (Mark Stanley),
//            TinyGPSPlus
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition.
// Upload via the USB-UART port (beside the GND corner).
// Serial Monitor: 115200.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>
#include <TinyGPSPlus.h>
#include <WiFi.h>
#include <esp_now.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const int TOGGLE_PIN = 1;
const int GPS_RX_PIN = 18;           // GPS TX -> GPIO 18 (final, 13 Dec 2026)
const int GPS_TX_PIN = 7;            // GPS RX -> GPIO 7 (final, 13 Dec 2026)
const int TX_LED_PIN = 2;            // onboard IO2 LED
const uint8_t OLED_ADDR = 0x3C;
const uint8_t MPU_ADDR = 0x68;

// ESP-NOW packets — byte-for-byte the working ambulance/Signal
// Controller formats. Do not change fields or order.
struct __attribute__((packed)) BeaconPacket {
  uint8_t type; uint16_t seq; float lat; float lon;
  uint8_t speedMs; uint8_t sats; uint16_t check;
};
struct __attribute__((packed)) DecisionPacket {
  uint8_t type;           // 10
  uint8_t i1, i2, i3;     // 0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE, 4 RELEASE
  uint8_t alertV1, alertV2; // 1 = ALERT, 0 = no alert (V3 never alerted)
  uint16_t check;
};
const char DEMO_SECRET[] = "AWARE-DEMO-KEY";
uint16_t integrityHash(const uint8_t *data, size_t len) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < sizeof(DEMO_SECRET) - 1; i++) {
    h ^= (uint8_t)DEMO_SECRET[i]; h *= 16777619u;
  }
  for (size_t i = 0; i < len; i++) { h ^= data[i]; h *= 16777619u; }
  return (uint16_t)(h ^ (h >> 16));
}
uint8_t broadcastAddr[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
uint16_t beaconSeq = 0;
unsigned long lastBeacon = 0;
uint8_t decI1 = 0;
const char* stateName(uint8_t s) {
  switch (s) { case 1: return "MONITOR"; case 2: return "PREPARE";
    case 3: return "ACTIVE"; case 4: return "RELEASE"; default: return "NORMAL"; }
}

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
unsigned long cycleStart = 0;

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

void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("[ESP-NOW] seq "); Serial.print(beaconSeq);
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? " delivered" : " FAILED (broadcast may still arrive)");
}

void sendPackets() {
  BeaconPacket p; p.type = 1; p.seq = ++beaconSeq;
  p.lat = gps.location.isValid() ? (float)gps.location.lat() : 0.0f;
  p.lon = gps.location.isValid() ? (float)gps.location.lng() : 0.0f;
  p.speedMs = gps.speed.isValid() ? (uint8_t)gps.speed.mps() : 0;
  p.sats = gps.satellites.isValid() ? (uint8_t)gps.satellites.value() : 0;
  p.check = integrityHash((uint8_t*)&p, sizeof(p) - sizeof(p.check));
  esp_now_send(broadcastAddr, (uint8_t*)&p, sizeof(p));

  DecisionPacket d; d.type = 10; d.i1 = decI1; d.i2 = 0; d.i3 = 0;
  d.alertV1 = (decI1 == 2 || decI1 == 3) ? 1 : 0;
  d.alertV2 = 0;
  d.check = integrityHash((uint8_t*)&d, sizeof(d) - sizeof(d.check));
  esp_now_send(broadcastAddr, (uint8_t*)&d, sizeof(d));

  digitalWrite(TX_LED_PIN, HIGH); delay(40); digitalWrite(TX_LED_PIN, LOW);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("AWARE ESP32-S3 ESP-NOW link test - rebuild step 6");
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  pinMode(TX_LED_PIN, OUTPUT);
  toggleOn = (digitalRead(TOGGLE_PIN) == LOW);
  lastRawToggle = toggleOn;
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("[ESP-NOW] init FAILED");
  } else {
    esp_now_register_send_cb(onSent);
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, broadcastAddr, 6);
    peer.channel = 0;
    peer.encrypt = false;
    esp_now_add_peer(&peer);
    Serial.println("[ESP-NOW] ready, broadcast peer added");
  }
  Serial.println("Power the Signal Controller nearby. Toggle ON starts the I1 cycle.");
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
    cycleStart = millis();
    Serial.print("[TOGGLE] ");
    Serial.println(toggleOn ? "ON - I1 cycle started" : "OFF - all NORMAL");
  }

  // I1 test cycle while toggle is ON: 5 s per state
  if (toggleOn) {
    unsigned long phase = ((millis() - cycleStart) / 5000) % 5;
    uint8_t cycle[5] = {1, 2, 3, 4, 0};  // MONITOR PREPARE ACTIVE RELEASE NORMAL
    if (cycle[phase] != decI1) {
      decI1 = cycle[phase];
      Serial.print("[DECISION] I1 -> ");
      Serial.println(stateName(decI1));
    }
  } else if (decI1 != 0) {
    decI1 = 0;
    Serial.println("[DECISION] I1 -> NORMAL");
  }

  if (millis() - lastBeacon >= 500) {
    lastBeacon = millis();
    sendPackets();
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
    Serial.print(" I1 "); Serial.print(stateName(decI1));
    Serial.print(" seq "); Serial.print(beaconSeq);
    Serial.print(" gpsChars "); Serial.println(gps.charsProcessed());

    if (oledPresent && oledInitialised) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println("AWARE ESP-NOW TEST");
      oled.print("Toggle ");
      oled.println(toggleOn ? "ON" : "OFF");
      oled.setTextSize(2);
      oled.print("I1 ");
      oled.println(stateName(decI1));
      oled.setTextSize(1);
      oled.print("Seq ");
      oled.print(beaconSeq);
      oled.print(" GPSch ");
      oled.println(gps.charsProcessed());
      oled.print("Count ");
      oled.println(counter);
      oled.display();
    }
  }
}
