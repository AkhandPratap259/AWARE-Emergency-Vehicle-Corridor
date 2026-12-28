# AWARE — ESP32-S3 Board: Deep Pin Analysis

**Source:** two photos from the user, 10 Dec 2026 (front + back of the board), read pin-by-pin from enlarged crops, then cross-checked against the published pinout for this board type (Freenove ESP32-S3-WROOM FNK0085 / generic 40-pin ESP32-S3 CAM). The header order read from the photos matches the published pinout exactly.

**Photos:** `~/workspace/user/media_library/image/IMG20261210125713.jpg` (front), `IMG20261210125723.jpg` (back).

## 1. What this board is

- **ESP32-S3 CAM board, 40-pin** (20 pins a side), 22 x 60 mm carrier.
- **Module:** ESP32-S3-WROOM-1, **N16R8 confirmed** from the shield close-up (10 Dec 2026): shield reads "ESP32-S3-N16R8", "N16R8", "FCC ID: 2ADGX-ESP32S3N16R8", "IC: 25918-ESP32S3N16R8", "CMIIT ID: 2022DP12107", CE mark. 16 MB flash + 8 MB octal PSRAM. Arduino settings: Flash 16MB, PSRAM OPI PSRAM.
- **Camera:** OV2640 2 MP on a 24-pin FPC flex, plugged into the board's FFC connector. Flex printed "RHYX M21-45". Camera PWDN/RESET are not wired (must be -1 in code).
- **microSD slot** on the back, push-push, 1-bit SDMMC. **Slot is EMPTY — no card inserted** (user confirmed 10 Dec 2026; the dark shape in the back photo was the slot itself, not a card). Nothing to remove.
- **Two USB-C ports** (bottom, FRONT view — antenna top, camera/shield facing you): right = **USB-UART** (programming + Serial Monitor, via bridge chip; beside the GND corner, BOOT button above it), left = **USB-OTG** (native USB; beside the 5V corner, EN/RST button above it). Use USB-UART for Arduino upload and Serial Monitor. CORRECTION 12 Dec 2026: earlier versions of this map had left/right swapped — the back silkscreen reads USB-UART bottom-left / USB-OTG bottom-right in BACK view, which mirrors to right/left in front view. Confirmed on hardware 12 Dec: the left (5V-side) port's COM dropped and reconnected on RST, i.e. it is native USB.
- **Buttons:** EN/RST (reset) and BOOT (GPIO 0). If upload fails, hold BOOT, press EN/RST, release EN/RST, then release BOOT.
- **LEDs** (near the USB ports): ON (power), TX, RX, **IO2** (normal LED on GPIO 2), **48** (WS2812 addressable RGB LED on GPIO 48).
- **Back silkscreen:** "V1695", "127294G_Y1127_231016", "USB-UART", "USB-OTG", "Camera", "SD Card", "PSRAM".
- **Orientation in the photos:** antenna at the top, USB-C ports at the bottom. Left header = J1, right header = J2. All pin lists below run top (antenna) to bottom (USB).

## 2. Left header (J1) — every pin, top to bottom

