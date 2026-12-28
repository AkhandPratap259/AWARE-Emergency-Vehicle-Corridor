// AWARE — Keypad + toggle test, ambulance ESP32 ONLY
// Built 2026-11-19. FINAL pins — use exactly these, no changes.
// Library: Keypad by Mark Stanley (Arduino IDE > Tools > Manage Libraries)
//
// FINAL WIRING — ambulance ESP32:
//   4x4 membrane keypad (8 pins):
//     Rows R1-R4 -> GPIO 13, 12, 14, 27
//     Cols C1-C4 -> GPIO 26, 25, 33, 32
//   SPST toggle switch (latching, 2 pins):
//     One pin -> GPIO 4
//     Other pin -> GND
//     Toggle ON = switch closed = GPIO 4 reads LOW (INPUT_PULLUP, no resistor)
//   Serial Monitor: 115200
//
// FLOW — FINAL:
//   Toggle OFF: nothing happens, no emergency.
//   Toggle ON alone: nothing happens, no emergency.
//   Toggle ON + correct 4-digit code: EMERGENCY ACTIVE.
//   Wrong code: no activation. 3 wrong codes in a row: keypad locked 10 s.
//   Toggle OFF, or 45 s after activation: emergency ends, back to NORMAL.
//
// TEST CODE is 1234 — TEST ONLY. Set your own code before the demo.
// What you should see in Serial Monitor:
//   Toggle ON, type 1-2-3-4 on the keypad, then press #
//   -> "EMERGENCY ACTIVE"
//   Toggle OFF -> "EMERGENCY ENDED — NORMAL"

#include <Keypad.h>

const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 32};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

const int TOGGLE_PIN = 4;
const char SECRET_CODE[] = "1234";
String entered = "";
int wrongCount = 0;
unsigned long lockUntil = 0;
unsigned long activeSince = 0;
bool emergencyActive = false;

void setup() {
  Serial.begin(115200);
  pinMode(TOGGLE_PIN, INPUT_PULLUP);
  Serial.println("AWARE keypad + toggle test — toggle ON, enter code, press #");
  Serial.println("Test code is 1234 (TEST ONLY — set your own before demo)");
}

void loop() {
  bool toggleOn = (digitalRead(TOGGLE_PIN) == LOW);

  if (!toggleOn) {
    if (emergencyActive) {
      emergencyActive = false;
      entered = "";
      Serial.println("EMERGENCY ENDED — NORMAL");
    }
    return;
  }

  if (emergencyActive) {
    if (millis() - activeSince > 45000) {
      emergencyActive = false;
      entered = "";
      Serial.println("45 s TIMEOUT — EMERGENCY ENDED — NORMAL");
    }
    return;
  }

  if (millis() < lockUntil) return;

  char key = keypad.getKey();
  if (!key) return;

  if (key == '#') {
    if (entered == SECRET_CODE) {
      emergencyActive = true;
      activeSince = millis();
      wrongCount = 0;
      entered = "";
      Serial.println("EMERGENCY ACTIVE");
    } else {
      wrongCount++;
      entered = "";
      Serial.print("WRONG CODE (");
      Serial.print(wrongCount);
      Serial.println("/3)");
      if (wrongCount >= 3) {
        wrongCount = 0;
        lockUntil = millis() + 10000;
        Serial.println("LOCKED 10 s — wait, then try again");
      }
    }
    return;
  }

  if (key >= '0' && key <= '9' && entered.length() < 4) {
    entered += key;
    Serial.print("Key pressed: ");
    Serial.println(key);
  }
}
