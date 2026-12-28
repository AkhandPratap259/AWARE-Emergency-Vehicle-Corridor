// AWARE — GPS outdoor readout (Phase 4, step before real-GPS engine input)
// Prepared 14 Dec 2026. NO WIRING CHANGE — proven assembly untouched:
//   GPS TX -> GPIO 18, GPS RX -> GPIO 7 (final, 13 Dec 2026)
//   OLED I2C SDA GPIO 21 / SCL GPIO 47 (never 19/20 — native USB)
//   GPS power wires stay twist-joined in the shared 3V3/GND holes.
//
// Why this sketch exists: the correct-pin sketches so far
// (ESP-NOW test, Decision Engine sim) print only gpsChars — no
// sats / lat / lng / speed. The older readout sketch uses the old
// GPS pins 16/17 — do NOT upload that one unchanged.
//
// What it prints every 1 s (Serial 115200 + OLED):
//   gpsChars, sats, lat/lng (6 dp), speed km/h and m/s, HDOP,
//   location age in ms, and STALE when age > 5000 ms
//   (the >5 s stale-data gate the engine step will use).
//
// Outdoor test captures, in order:
//   1. Time to first fix + sats count standing still.
//   2. Walking speed while walking a straight stretch.
//   3. Route coordinates: note lat/lng at start, mid, end.
//   4. Real junction coordinates: stand at each junction point,
//      note lat/lng once sats and HDOP settle.
//   5. Stale check: cover/shield the GPS antenna (or step indoors)
//      and watch age climb past 5000 ms -> STALE must appear.
//
// LIBRARIES: Adafruit SSD1306, Adafruit GFX, TinyGPSPlus
// BOARD: ESP32S3 Dev Module, USB CDC On Boot DISABLED, Flash 16MB,
//        PSRAM OPI PSRAM, 16M partition.
// Upload via the USB-UART port (beside the GND corner, BOOT above).
// Serial Monitor: 115200.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <TinyGPSPlus.h>

const int I2C_SDA = 21;
const int I2C_SCL = 47;              // NOT 20 — GPIO 20 is USB D+
const int GPS_RX_PIN = 18;           // GPS TX -> GPIO 18 (final, 13 Dec 2026)
const int GPS_TX_PIN = 7;            // GPS RX -> GPIO 7 (final, 13 Dec 2026)
const uint8_t OLED_ADDR = 0x3C;
const unsigned long STALE_MS = 5000; // stale-data gate

TinyGPSPlus gps;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledReady = false;
unsigned long lastPrint = 0;
unsigned long counter = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("AWARE GPS outdoor readout - GPS TX->18 RX->7, no wiring change");
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  oledReady = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oledReady) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println("GPS READOUT");
    oled.println("waiting for data...");
    oled.display();
  } else {
    Serial.println("[OLED] not found at 0x3C - Serial readout still works");
  }
}

void loop() {
  while (Serial2.available() > 0) {
    gps.encode(Serial2.read());
  }

  if (millis() - lastPrint < 1000) return;
  lastPrint = millis();
  counter++;

  bool locValid = gps.location.isValid();
  unsigned long age = locValid ? gps.location.age() : 0;
  bool stale = !locValid || age > STALE_MS;
  uint32_t sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
  double hdop = gps.hdop.isValid() ? gps.hdop.hdop() : 0.0;
  double kmh = gps.speed.isValid() ? gps.speed.kmph() : 0.0;

  Serial.print("[GPS] count "); Serial.print(counter);
  Serial.print(" gpsChars "); Serial.print(gps.charsProcessed());
  Serial.print(" sats "); Serial.print(sats);
  if (locValid) {
    Serial.print(" lat "); Serial.print(gps.location.lat(), 6);
    Serial.print(" lng "); Serial.print(gps.location.lng(), 6);
    Serial.print(" speed "); Serial.print(kmh, 1);
    Serial.print(" km/h ("); Serial.print(kmh / 3.6, 2); Serial.print(" m/s)");
    Serial.print(" hdop "); Serial.print(hdop, 1);
    Serial.print(" age "); Serial.print(age); Serial.print(" ms");
  } else {
    Serial.print(" NO FIX YET");
  }
  if (stale) Serial.print(" STALE");
  Serial.println();

  if (oledReady) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.print("sats "); oled.print(sats);
    oled.print(" hdop "); oled.println(hdop, 1);
    if (locValid) {
      oled.print("lat "); oled.println(gps.location.lat(), 6);
      oled.print("lng "); oled.println(gps.location.lng(), 6);
      oled.print("spd "); oled.print(kmh, 1); oled.println(" km/h");
      oled.print("age "); oled.print(age); oled.println(" ms");
    } else {
      oled.println("NO FIX YET");
      oled.print("chars "); oled.println(gps.charsProcessed());
    }
    if (stale) oled.println("STALE");
    oled.display();
  }
}