| # | Silk | GPIO | What it is on this board | AWARE use |
|---|------|------|--------------------------|-----------|
| 1 | 3V3 | — | 3.3 V out, ~500 mA. **Only 3V3 pin on the board.** All sensors share it via a breadboard rail. | Power for OLED, MPU6050, GPS |
| 2 | EN | — | CHIP_PU / enable. Low = chip off. Not a GPIO. (EN/RST button is on this line.) | — |
| 3 | 4 | 4 | **CAM_SIOD** (camera control data). Occupied while the camera is plugged in. Header hole made no contact during the 13 Dec 2026 toggle test (direct 4-to-GND wire read HIGH); user later instructed to mark GPIO 4 as a working pin (13 Dec 2026). Toggle stays on GPIO 1 — proven assembly, do not disturb. | Spare (marked working 13 Dec 2026) |
| 4 | 5 | 5 | **CAM_SIOC** (camera control clock). Occupied while the camera is plugged in. | Spare |
| 5 | 6 | 6 | **CAM_VSYNC**. Occupied while the camera is plugged in. | Spare |
| 6 | 7 | 7 | **CAM_HREF**. Occupied while the camera is plugged in. | **GPS RX** (final, 13 Dec 2026) |
| 7 | 15 | 15 | **CAM_XCLK** (camera clock). Occupied while the camera is plugged in. | Keypad row 4 |
| 8 | 16 | 16 | **CAM_D7** (camera data bit 7). Occupied while the camera is plugged in. | Spare (GPS moved to 18/7, 13 Dec 2026) |
| 9 | 17 | 17 | **CAM_D6** (camera data bit 6). Occupied while the camera is plugged in. | Spare (GPS moved to 18/7, 13 Dec 2026) |
| 10 | 18 | 18 | **CAM_D5** (camera data bit 5). Occupied while the camera is plugged in. | **GPS TX** (final, 13 Dec 2026) |
| 11 | 8 | 8 | **CAM_D2** (camera data bit 2). Occupied while the camera is plugged in. (Also Arduino default I2C SDA on S3.) | Keypad col 4 |
| 12 | 3 | 3 | **Strapping pin** (ROM boot-message print). Do not use for sensors. | — DO NOT USE — |
| 13 | 46 | 46 | **Strapping pin** (boot mode). Do not use for sensors. | — DO NOT USE — |
| 14 | 9 | 9 | **CAM_D1** (camera data bit 1). Occupied while the camera is plugged in. (Also Arduino default I2C SCL on S3.) | Keypad col 1 |
| 15 | 10 | 10 | **CAM_D3** (camera data bit 3). Occupied while the camera is plugged in. | Keypad col 2 |
| 16 | 11 | 11 | **CAM_D0** (camera data bit 0). Occupied while the camera is plugged in. | Keypad col 3 |
| 17 | 12 | 12 | **CAM_D4** (camera data bit 4). Occupied while the camera is plugged in. | Keypad row 2 |
| 18 | 13 | 13 | **CAM_PCLK** (camera pixel clock). Occupied while the camera is plugged in. | Keypad row 1 |
| 19 | 14 | 14 | Free GPIO (not used by camera or SD). | Keypad row 3 |
| 20 | 5V | — | 5 V in/out (USB 5 V). **Only 5V pin on the board.** | — |

## 3. Right header (J2) — every pin, top to bottom

