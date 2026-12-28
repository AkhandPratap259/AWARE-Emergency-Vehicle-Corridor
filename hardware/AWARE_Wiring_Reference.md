# AWARE — Complete Wiring Reference (Refined)

One list for all connections. FINAL pins — use exactly these, no changes.
Wire by the label printed on each module, not by position.
Keep each ESP32 beside the breadboard, not on it (it covers the holes).

## Board 1 — Ambulance unit (ESP32 #1)

| Part | Wire | ESP32 pin |
|---|---|---|
| OLED 0.96" | GND | GND |
| OLED 0.96" | VDD | 3V3 (not 5V) |
| OLED 0.96" | SCK (SCL) | GPIO 22 |
| OLED 0.96" | SDA | GPIO 21 |
| Keypad row R1 | R1 | GPIO 13 |
| Keypad row R2 | R2 | GPIO 12 |
| Keypad row R3 | R3 | GPIO 14 |
| Keypad row R4 | R4 | GPIO 27 |
| Keypad col C1 | C1 | GPIO 26 |
| Keypad col C2 | C2 | GPIO 25 |
| Keypad col C3 | C3 | GPIO 33 |
| Keypad col C4 | C4 | GPIO 32 |
| Toggle switch (3-pin SPDT) | middle pin | GPIO 4 |
| Toggle switch (3-pin SPDT) | one side pin | GND |
| Toggle switch (3-pin SPDT) | other side pin | leave empty |
| GPS NEO-6M | VCC | 3V3 |
| GPS NEO-6M | GND | GND |
| GPS NEO-6M | TX | GPIO 16 (labelled RX2) |
| GPS NEO-6M | RX | GPIO 17 (labelled TX2) |
| IMU MPU6050 | VCC | 3V3 |
| IMU MPU6050 | GND | GND |
| IMU MPU6050 | SDA | GPIO 21 (same line as OLED SDA) |
| IMU MPU6050 | SCL | GPIO 22 (same line as OLED SCL) |
| USB cable | — | laptop |

Toggle: ON = lever toward the GND side. If ON feels reversed, move the
GND wire to the other side pin. Test code 1234 is TEST ONLY.

## Board 2 — Signal Controller / Junction unit (ESP32 #2)

| Part | Wire | ESP32 pin |
|---|---|---|
| I1 traffic module | R | GPIO 25 |
| I1 traffic module | Y | GPIO 26 |
| I1 traffic module | G | GPIO 27 |
| I1 traffic module | GND | GND |
| I2 traffic module | R | GPIO 32 |
| I2 traffic module | Y | GPIO 33 |
| I2 traffic module | G | GPIO 14 |
| I2 traffic module | GND | GND |
| I3 traffic module | R | GPIO 16 (labelled TX2) |
| I3 traffic module | Y | GPIO 17 (labelled RX2) |
| I3 traffic module | G | GPIO 13 |
| I3 traffic module | GND | GND |
| LED matrix 1 (MAX7219) | VCC | **3V3 pin** (FINAL — 2026-12-01: 5V caused intermittent bit errors because the ESP32 sends 3.3V signals; powering the matrices from 3V3 makes the logic levels match) |
| LED matrix 1 (MAX7219) | GND | GND |
| LED matrix 1 (MAX7219) | DIN | GPIO 23 |
| LED matrix 1 (MAX7219) | CLK | GPIO 18 |
| LED matrix 1 (MAX7219) | CS | GPIO 5 |
| LED matrix 2 (MAX7219) | DIN | **GPIO 23 (same as matrix 1 — PARALLEL, NOT chained)** |
| LED matrix 2 (MAX7219) | CLK | GPIO 18 (shared with matrix 1) |
| LED matrix 2 (MAX7219) | CS | **GPIO 4 (separate pin — parallel wiring)** |
| LED matrix 2 (MAX7219) | VCC | **3V3 pin** (same as matrix 1) |
| LED matrix 2 (MAX7219) | GND | GND |
| Test button (optional) | one pin | GPIO 19 |
| Test button (optional) | other pin | GND |
| USB cable | — | laptop |

Traffic modules: 4 pins only — GND, G, Y, R. NO VCC pin. Power comes
through the R/Y/G pins from the ESP32. No resistors (built in).

## Current state (2026-12-01, updated 15:49 IST)

- Ambulance board: fully wired, Step 5 verified (ESP-NOW live, GPS fix).
- Junction board: 2 traffic modules + 2 matrices wired. I3 NOT wired yet
  (shortage of male-to-female jumper wires — wire it when they arrive).
- **LED matrices: PARALLEL wiring is now FINAL (2026-12-01 17:49, verified working).** Both DIN on GPIO 23, both CLK on GPIO 18, M1 CS GPIO 5, M2 CS GPIO 4, VCC 3V3. The DOUT→DIN daisy chain was the fault — M2 kept failing (dark, then fully lit from corrupted data). Do NOT go back to the chain. The matching sketch is `signal_controller_direct_spi_parallel.ino`. VCC stays 3V3; do NOT move it back to 5V.
- One junction module showed nothing at all in the self-test after
  rewiring — check it against the table above, GND first, then the
  swap test (working module into the same wires).
