# AWARE — Hardware Fact Sheet (verified)

**Purpose:** a single, checked source of truth for AWARE hardware, written after reading the entire restored conversation transcript (14 Nov – 4 Dec 2026, 550 messages, `~/workspace/Account_Migration/Assess_final_year_project_feasibility/Conversation_Transcript/TRANSCRIPT.md`) and verifying every fact against the actual files on disk. Written 10 Dec 2026 after the main agent gave the user the wrong Signal Controller sketch and put a pin on GPIO 4 (the second LED matrix's chip-select). **Consult this file before giving any AWARE sketch, pin, or wiring instruction.**

**How to read the sources:** `T:<date>` = transcript message on that date. `F:<path>:<line>` = a line in a file on disk, verified 10 Dec 2026. Where the transcript and the files disagree, both are stated and the evidence is weighed.

---

## 1. Which sketch is actually on each board

### Signal Controller (junction unit) — WORKING sketch

**File:** `~/workspace/goals/aware-final-year-project/files/AWARE_Signal_Controller_Complete/signal_controller_direct_spi_parallel.ino`
**Built:** 1 Dec 2026 (header line 2). **451 lines.**
**Verified working on hardware:** 1 Dec 2026 17:49 — user: "all good, everything is working perfectly" (T:1 Dec 17:49). Junction button test PASSED 1 Dec 2026 (GOAL.md line 30).

**Why this one and not the others:**
- It drives the two LED matrices by **direct SPI, in parallel, with no matrix library** (`F:.../signal_controller_direct_spi_parallel.ino:1-16`, `SPISettings(100000, ...)` line 119). Each matrix gets its own chip-select: M1 CS GPIO 5, M2 CS GPIO 4, shared DIN GPIO 23, shared CLK GPIO 18.
- It contains the fixes earned during the 1 Dec matrix debugging: intensity 3 (line 132), `matrixMode` starts at 255 (line 228), radio started before the matrix with a 500 ms settle delay (lines 376-385), re-initialisation of both matrix chips every 2 s (`REINIT_MS = 2000`, line 81), beacon counter printing every 5 s (lines 439-446), and the lengthened button-test timings (PREPARE 1 s, ACTIVE 15 s, RELEASE 8 s; lines 77-79).
- Boot message: `AWARE SIGNAL CONTROLLER (DIRECT SPI, PARALLEL, 2s re-init) — boot complete` (line 388).

**The pin-corrected version of this sketch (I3 fix, 9 Dec 2026):**
`~/workspace/goals/aware-final-year-project/files/AWARE_Signal_Controller_Complete/signal_controller_direct_spi_parallel_I3FIXED.ino`
Identical to the working sketch except I3 R 16→GPIO 22 and I3 Y 17→GPIO 21 (diff verified 10 Dec 2026 — only the two pin-array lines and the header comment differ). Deliverable copy: `~/workspace/your_files/signal_controller_parallel_I3FIXED.ino`. **This is the file to give the user for the Signal Controller, not the one below.**

### Signal Controller — NOT the working sketch (do not give this one)

**File:** `~/workspace/goals/aware-final-year-project/files/AWARE_Ambulance_and_Junction_Complete/signal_controller/signal_controller.ino` (293 lines)
**This is what was wrongly given to the user on 9 Dec 2026, and it broke the board** (I3 dead, I1/I2 stopped, matrix stuck, test auto-running).

**How it differs from the working sketch:**
- Uses the **MD_Parola / MD_MAX72xx libraries** (`#include <MD_Parola.h>`, line 57) instead of direct SPI.
- Drives **1 matrix only** (`MD_Parola matrix = MD_Parola(..., MATRIX_CS, 1)`, line 108) — it has no M2 CS pin at all.
- `matrixMode` starts at **0** (line 109). The working sketch starts it at 255 because starting at 0 meant "AWARE" was never drawn and the matrix stayed dark (see §4).
- Matrix intensity **8** (line 231). The working sketch uses **3** — at 8 the 5 V line sagged and the traffic modules went dull (T:1 Dec 12:53).
- Matrix is set up **before** WiFi/ESP-NOW (lines 230-233), and an ESP-NOW init failure does `return` (line 236), which aborts `setup()` before the self-test ever runs. The working sketch starts the radio first, waits 500 ms, then sets up the matrix last, and does not abort on ESP-NOW failure.
- Its header still describes the old 1-matrix setup and I3 on GPIO 16/17.

**Other Signal Controller variants in `AWARE_Signal_Controller_Complete/` — none of these is the working sketch:**
- `signal_controller.ino` — MD_Parola, **2 matrices chained** (M2 DIN ← M1 DOUT, shared CS GPIO 5). The chain is the known failure (§4). Do not use.
- `signal_controller_1matrix.ino` — MD_Parola, 1 matrix. Do not use.
- `signal_controller_direct_spi.ino` — direct SPI, but **2 matrices chained**. The chain is the known failure (§4). Do not use.
- `matrix_test.ino`, `matrix_only_test*.ino`, `matrix_direct_spi_test*.ino` — matrix-only test sketches from the 1 Dec debugging. Test tools only, not the controller.

### Ambulance unit — WORKING sketch

**File:** `~/workspace/goals/aware-final-year-project/files/AWARE_Emergency_Vehicle_Complete/ambulance_unit.ino` (267 lines)
**Built:** 21 Nov 2026 (T:21 Nov 15:08). **Verified on hardware:** 30 Nov–1 Dec 2026 — ESP-NOW seq 178, 179, 180 delivered continuously; real GPS fix in Azamgarh (lat 25.75478, lon 82.94921, 5 satellites); speed shown in m/s (T:1 Dec 00:07).

**How to tell it from the older copy:** it has `SECRET_CODE[] = "0000"` (line 55) and speed in m/s (`gps.speed.mps()`, line 152). See §7, contradiction 1.

**Do NOT give this older copy as the ambulance sketch:**
`~/workspace/goals/aware-final-year-project/files/AWARE_Ambulance_and_Junction_Complete/ambulance_unit/ambulance_unit.ino` — identical except PIN is still `"1234"` and speed is still km/h. (Diff verified 10 Dec 2026: only PIN, speed units, and one added serial line differ.)

### Vehicle units V1/V2/V3

**Not built yet. No vehicle sketch exists on disk** (verified 10 Dec 2026 — no `*vehicle*.ino` in the project files). The transcript records them as "the next build after this one" (signal-controller README §1). The Wokwi vehicle/junction projects are simulations, not the AWARE hardware code, and use different pins and values (see §7, contradiction 5). Do not present Wokwi code as the vehicle sketch.

### Decision Engine (Pi, on the ambulance)

**File:** `~/workspace/goals/aware-final-year-project/files/AWARE_Emergency_Vehicle_Complete/decision_engine_pi.py` (554 lines), with `decision_engine.py` (473 lines, laptop-side, older) alongside it.
**Status:** tested 4/4 PASS, unsafe transitions = 0 (T:19 Nov 12:49). **Not yet running live** — the Pi has not been procured (see §6). **Note:** both Pi engine files still carry `TEST_CODE = "1234"` (line 102) — that is the engine's own test-mode code, distinct from the hardware activation PIN 0000. Do not "fix" it to 0000 without checking with the user (see §7, contradiction 2).

### ESP32-S3 setup sketch — not working, not verified

`~/workspace/goals/aware-final-year-project/files/AWARE_ESP32S3_Setup/ambulance_unit_s3.ino` was started 9 Dec 2026 and stopped before completion. Do not give it as the ambulance sketch.

---

## 2. Signal Controller — complete GPIO pin map

Board: ESP32 Dev Module (one board). Serial Monitor 115200. Source: `F:.../signal_controller_direct_spi_parallel.ino:35-50` (header) and lines 69-75 (pin constants), cross-checked against T:19 Nov 15:12 and T:1 Dec 00:23.

| Function | Pin | Notes |
|---|---|---|
| I1 traffic module R | GPIO 25 | 3-in-1 module, 4 pins only (GND, G, Y, R). No VCC pin. Power comes through R/Y/G from the ESP32. No resistors (built into modules). ACTIVE_HIGH = true. |
| I1 traffic module Y | GPIO 26 | |
| I1 traffic module G | GPIO 27 | |
| I2 traffic module R | GPIO 32 | |
| I2 traffic module Y | GPIO 33 | |
| I2 traffic module G | GPIO 14 | |
| I3 traffic module R | **GPIO 22** (was GPIO 16) | Changed 9 Dec 2026 — see §5. |
| I3 traffic module Y | **GPIO 21** (was GPIO 17) | Changed 9 Dec 2026 — see §5. |
| I3 traffic module G | GPIO 13 | Unchanged. |
| All traffic modules GND | GND | Each module has its own GND wire to ESP32 GND. |
| LED matrix M1 DIN | GPIO 23 | Shared by both matrices. |
| LED matrix M1 CLK | GPIO 18 | Shared by both matrices. |
| LED matrix M1 CS | GPIO 5 | M1 only. |
| LED matrix M2 DIN | GPIO 23 | Same pin as M1 DIN — parallel, NOT chained to M1 DOUT. |
| LED matrix M2 CLK | GPIO 18 | Same pin as M1 CLK. |
| LED matrix M2 CS | **GPIO 4** | M2 only. **This is the pin the main agent wrongly assigned to I3 red on 9 Dec.** See §4. |
| LED matrices VCC (both) | **3V3 pin** | FINAL 2026-12-01. Was 5V; changed because 3.3 V signals into 5 V-powered chips caused intermittent bit errors (§4). |
| LED matrices GND (both) | GND | |
| Test button (optional) | GPIO 19 → GND | INPUT_PULLUP. One quick touch runs the test cycle. If no pushbutton, skip it — do not leave a loose wire on GPIO 19 (a floating/shorted GPIO 19 makes the test run by itself; seen 9 Dec 2026). |

**Pins UNAVAILABLE on the user's Signal Controller board:**
- **GPIO 16 and GPIO 17 do not exist on this board.** The user stated this on 30 Nov 2026 ("esp 32 does not have gpio 16,17", T:30 Nov 20:13) and again on 9 Dec 2026 when wiring I3. That is why I3 R/Y moved off them. **Do not assign GPIO 16 or 17 on the Signal Controller for any purpose.**
- **GPIO 4 is taken by M2 CS.** It is not a free pin. Do not assign it to a traffic light, a button, or anything else on the Signal Controller.
- **GPIO 34, 35, 36, 39 are input-only** on ESP32 (cannot drive an LED) — not stated in the transcript; standard ESP32 hardware fact, included here so nobody assigns them as outputs.
- **GPIO 6–11 are connected to flash** — not usable. Same note as above.

**Important distinction — GPIO 16/17 on the AMBULANCE board:** the ambulance ESP32 **does** have GPIO 16/17 (labelled RX2/TX2), and its GPS is wired to them and works (GPS fix, 5 satellites, 1 Dec 2026; §3). The two boards are different. GPIO 16/17 being absent is a property of the **Signal Controller board only**, not of all the user's ESP32s. Do not generalise it.

**Lights per state** (bench-test rule, user-specified 19 Nov 2026; `F:.../signal_controller_direct_spi_parallel.ino:52-55`): NORMAL green, MONITOR green, PREPARE yellow, ACTIVE red, RELEASE yellow. One colour at a time per junction.
**Self-test at boot:** each junction R → Y → G, 300 ms each, then all NORMAL (parallel sketch lines 349-357).
**Test button cycle:** PREPARE 1 s → ACTIVE 15 s → RELEASE 8 s → NORMAL (parallel sketch lines 77-79; lengthened from 6 s / 2.5 s on 1 Dec 18:42, T:1 Dec 18:42).

---

## 3. Ambulance unit — complete GPIO pin map

Board: ESP32 Dev Module (one board, separate from the Signal Controller). Serial Monitor 115200. Source: `F:.../AWARE_Emergency_Vehicle_Complete/ambulance_unit.ino` header (lines 1-50) and pin constants (lines 56-71), cross-checked against T:19 Nov 19:58, T:30 Nov 18:05, T:30 Nov 18:21, T:1 Dec 18:50.

| Function | Pin | Notes |
|---|---|---|
| OLED SSD1306 SDA | GPIO 21 | Address 0x3C, VCC 3V3. Labels on the user's module: GND, VDD, SCK, SDA — SCK is the clock pin (same as SCL). |
| OLED SSD1306 SCL (SCK) | GPIO 22 | Shared I2C bus with the MPU6050. |
| MPU6050 IMU SDA | GPIO 21 | Same I2C bus as the OLED, address 0x68. |
| MPU6050 IMU SCL | GPIO 22 | Same I2C bus as the OLED. |
| GPS NEO-6M TX | GPIO 16 (labelled RX2) | ESP32 RX pin. GPS VCC → 3V3, GND → GND. |
| GPS NEO-6M RX | GPIO 17 (labelled TX2) | ESP32 TX pin. |
| Keypad 4×4 rows R1–R4 | GPIO 13, 12, 14, 27 | In that order. |
| Keypad 4×4 cols C1–C4 | GPIO 26, 25, 33, 32 | In that order. |
| Toggle switch (3-pin SPDT) middle pin | GPIO 4 | INPUT_PULLUP. ON = switch closed = GPIO 4 LOW. |
| Toggle switch one side pin | GND | Other side pin left unconnected. If ON feels backwards, move the GND wire to the other side pin (T:30 Nov 18:21). |
| TX LED (onboard) | GPIO 2 | Flashes 40 ms per ESP-NOW send. |
| Pi link | USB cable, Serial 115200, JSON lines | Pi ↔ ESP32. The Pi runs the Decision Engine; the ESP32 is its radio. **The Pi is not procured yet** (see §6), so this link is not live. Without the Pi, the OLED shows "PI LINK LOST" after activation — expected (T:1 Dec 00:06). |

**Activation flow (locked 19 Nov 2026, tested on hardware 30 Nov 2026):** toggle OFF = nothing happens. Toggle ON alone = nothing happens. Toggle ON + correct 4-digit code + `#` = EMERGENCY ACTIVE. Wrong code = no activation; 3 wrong in a row = locked 10 s. Toggle OFF, or 45 s after activation = EMERGENCY ENDED → NORMAL. (T:19 Nov 12:14, T:30 Nov 18:46.)
**Activation PIN:** **0000** (real hardware PIN; changed from test code 1234 on 1 Dec 2026, T:1 Dec 20:08). The file `AWARE_Emergency_Vehicle_Complete/ambulance_unit.ino` has `SECRET_CODE[] = "0000"`. Do not use 1234 on hardware.
**GPS:** NEO-6M. Verified fix 1 Dec 2026 00:07 — 5 satellites, lat 25.75478, lon 82.94921 (Azamgarh), speed 0 (board still). ESP-NOW seq 178, 179, 180 delivered continuously (T:1 Dec 00:07). Speed is in **m/s** (`gps.speed.mps()`), shown as "m/s" on the OLED and Serial Monitor.
**GPS power fault (unresolved, do not present as fixed):** the GPS worked on 1 Dec but showed no light at all on 2 Dec after 30 min outdoors (T:3 Dec 13:58). Suspected cause: a GPS power wire came loose or a breadboard hole went bad. The note was **removed from memory on 7 Dec 2026 on the user's instruction** — it is **not recorded as fixed or verified** (GOAL.md line 32). Do not say it is fixed.
**Breadboard note (T:19 Nov 15:43):** the ESP32 body covers the holes in its own breadboard rows. Take the ESP32 out, lay it beside the board, and use female-to-male jumpers directly onto its pins.

---

## 4. LED matrix wiring and history

**Current (final) wiring — parallel, verified working 1 Dec 2026 17:49:**
- M1: DIN → GPIO 23, CLK → GPIO 18, CS → GPIO 5, VCC → 3V3, GND → GND.
- M2: DIN → GPIO 23, CLK → GPIO 18, CS → GPIO 4, VCC → 3V3, GND → GND.
- M1 DOUT is left unconnected. M2 DIN goes straight to GPIO 23 — **NOT** to M1 DOUT.
- Source: `F:.../signal_controller_direct_spi_parallel.ino:41-46` and GOAL.md line 30.

**Why M2 CS is GPIO 4:** the two matrices share DIN and CLK, so they would both latch the same data. Giving M2 its own CS pin (GPIO 4) lets the sketch select each matrix separately, so each gets its own 8 columns and together they make one 16-wide display. With one shared CS they both showed the same picture (a mirror). Source: parallel sketch header lines 5-16; T:1 Dec 17:27, T:1 Dec 17:35.
**Why GPIO 4 must never be used for anything else on the Signal Controller:** it is M2's chip-select. Driving it as a traffic-light pin would corrupt the matrix (this is exactly what happened when the main agent put I3 red on GPIO 4 on 9 Dec 2026 — the matrix froze). The "LED on D4" the user reported on 9 Dec is the second matrix's CS line.

**History — why the chain failed (transcript, 1 Dec 2026):**
1. **Chained wiring tried first** (30 Nov–1 Dec): M2 DIN ← M1 DOUT, CLK/CS/VCC/GND shared. M2 lit briefly at boot then went dark; re-seating wires changed nothing. The user diagnosed it correctly: "the dout and din connections are the main reason for the failure of chain" (T:1 Dec 17:35). The DOUT→DIN link corrupted the data — the right matrix showed all 64 LEDs on or random patterns while the left one scrolled cleanly.
2. **Matrix dark at first (1 Dec 11:42):** the MD_Parola sketch started `matrixMode` at 0 ("AWARE"), so it thought AWARE was already drawn and never drew it. Fixed by starting the variable at 255.
3. **Traffic modules went dull when both matrices lit (1 Dec 12:53):** intensity was 8; two matrices at 8 drew so much current the 5 V line sagged. Fixed by setting intensity to **3** (final value — "Do not raise this number", parallel sketch line 132).
4. **Different behaviour on every EN press (1 Dec 13:11):** the matrix was set up before the WiFi radio started; the radio startup current spike dipped the voltage and wiped the matrix chips' setup. Fixed by starting the radio first, waiting 500 ms for the rail to settle, and setting up the matrix last (parallel sketch lines 372-385).
5. **Intermittent bit errors, step 3 breaking, M2 always breaking (1 Dec 15:30–15:49):** the ESP32 sends 3.3 V signals, but the chips were powered at 5 V and need at least 3.5 V to reliably read a "1". Single-bit patterns failed most. Fixed by powering the matrices from **3V3** instead of 5V (final 1 Dec 2026; parallel sketch line 43, direct_spi header). On 3V3 all cycles ran completely, with only a rare flickering pixel.
6. **M2 sleeping after 2–3 AWARE cycles (1 Dec 18:06):** M2's chip lost its settings while running. Fixed by re-initialising both chips every 2 s (`REINIT_MS = 2000`).
7. **Direct SPI at 100 kHz** replaced the MD_Parola library for the final version (parallel sketch line 119). No matrix library is needed.

**Matrix behaviour (final):** AWARE normally, scrolling AMBULANCE PASSING while any junction is ACTIVE, CLEAR after a release. All three messages scroll (each is wider than the 16-column display). Button test: AMBULANCE PASSING 15 s, CLEAR 8 s (lengthened 1 Dec 18:42).

---

## 5. I3 traffic module — status

- **Status: unwired.** Only 2 of 3 traffic modules were wired on 30 Nov 2026 because of an **M–F jumper-wire shortage** (T:1 Dec 01:01; GOAL.md line 34). I3 stays unwired until more jumper wires are obtained.
- **What it needs:** 4 male-to-female jumper wires — GND, G, Y, R. (The modules have 4 pins; the ESP32 sits beside the breadboard, so female ends go onto the ESP32 pins and male ends into the breadboard — see §3 breadboard note.)
- **Corrected pins (9 Dec 2026):** I3 R → **GPIO 22**, I3 Y → **GPIO 21**, I3 G → **GPIO 13** (unchanged). Original pins were R 16, Y 17 (T:19 Nov 15:12); moved because the Signal Controller board has no GPIO 16/17. **GPIO 4 was briefly assigned to I3 R on 9 Dec and corrected the same day** — it is M2 CS (§4), never use it for I3.
- **Code already drives all 3 modules.** The pin arrays in the working sketch cover I1/I2/I3 (`R_PIN[3]`, `Y_PIN[3]`, `G_PIN[3]`), the boot self-test cycles R→Y→G on all three, and the state machine applies states to all three. No code change beyond the two pin values is needed.
- **File to upload for I3:** `signal_controller_direct_spi_parallel_I3FIXED.ino` (in `AWARE_Signal_Controller_Complete/` and `~/workspace/your_files/`). Verified by diff 10 Dec 2026 — only the I3 pin values differ from the working sketch.
- **Test after wiring:** power on; the boot self-test should light I3 red, then yellow, then green, then settle on green (NORMAL). Or touch GPIO 19 to GND once — I1 runs PREPARE 1 s → ACTIVE 15 s → RELEASE 8 s → NORMAL.
- **Status after 9 Dec 2026:** the pin-corrected sketch was uploaded on 9 Dec evening; I3 was still not working and the LED matrix was stuck at that point. **Fault unresolved as of 9 Dec 2026, 18:39 UTC** (parent session record — not in the transcript, which ends 4 Dec). Do not claim it is fixed. The next step is the isolation test in the parent session: unplug I3, check whether I1/I2 and the matrix recover, and read the Serial Monitor boot output.

---

## 6. Locked config numbers

Source: standing rule 19 Nov 2026 (T:19 Nov 14:38; GOAL.md line 47) and the simulator config / decision-engine test log. **Every configuration given must be FINAL — no changes after the first try.** If a part does not work, check wiring/power first; do not change the configuration.

| Setting | Value |
|---|---|
| Thresholds (ETA) | MONITOR ≤60 s, PREPARE ≤30 s, ACTIVE ≤12 s |
| Passage boundary | ±25 m (entry + exit) |
| Passage confirmation | 3 consecutive updates, correct direction |
| ACTIVE timeout | 45 s → NORMAL |
| Stale data | >5 s → NORMAL (safe fallback) |
| Wrong-code lockout | 3 wrong codes → locked 10 s |
| Activation PIN (hardware) | 0000 |
| Test code (Pi engine test mode only) | 1234 — see §1 |
| Serial Monitor | 115200 |
| Route length | 1,400 m; junctions I1 400 m, I2 800 m, I3 1,200 m |
| Ambulance cruise speed (simulator) | 10 m/s |
| Verified passages (simulator) | I1 45 s, I2 85 s, I3 125 s |
| ESP-NOW beacon interval | 500 ms |
| Alert range | 250 m (simulator config `alert_range_m`) |
| Traffic module | 3-in-1, 4 pins (GND, G, Y, R), no VCC, ACTIVE_HIGH = true |
| OLED | SSD1306, SDA 21 / SCL 22, address 0x3C, VCC 3V3 |
| Decision Engine test | 4/4 PASS, unsafe transitions = 0 (19 Nov 2026) |
| Stale fallback fired (test log) | t = 31 s; timeout fallback t = 74 s |

**Architecture (locked 19 Nov 2026, no-RSU):** laptop = Decision Engine (later moved: Pi on the ambulance, decided 21 Nov 2026, T:21 Nov 15:05). 1 ESP32 = Signal Controller. Ambulance 1 ESP32 + GPS + IMU. Vehicles V1/V2/V3 3 ESP32 + 3 OLEDs. **5 ESP32s total. No Pi Zero 2 W, no Pi Camera, no RSU box.**
**Communication (corrected 8 Dec 2026):** vehicles take their ESP-NOW advisories **directly from the ambulance**, same as the Signal Controller takes its decisions. The Signal Controller does **not** relay to the vehicles.
**Pi status:** Raspberry Pi Zero 2 W **not procured**. Sold out at ThinkRobotics, Robu, Robocraze (verified 2 Dec 2026). Still needs a microSD card + its own 5 V power. No purchase without the user's say-so (GOAL.md line 35). On 9 Dec 2026 the ESP32-S3-N16R8 was proposed as the alternate Decision Engine host — feasible, but the Python Decision Engine would have to be rewritten in C/C++ and the Random Forest cannot run on it. **No switch decision yet.**
**Hardware purchased 18 Nov 2026:** invoice 010, ₹6,926.60 incl. GST. 5× ESP32, 1× ESP32-S3 CAM (optional only), 1× GPS, 9× traffic light modules (3 used, 6 spare), 4× breadboards, 4× OLED (3 used, 1 spare), 2× LED matrix (both used now), 1× MPU6050, 5× cables, 80 jumper wires, 1× battery pack. Keypad + toggle in hand, test PASSED on hardware 30 Nov 2026.

---

## 7. Contradictions between the transcript and the current files

1. **Ambulance sketch — PIN and speed.** The transcript says the PIN was changed 1234→0000 on 1 Dec 2026 (T:1 Dec 20:08) and the speed changed km/h→m/s on 2 Dec 2026 (T:2 Dec 15:51). The file `AWARE_Ambulance_and_Junction_Complete/ambulance_unit/ambulance_unit.ino` **still has PIN 1234 and km/h**. The updated file is a different copy: `AWARE_Emergency_Vehicle_Complete/ambulance_unit.ino` (PIN 0000, m/s). **Evidence favours the `AWARE_Emergency_Vehicle_Complete` copy as current** — it matches the transcript's final state, and its README is the ambulance package. The `AWARE_Ambulance_and_Junction_Complete` copy is stale. This is the same class of mistake as the Signal Controller one: two similarly-named folders holding different versions.
2. **Pi Decision Engine test code.** Both `decision_engine_pi.py` copies still have `TEST_CODE = "1234"` (line 102). The transcript never says this was changed to 0000 — only the **hardware** PIN was changed. **No contradiction:** the engine's test code and the hardware PIN are different things. Do not "fix" the engine's test code to 0000 on the assumption that it should match.
3. **Signal Controller READMEs do not describe the working sketch.** Both `AWARE_Ambulance_and_Junction_Complete/signal_controller/README.md` and `AWARE_Signal_Controller_Complete/README.md` say: matrix VCC → **5V**, **1** matrix, CS → GPIO 5 only. The working parallel sketch uses **2** matrices, VCC → **3V3**, M2 CS → GPIO 4. In addition, the two READMEs now **disagree with each other** on I3: the Junction_Complete README was edited 9 Dec to R 22 / Y 21, while the Signal_Controller_Complete README still says R 16 / Y 17. **Evidence favours the parallel sketch and GOAL.md line 30** (2 matrices, 3V3, M2 CS 4). The READMEs are stale and must not be used as the wiring authority for the matrix.
4. **GOAL.md line 30 names the wrong file.** It says the Signal Controller is "`signal_controller.ino` + README". The working sketch is actually `signal_controller_direct_spi_parallel.ino` in `AWARE_Signal_Controller_Complete/`. The line's *wiring* facts (parallel, M1 CS 5, M2 CS 4, DIN 23, CLK 18, VCC 3V3) are correct and match the parallel sketch; only the filename is wrong.
5. **Wokwi projects are not the AWARE hardware.** The transcript's Wokwi review (T:21 Nov 13:31) records that the Wokwi vehicle project uses toggle GPIO 15 (not 4), PIN 1821 (not 1234/0000), lockout 60 s (not 10 s), no 45 s timeout, and no GPS part; the Wokwi junction project uses corridor R13/Y12/G14 and cross R27/G26, separate LEDs with resistors (not 3-in-1 modules), no MONITOR state, no passage verification, no laptop Decision Engine, and a matrix that never shows AWARE/CLEAR. **Do not use any Wokwi pin or value for the real hardware.**
6. **Beacon-count retest (GOAL.md line 33).** It says the 5-second count code "exists only in the latest junction sketch" and the retest "needs that upload first". The beacon counter **is** in the parallel sketch on disk (lines 439-446) and therefore also in the I3FIXED copy. The open item is the **retest itself** (upload + run + observe the count climbing), not the code. As of 9 Dec 2026 the retest had not been completed.
7. **Traffic module VCC.** Early transcript messages (19 Nov) describe the modules as having 5 pins (VCC, GND, R, Y, G). The user then reported on 19 Nov 15:58 that his modules have **only 4 ports: GND, G, Y, R** — no VCC. **The 4-pin version is correct for the purchased modules** (confirmed by the working sketches and the 1 Dec wiring). Do not wire a VCC to the traffic modules.
8. **GPIO 16/17.** The transcript shows GPIO 16/17 **working** on the ambulance board (GPS, fix on 1 Dec) and **absent** on the Signal Controller board (user, 9 Dec). These are not contradictory — they are two different boards. Any statement that "the ESP32 has no GPIO 16/17" without saying *which board* is wrong.

---

## 8. Do not — list for the main agent

**Files never to give as the working sketch:**
- Never give `AWARE_Ambulance_and_Junction_Complete/signal_controller/signal_controller.ino` as the Signal Controller sketch. It is the old MD_Parola 1-matrix version. The working one is `AWARE_Signal_Controller_Complete/signal_controller_direct_spi_parallel.ino` (or its I3FIXED copy).
- Never give `AWARE_Ambulance_and_Junction_Complete/ambulance_unit/ambulance_unit.ino` as the ambulance sketch. It still has PIN 1234 and km/h. The current one is `AWARE_Emergency_Vehicle_Complete/ambulance_unit.ino` (PIN 0000, m/s).
- Never give any Wokwi project code as hardware code.
- Never give a matrix test sketch (`matrix_test*.ino`, `matrix_only_test*.ino`, `matrix_direct_spi_test*.ino`) as the controller.
- Never give `AWARE_ESP32S3_Setup/ambulance_unit_s3.ino` as a working sketch — it was stopped before completion.

**Pins never to assign:**
- Never assign **GPIO 4** to anything on the Signal Controller — it is M2's matrix CS.
- Never assign **GPIO 16 or 17** on the Signal Controller — that board does not have them. (They are fine on the ambulance board, for the GPS only.)
- Never assign **GPIO 34, 35, 36, 39** as outputs (input-only), or **GPIO 6–11** (flash).
- Never wire a traffic module **VCC** — the modules have no VCC pin.
- Never power the matrices from **5V** — use 3V3. Never chain M2 DIN to M1 DOUT.

**Facts never to state without re-checking the file:**
- Never state a pin without opening the sketch and the README and checking both — and checking whether the board in question is the ambulance board or the Signal Controller board.
- Never state the PIN as 1234 for hardware — it is 0000. (The Pi engine's test code 1234 is a different thing.)
- Never state the speed unit without checking the file — the current ambulance sketch uses m/s.
- Never state that the Signal Controller sketch is `signal_controller.ino` — check the folder name first; there are two folders with that filename holding different code.
- Never state that the READMEs are current — both signal-controller READMEs are stale on the matrix wiring, and they disagree with each other on I3.
- Never state that the GPS power fault is fixed — it is not recorded as fixed.
- Never state that the Random Forest is implemented — it is planned (Chunk 2), not built, and has no measured accuracy.
- Never state that the vehicle units are built — no vehicle sketch exists on disk.

**Before giving any AWARE file, pin, or wiring instruction:** open the actual file, read the pin constants, and check this fact sheet. Summaries and memory are not a substitute — that is how the wrong sketch and the GPIO 4 mistake happened.