| # | Silk | GPIO | What it is on this board | AWARE use |
|---|------|------|--------------------------|-----------|
| 1 | TX | 43 | UART0 TX (U0TXD). Serial to the USB-UART bridge. Needed for Serial Monitor. | — DO NOT USE for sensors — |
| 2 | RX | 44 | UART0 RX (U0RXD). Serial to the USB-UART bridge. Needed for Serial Monitor. | — DO NOT USE for sensors — |
| 3 | 1 | 1 | Free GPIO. | **Toggle** (moved from GPIO 4, 13 Dec 2026 — GPIO 4 hole faulty) |
| 4 | 2 | 2 | Free GPIO. Has the **IO2 LED** (normal LED) on the board. | **TX LED** (blinks on each ESP-NOW send) |
| 5 | 42 | 42 | Free GPIO. | Spare |
| 6 | 41 | 41 | Free GPIO. | Spare |
| 7 | 40 | 40 | **SD_D0** (SD card data). Occupied while the SD card is in use. | Spare (SD removed) |
| 8 | 39 | 39 | **SD_CLK** (SD card clock). Occupied while the SD card is in use. | Spare (SD removed) |
| 9 | 38 | 38 | **SD_CMD** (SD card command). Occupied while the SD card is in use. | Spare (SD removed) |
| 10 | 37 | 37 | **PSRAM** (octal PSRAM data). Not usable for sensors. | — DO NOT USE — |
| 11 | 36 | 36 | **PSRAM** (octal PSRAM data). Not usable for sensors. | — DO NOT USE — |
| 12 | 35 | 35 | **PSRAM** (octal PSRAM data). Not usable for sensors. | — DO NOT USE — |
| 13 | 0 | 0 | **BOOT button + strapping pin** (boot mode). Must be HIGH at boot; the BOOT button pulls it LOW. Do not use for sensors. | — DO NOT USE — |
| 14 | 45 | 45 | **Strapping pin** (VDD_SPI flash voltage). Do not use for sensors. | — DO NOT USE — |
| 15 | 48 | 48 | **WS2812 addressable RGB LED** on the board. Needs a NeoPixel/RMT driver, not a plain digitalWrite. | — Not used by the sketch — |
| 16 | 47 | 47 | Free GPIO. | **OLED/MPU6050 SCL** (moved here 12 Dec 2026 — see GPIO 20) |
| 17 | 21 | 21 | Free GPIO. | **OLED SDA** |
| 18 | 20 | 20 | **USB D+** (native USB, left front port). NOT a free GPIO — I2C on this pin finds no devices (confirmed on hardware 12 Dec 2026). My original analysis wrongly listed it as free. | — DO NOT USE for sensors — |
| 19 | 19 | 19 | **USB D-** (native USB, left front port). NOT a free GPIO. | — DO NOT USE for sensors — |
| 20 | GND | — | Ground. **Only GND pin on the headers.** All sensors share it via a breadboard rail. | Ground for all sensors |

## 4. Camera connector (on-board, not a header pin)

