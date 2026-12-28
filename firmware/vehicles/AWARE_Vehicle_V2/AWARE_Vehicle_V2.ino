// AWARE — Vehicle unit receiver (Phase 5, 20 Dec 2026)
// ONE sketch for all three vehicles: change VEHICLE_ID below.
//   V1: same lane, approaching I1. Alert when I1 PREPARE/ACTIVE.
//   V2: further ahead, approaching I2. Alert earlier:
//       I2 MONITOR/PREPARE/ACTIVE.
//   V3: separate road. NEVER alerted — its job is proving that.
// The alert decision is made by the ambulance Decision Engine and
// carried in the decision packet (alertV1/alertV2); this unit only
// displays its own advisory. Advisories come DIRECTLY from the
// ambulance by ESP-NOW — the Signal Controller does not relay.
// Safety: bad integrity check ignored; no valid decision for > 5 s
// -> NO ALERT (fail-safe, never a stuck warning).
//
// WIRING (regular ESP32, NOT the S3 — S3 21/47 does not apply):
//   OLED VDD -> 3V3, GND -> GND, SDA -> GPIO 21, SCK -> GPIO 22
//   (module labels GND, VDD, SCK, SDA; SCK = SCL; address 0x3C)
// BOARD: ESP32 Dev Module. Serial Monitor 115200.
// LIBRARIES: Adafruit SSD1306, Adafruit GFX.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <esp_now.h>

const int VEHICLE_ID = 2;            // <-- 1, 2 or 3, one per board

const int I2C_SDA = 21;
const int I2C_SCL = 22;
const uint8_t OLED_ADDR = 0x3C;
const unsigned long STALE_MS = 5000;

enum JState { NORMAL = 0, MONITOR = 1, PREPARE = 2, ACTIVE = 3, RELEASE = 4 };
const char* stateName(uint8_t s) {
  switch (s) { case 1: return "MONITOR"; case 2: return "PREPARE";
    case 3: return "ACTIVE"; case 4: return "RELEASE"; default: return "NORMAL"; }
}

// Packet format — byte-for-byte the ambulance/Signal Controller struct.
struct __attribute__((packed)) DecisionPacket {
  uint8_t type;           // 10
  uint8_t i1, i2, i3;     // 0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE, 4 RELEASE
  uint8_t alertV1, alertV2;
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

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledOk = false;
uint8_t jState[3] = {NORMAL, NORMAL, NORMAL};
bool alert = false;
bool everHeard = false;
unsigned long lastDecision = 0;
unsigned long decisionsOk = 0, decisionsBad = 0, beaconsSeen = 0;
unsigned long lastDraw = 0;

void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  (void)info;
  if (len < 1) return;
  if (data[0] == 1) { beaconsSeen++; return; }        // beacon: count only
  if (data[0] != 10 || len < (int)sizeof(DecisionPacket)) return;
  DecisionPacket d;
  memcpy(&d, data, sizeof(d));
  if (d.check != integrityHash((uint8_t*)&d, sizeof(d) - sizeof(d.check))) {
    decisionsBad++;
    return;                                            // bad packet: never act
  }
  decisionsOk++;
  everHeard = true;
  lastDecision = millis();
  jState[0] = d.i1; jState[1] = d.i2; jState[2] = d.i3;
  bool newAlert = (VEHICLE_ID == 1) ? (d.alertV1 == 1)
                : (VEHICLE_ID == 2) ? (d.alertV2 == 1)
                : false;                               // V3 never
  if (newAlert != alert) {
    alert = newAlert;
    Serial.print("[V"); Serial.print(VEHICLE_ID); Serial.print("] ");
    Serial.println(alert ? "ALERT - AMBULANCE APPROACHING, GIVE WAY"
                         : "alert cleared - NO ALERT");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.print("AWARE VEHICLE V"); Serial.print(VEHICLE_ID);
  Serial.println(" - listening directly to the ambulance");
  Wire.begin(I2C_SDA, I2C_SCL);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  Serial.println(oledOk ? "[OLED] FOUND at 0x3C" : "[OLED] NOT FOUND - check 3V3/GND/SDA 21/SCK 22");
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) Serial.println("[ESP-NOW] init FAILED");
  else esp_now_register_recv_cb(onReceive);
  Serial.println("[ESP-NOW] ready. Start the ambulance indoor demo.");
}

void loop() {
  bool stale = everHeard && (millis() - lastDecision > STALE_MS);
  if (stale && alert) {
    alert = false;                                     // fail-safe
    Serial.println("[SAFETY] no decision > 5 s - NO ALERT");
  }
  if (millis() - lastDraw >= 500) {
    lastDraw = millis();
    Serial.print("[V"); Serial.print(VEHICLE_ID); Serial.print("] ");
    Serial.print(alert ? "ALERT" : "no alert");
    Serial.print(" I1 "); Serial.print(stateName(jState[0]));
    Serial.print(" I2 "); Serial.print(stateName(jState[1]));
    Serial.print(" I3 "); Serial.print(stateName(jState[2]));
    Serial.print(" decisions "); Serial.print(decisionsOk);
    Serial.print(" bad "); Serial.print(decisionsBad);
    Serial.print(" beacons "); Serial.println(beaconsSeen);
    if (oledOk) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.print("AWARE VEHICLE V"); oled.println(VEHICLE_ID);
      oled.println();
      if (alert) {
        oled.setTextSize(2);
        oled.println("AMBULANCE");
        oled.setTextSize(1);
        oled.println("APPROACHING");
        oled.println("GIVE WAY");
      } else if (!everHeard) {
        oled.println("Waiting for");
        oled.println("ambulance...");
      } else if (stale) {
        oled.println("NO SIGNAL");
        oled.println("NO ALERT");
      } else {
        oled.setTextSize(2);
        oled.println("NO ALERT");
        oled.setTextSize(1);
      }
      oled.setCursor(0, 56);
      if (VEHICLE_ID == 3) oled.print("Separate road");
      else { oled.print("I"); oled.print(VEHICLE_ID); oled.print(" ");
             oled.print(stateName(jState[VEHICLE_ID - 1])); }
      oled.display();
    }
  }
  delay(10);
}
