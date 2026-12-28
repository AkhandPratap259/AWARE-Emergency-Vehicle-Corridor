// AWARE — OLED test (1 ESP32 + 1 OLED 0.96" SSD1306)
// Built 2026-11-19. Run AFTER the ESP-NOW pong test.
// Libraries: Adafruit SSD1306, Adafruit GFX Library
// (Arduino IDE > Tools > Manage Libraries, install once)
//
// WIRING (I2C) — FINAL, locked 2026-11-19, use your module's labels:
//   OLED GND -> ESP32 GND
//   OLED VDD -> ESP32 3V3 (VDD = power, not 5V)
//   OLED SCK -> GPIO 22 (SCK = clock, same as SCL)
//   OLED SDA -> GPIO 21
//
// WHAT YOU SHOULD SEE:
//   "AWARE" / "OLED OK"
//   then "AMBULANCE" / "APPROACHING" (2s)
//   then "NORMAL" / "no emergency" (2s)
//   then it repeats. Serial Monitor (115200) prints each step.
//
// If the OLED stays dark, check wiring/power first —
// VDD is 3V3, GND is connected, SDA/SCK are 21/22 not swapped.
// Address is FINAL 0x3C, do not change it.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void show(const char *line1, const char *line2) {
  Serial.print(line1);
  Serial.print(" | ");
  Serial.println(line2);
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println(line1);
  display.setTextSize(1);
  display.setCursor(0, 35);
  display.println(line2);
  display.display();
}

void setup() {
  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found at 0x3C — check wiring/power");
    while (true) delay(100);
  }
  Serial.println("AWARE OLED test — OLED found");
  show("AWARE", "OLED OK");
  delay(2000);
}

void loop() {
  show("AMBULANCE", "APPROACHING");
  delay(2000);
  show("NORMAL", "no emergency");
  delay(2000);
}