- 24-pin 0.5 mm FPC, DVP parallel 8-bit. The OV2640 flex is currently plugged in.
- Camera signals and the GPIO each one uses (this is the board's internal wiring, `CAMERA_MODEL_ESP32S3_EYE` in the Arduino core):
  - XCLK 15, SIOD 4, SIOC 5, VSYNC 6, HREF 7, PCLK 13
  - D0 11, D1 9, D2 8, D3 10, D4 12, D5 18, D6 17, D7 16
- **Consequence:** while the camera is plugged in, GPIO 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18 are all owned by the camera. That is exactly the set our GPS, keypad and toggle need. **The camera must be unplugged before wiring.** The camera is NOT fixed to the metal shield — it is a loose module held only by the flex cable in the FFC connector (user confirmed 10 Dec 2026; an AI-generated video had wrongly shown it mounted on the shield). To remove: lift the black latch bar on the FFC connector and pull the flex out gently. The latch is stiff when new — lift it a little at each end alternately with a fingernail or thin plastic edge, never force one side. Keep the camera aside — it is not used by AWARE.

## 5. microSD slot (back of board)

- 1-bit SDMMC only: CLK 39, CMD 38, D0 40. A card is currently inserted.
- AWARE does not use the SD card. **The slot is empty — no card, nothing to remove** (user confirmed 10 Dec 2026). GPIO 38, 39, 40 are free.

## 6. What does NOT exist on this board (vs the old regular ESP32)

- **GPIO 22** — no pin. OLED/MPU6050 SCL therefore moves off 22. It was first put on GPIO 20, but GPIO 20 is the USB D+ pin and I2C finds no devices on it (hardware-confirmed 12 Dec 2026: scan empty in both SDA/SCL orientations). **SCL is now GPIO 47.**
- **GPIO 23, 25, 26, 27, 32, 33** — no pins. This is why the keypad cannot use the old rows 13, 12, 14, 27 / cols 26, 25, 33, 32.
- **No second GND, no second 3V3.** Only one of each on the headers.
- **No GPIO 35, 36, 37 for sensors** — they are the octal PSRAM pins (N16R8).

## 7. Revised pin map for THIS board (AWARE ambulance unit)

| Function | Pin | Change vs old ESP32 |
|---|---|---|
| OLED SSD1306 SDA | GPIO 21 | Same |
| OLED SSD1306 SCL | **GPIO 47** | **Changed from 22 (does not exist); GPIO 20 tried first but it is USB D+ and I2C fails on it** |
| MPU6050 SDA / SCL | GPIO 21 / 47 | Same I2C bus as OLED (addresses 0x3C / 0x68) |
| GPS NEO-6M TX | **GPIO 18** | **Changed from GPIO 16 on 13 Dec 2026 (see note below)** |
| GPS NEO-6M RX | **GPIO 7** | **Changed from GPIO 17 on 13 Dec 2026. Zero GPS data on 16/17, swapped TX/RX, and on 18/7 until GPS power wires were twist-joined into the shared 3V3/GND holes; data then flowed on 18/7 (gpsChars ~162/s, count 141-143). Kept on 18/7 — proven assembly, do not disturb.** |
| Keypad rows R1–R4 | **GPIO 13, 12, 14, 15** | **Changed — old row 4 was 27, which does not exist** |
| Keypad cols C1–C4 | **GPIO 9, 10, 11, 8** | **Changed — old cols 26, 25, 33, 32 do not exist** |
| Toggle (middle pin) | **GPIO 1** | **Changed from GPIO 4 during 13 Dec 2026 rebuild (hole made no contact then; GPIO 4 later marked working on user instruction, toggle stays on GPIO 1). ON = LOW, INPUT_PULLUP** |
| TX LED | GPIO 2 | Same (IO2 LED on this board) |
| RGB LED | GPIO 48 | Not used by the sketch |

- All 8 keypad pins sit on the left header, all freed by removing the camera.
- I2C: SDA 21 + SCL 47, set explicitly in the sketch (`Wire.begin(21, 47)`). Never GPIO 19/20 — they are the USB D-/D+ pins. Arduino's S3 default I2C is 8/9 — do not rely on the default.
- GPS: Serial2 on RX 18 / TX 7, 9600 baud (final, 13 Dec 2026 — corrected 14 Dec 2026; this line previously contradicted the table above with the old 16/17).
- Activation PIN stays **0000**. Toggle OFF = nothing; toggle ON + 0000 + `#` = EMERGENCY ACTIVE; 3 wrong = 10 s lockout.

## 8. Before wiring — do these first

1. **Unplug the camera** (lift the FFC latch, pull the flex out). Frees 14 GPIO pins.
2. **SD card: nothing to do** — the slot is empty (confirmed 10 Dec 2026).
3. **Use the USB-UART port** (right USB-C in front view, beside the GND corner, BOOT above it) for upload and Serial Monitor. The left (5V-side, EN/RST above it) USB-OTG port is native USB, not the programming port.
4. **Breadboard rails:** one rail for 3V3, one rail for GND — every sensor shares the single 3V3 and single GND header pins.

## 9. Do-not-use list (summary)

- **35, 36, 37** — octal PSRAM.
- **0** — BOOT button / strapping.
- **3, 45, 46** — strapping pins.
- **43 (TX), 44 (RX)** — UART0 / Serial Monitor.
- **19, 20** — native USB D-/D+ (left front USB port). Not free GPIO; I2C on GPIO 20 finds no devices.
- **48** — WS2812 RGB LED (addressable, not a plain LED).
- **4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18** — camera, until the camera is unplugged.
- **38, 39, 40** — SD card pins (slot is empty, so these are free).

## 10. Module variant — RESOLVED

- Shield close-up (10 Dec 2026) reads "ESP32-S3-N16R8", "N16R8", "FCC ID: 2ADGX-ESP32S3N16R8", "IC: 25918-ESP32S3N16R8", "CMIIT ID: 2022DP12107", CE mark. **Confirmed N16R8: 16 MB flash + 8 MB octal PSRAM.** Arduino settings (Flash 16MB, PSRAM OPI PSRAM) are correct for this module.
