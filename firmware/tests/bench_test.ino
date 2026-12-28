// AWARE — Hardware bench test (1 ESP32 + 1 OLED + 1 traffic light module)
// Updated 2026-11-19, exactly as the user specified that evening.
// No new behaviour invented — see the rules below.
//
// BOARD: ESP32 dev kit (any of the 5 bought — label this one "TEST").
// LIBRARIES (Arduino IDE > Tools > Manage Libraries, install once):
//   Adafruit SSD1306, Adafruit GFX Library
//
// WIRING — FINAL, locked 2026-11-19. Modules are 3-in-1 with
//   only 4 pins: GND, G, Y, R. There is NO VCC pin on the module.
//   The module gets its power through the R/Y/G pins from the ESP32.
//   Only 3 modules are used (1 per junction I1/I2/I3), other 6 are spares.
//   Traffic module: GND -> GND,
//                    R -> GPIO 25, Y -> GPIO 26, G -> GPIO 27
//   ACTIVE_HIGH = true (HIGH = LED on).
//   OLED 0.96" SSD1306 (I2C): VDD -> 3V3, GND -> GND,
//                    SDA -> GPIO 21, SCK -> GPIO 22 (SCK = SCL, clock)
//
// RULES (user, 2026-11-19):
//   1. OLED text size 4. Scroll if required (text wider than the
//      128 px screen scrolls left, step by step).
//   2. The STATE NAME scrolls.
//   3. Delays: NORMAL 1 s, PREPARE 3 s, RELEASE 2 s.
//      ACTIVE is 6 s (see rule 4 — this overrides the 4 s in the
//      1s / 3s / 4s / 2s list for ACTIVE).
//   4. ACTIVE is RED, with large scrolling text "AMBULANCE PASSING",
//      duration 6 s.
//
// CYCLE (one full cycle, then it repeats):
//   NORMAL  : Green ON,  OLED "NORMAL",            1 s
//   PREPARE : Yellow ON, OLED "PREPARE",           3 s
//   ACTIVE  : Red ON,    OLED "AMBULANCE PASSING" (scrolling), 6 s
//   RELEASE : Yellow ON, OLED "RELEASE",           2 s
//   then back to NORMAL. Serial Monitor (115200) prints each step too.
//
// If a colour never lights, check wiring/power first — do not change
// the pins above. If the OLED stays dark, check SDA/SCK are 21/22,
// VDD is 3V3, and the address below is 0x3C.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define USE_OLED true
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

#define PIN_R 25
#define PIN_Y 26
#define PIN_G 27

// true = module lights on HIGH (most common). false = lights on LOW.
const bool ACTIVE_HIGH = true;

// Delays, in milliseconds — user-specified, 2026-11-19.
const unsigned long DELAY_NORMAL_MS  = 1000;  // 1 s
const unsigned long DELAY_PREPARE_MS = 3000;  // 3 s
const unsigned long DELAY_ACTIVE_MS  = 6000;  // 6 s, red
const unsigned long DELAY_RELEASE_MS = 2000;  // 2 s

// OLED text size — user-specified: 4.
const uint8_t TEXT_SIZE = 4;
// Scroll step: how far the text moves each step, in pixels.
const int SCROLL_STEP_PX = 4;
// Scroll step delay: how long each scroll step shows, in ms.
const unsigned long SCROLL_STEP_MS = 80;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setLight(bool r, bool y, bool g) {
  digitalWrite(PIN_R, ACTIVE_HIGH ? (r ? HIGH : LOW) : (r ? LOW : HIGH));
  digitalWrite(PIN_Y, ACTIVE_HIGH ? (y ? HIGH : LOW) : (y ? LOW : HIGH));
  digitalWrite(PIN_G, ACTIVE_HIGH ? (g ? HIGH : LOW) : (g ? LOW : HIGH));
}

// Show the state name in text size 4, for the full duration.
// If the text is wider than the screen, it scrolls left, step by
// step, until the duration is over. If it fits, it stays still.
void showScrolling(const char *stateName, unsigned long durationMs) {
  Serial.print(stateName);
  Serial.print(" | ");
  Serial.print(durationMs);
  Serial.println(" ms");
  if (!USE_OLED) {
    delay(durationMs);
    return;
  }
  display.setTextSize(TEXT_SIZE);
  display.setTextColor(SSD1306_WHITE);
  // Text width in pixels at size 4: 6 px per character at size 1,
  // x 4 = 24 px per character.
  int textWidth = strlen(stateName) * 6 * TEXT_SIZE;
  unsigned long startMs = millis();
  int x = SCREEN_WIDTH;  // start just off the right edge
  // If the text fits, centre it and hold it still for the duration.
  if (textWidth <= SCREEN_WIDTH) {
    x = (SCREEN_WIDTH - textWidth) / 2;
    display.clearDisplay();
    display.setCursor(x, 16);
    display.println(stateName);
    display.display();
    delay(durationMs);
    return;
  }
  // Text is wider than the screen: scroll it left until time is up.
  while (millis() - startMs < durationMs) {
    display.clearDisplay();
    display.setCursor(x, 16);
    display.println(stateName);
    display.display();
    delay(SCROLL_STEP_MS);
    x -= SCROLL_STEP_PX;
    if (x + textWidth < 0) {
      x = SCREEN_WIDTH;  // start again from the right
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_Y, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  setLight(false, false, false);
  if (USE_OLED) {
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
      Serial.println("OLED not found at 0x3C — check wiring/address");
    } else {
      display.clearDisplay();
      display.display();
    }
  }
  Serial.println("AWARE bench test ready — one ESP32 + OLED + traffic module");
}

void loop() {
  // NORMAL — no emergency: green, 1 s.
  setLight(false, false, true);
  showScrolling("NORMAL", DELAY_NORMAL_MS);

  // PREPARE — ambulance approaching: yellow, 3 s.
  setLight(false, true, false);
  showScrolling("PREPARE", DELAY_PREPARE_MS);

  // ACTIVE — red, 6 s, scrolling "AMBULANCE PASSING".
  setLight(true, false, false);
  showScrolling("AMBULANCE PASSING", DELAY_ACTIVE_MS);

  // RELEASE — restoring: yellow, 2 s.
  setLight(false, true, false);
  showScrolling("RELEASE", DELAY_RELEASE_MS);
}
