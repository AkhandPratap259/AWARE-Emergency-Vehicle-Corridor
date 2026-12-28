# AWARE — Code Index: every code file, worked or not

Every code file used in the project is kept in this repository — including
failed, wrong, and superseded versions — because the failures are part of
the engineering record. This index marks each file clearly:

- ✅ **WORKED** — proven on hardware / in test, evidence cited
- ⚠️ **WORKED WITH ISSUE** — ran, but with a described problem
- ❌ **DID NOT WORK / WRONG** — failed or was the wrong file; do not use
- 🔄 **SUPERSEDED** — worked, replaced by a later version
- ⏳ **NOT YET TESTED** — built, hardware test still pending
- 📝 **DRAFT / UNVERIFIED** — half-finished, or no hardware result recorded

Statuses come only from project records (engineering journal, hardware fact
sheet, memory notes). Where no result was recorded, the file is marked
unverified — never assumed working. Code files themselves are verbatim
copies, unmodified; status lives here, not in the code.

**Totals: 48 code files — ✅ 19 · ⚠️ 9 · ❌ 7 · 🔄 2 · ⏳ 1 · 📝 10**

---

## Simulator (19 Nov 2026, `simulator/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `simulator/simulator.py` | Simulator | 19 Nov, Chunk 1 | ✅ WORKED | Run-verified: passage I1 45 s, I2 85 s, I3 125 s; V3 never alerted |
| `simulator/decision_engine.py` | Decision Engine (Python) | 19 Nov | ✅ WORKED | Scenario tests 4/4 PASS, unsafe transitions 0; stale fallback t=31 s, timeout t=74 s |
| `simulator/AWARE_Simulator_Visual_Demo.html` | Visual demo | Nov | 📝 UNVERIFIED | Presentation aid; no test result recorded |
| `simulator/AWARE_Simulator_for_PPT.html` | Visual demo | Nov–Dec | 📝 UNVERIFIED | Presentation aid; no test result recorded |

## Half-day bench build (19 Nov 2026, `firmware/tests/halfday-build-19nov/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `bench_test.ino` (in `firmware/tests/`) | Bench (OLED + 1 traffic module) | 19 Nov | 📝 UNVERIFIED | No per-file hardware result recorded |
| `keypad_toggle_test.ino` | Ambulance activation | 19 Nov | 📝 UNVERIFIED | Keypad+toggle behaviour later proven 30 Nov in the full unit; this file's own result unrecorded |
| `oled_test.ino` | OLED | 19 Nov | 📝 UNVERIFIED | No per-file result recorded |
| `traffic_single_test.ino` | 1 traffic module | 19 Nov | 📝 UNVERIFIED | No per-file result recorded |
| `traffic_3junction_test.ino` | 3 traffic modules | 19 Nov | 📝 UNVERIFIED | I3 could not be wired 30 Nov (jumper shortage); file result unrecorded |
| `decision_engine.py` (19 Nov snapshot) | Decision Engine | 19 Nov | 🔄 SUPERSEDED | Snapshot still carries test code 1234; replaced by `simulator/decision_engine.py` |

## Early ambulance + Pi Decision Engine (21 Nov – 1 Dec 2026, `firmware/ambulance-early-pi/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `AWARE_Emergency_Vehicle_Complete/ambulance_unit.ino` | Ambulance (old ESP32) | 21 Nov | 🔄 SUPERSEDED | ✅ Proven 30 Nov–1 Dec: ESP-NOW seq 178–180, real GPS fix (5 sats), PIN 0000, speed m/s. Replaced 10 Dec by ESP32-S3 |
| `AWARE_Emergency_Vehicle_Complete/decision_engine_pi.py` | Decision Engine (Pi) | 21 Nov | ⚠️ WORKED WITH ISSUE | Logic tested 4/4 PASS, but **never ran live** — the Pi was never procured; OLED showed "PI LINK LOST" |
| `AWARE_Ambulance_and_Junction_Complete/ambulance_unit.ino` | Ambulance (stale copy) | Nov | ❌ WRONG — DO NOT USE | Stale duplicate: PIN still 1234, speed still km/h. Two similarly-named folders caused real confusion |
| `AWARE_Ambulance_and_Junction_Complete/decision_engine_pi.py` | Decision Engine (Pi, older copy) | Nov | ⚠️ WORKED WITH ISSUE | Older copy of the Pi engine; same never-live limitation |

## Signal Controller — matrix debugging era (30 Nov – 1 Dec 2026, `firmware/signal-controller/AWARE_Signal_Controller_Complete/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `matrix_test.ino` | 1 LED matrix | 1 Dec debugging | ⚠️ WORKED WITH ISSUE | Test tool only; matrix dark at boot (matrixMode started 0), 5 V power later proven wrong |
| `matrix_only_test.ino` | 2 chained matrices | 1 Dec | ❌ DID NOT WORK | Phases A/B (setRow) worked, stopped in phase C (setPoint); daisy chain itself was the fault |
| `matrix_only_test_v2.ino` | 2 chained matrices | 1 Dec | 📝 UNVERIFIED | setRow-only rewrite; no recorded full-run result; chain approach abandoned |
| `matrix_direct_spi_test.ino` | 2 matrices, raw SPI | 1 Dec | ⚠️ WORKED WITH ISSUE | Proved library wasn't the root cause; chain still broke M2 |
| `matrix_direct_spi_test_v2.ino` | 2 matrices, raw SPI | 1 Dec | ⚠️ WORKED WITH ISSUE | One clean cycle after restart, then broke — chips losing settings |
| `matrix_direct_spi_test_v3.ino` | 2 matrices, raw SPI | 1 Dec | ⚠️ WORKED WITH ISSUE | 100 kHz clock helped; final fix was parallel wiring + 3V3 + re-init, in the controller sketch |
| `signal_controller.ino` | Signal Controller | 30 Nov | ❌ DID NOT WORK | MD_Parola, 2 matrices **chained** (M2 DIN ← M1 DOUT) — the known failure. Do not use |
| `signal_controller_1matrix.ino` | Signal Controller | 30 Nov | ❌ WRONG — DO NOT USE | MD_Parola, 1 matrix only; lacks every 1 Dec fix |
| `signal_controller_direct_spi.ino` | Signal Controller | 1 Dec | ❌ DID NOT WORK | Direct SPI but still chained; M2 lit at boot then went dark |
| `signal_controller_direct_spi_parallel.ino` | Signal Controller | 1 Dec | ✅ WORKED | "All good, everything is working perfectly" 1 Dec; parallel CS M1=GPIO 5, M2=GPIO 4, 3V3, intensity 3. Later superseded by I3FIXED, then 4-matrix |
| `signal_controller_direct_spi_parallel_I3FIXED.ino` | Signal Controller | 9–10 Dec | ✅ WORKED | I3 R→GPIO 22, Y→GPIO 21 (board has no GPIO 16/17); I3 + matrices confirmed working 10 Dec. Later superseded by 4-matrix |

## The wrong sketch handed over 9 Dec 2026 (`firmware/signal-controller/wrong-md-parola-9dec/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `signal_controller.ino` | Signal Controller | given 9 Dec | ❌ DID NOT WORK — BROKE THE BOARD | Old 1-matrix MD_Parola sketch handed over by mistake: I3 dead, I1/I2 stopped, matrix stuck, test auto-running. Kept as record; never upload |
| `signal_controller_ORIGINAL.ino` | Signal Controller | pre-9 Dec | ❌ WRONG — DO NOT USE | Same MD_Parola sketch before I3 pin correction (I3 on GPIO 16/17, which the board lacks) |

## Signal Controller — 4 matrices (18–20 Dec 2026)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `AWARE_Signal_Controller_M3/AWARE_Signal_Controller_M3.ino` | Signal Controller, 3 matrices | 18 Dec | ⚠️ WORKED WITH ISSUE | Built and wired (M3 CS GPIO 19); isolated on-junction success never explicitly reported before moving to M4 — unverified as a standalone step |
| `AWARE_Signal_Controller_M4/AWARE_Signal_Controller_M4.ino` | Signal Controller, 4 matrices | 18 Dec | ⚠️ WORKED WITH ISSUE | All 4 lit, but physical order was M2-M1-M3-M4 (swapped by mistake) and text tilted 90° clockwise |
| `AWARE_Signal_Controller_M4_FIXED/AWARE_Signal_Controller_M4_FIXED.ino` | Signal Controller, 4 matrices | 19–20 Dec | ✅ WORKED — CURRENT | CS order {4,5,19,15} + software pre-rotation; "all 4 are working normally" 20 Dec. This is the running junction sketch |

## Ambulance on ESP32-S3 — rebuild steps (9–20 Dec 2026, `firmware/ambulance/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `AWARE_ESP32S3_Setup/ambulance_unit_s3.ino` | Ambulance S3 | 9 Dec | 📝 DRAFT / UNVERIFIED | Started 9 Dec, stopped before completion; superseded by step-by-step rebuild. Do not upload |
| `AWARE_S3_Board_Test/AWARE_S3_Board_Test.ino` | S3 board | 12 Dec | ✅ WORKED | Upload via USB-UART, IO2 LED blinking, ESP32-S3 rev v0.2, 8 MB PSRAM |
| `AWARE_S3_Peripheral_Test/AWARE_S3_Peripheral_Test.ino` | S3 peripherals | 12 Dec | 📝 UNVERIFIED | All-peripherals-at-once test; replaced by one-at-a-time rebuild after contact failures; own result unrecorded |
| `AWARE_OLED_Test/AWARE_OLED_Test.ino` | Step 1: OLED | 13 Dec ~00:35 | ✅ WORKED | Passed after securing wires (friction contacts were the fault) |
| `AWARE_OLED_MPU_Test/AWARE_OLED_MPU_Test.ino` | Step 2: OLED + MPU6050 | 13 Dec ~00:56 | ✅ WORKED | Both OK to count 324, tilt detected, no loss |
| `AWARE_OLED_MPU_Toggle_Test/AWARE_OLED_MPU_Toggle_Test.ino` | Step 3: + toggle | 13 Dec ~01:09 | ✅ WORKED | Toggle on GPIO 1 flips cleanly (GPIO 4 hole made no contact) |
| `AWARE_OLED_MPU_Toggle_Keypad_Test/…ino` | Step 4: + keypad | 13 Dec ~02:06 | ✅ WORKED | All 16 keys after reseating two row wires; test PIN 1111 |
| `AWARE_OLED_MPU_Toggle_Keypad_GPS_Test/…ino` | Step 5: + GPS | 13 Dec ~02:38 | ✅ WORKED | GPS data ~162 chars/s after twist-joining power wires (crowded-hole contact fault) |
| `AWARE_S3_ESPNOW_Test/AWARE_S3_ESPNOW_Test.ino` | Step 6: ESP-NOW | 13 Dec ~02:56 | ✅ WORKED | Junction I1 cycled G/Y/R with matrices from S3 decisions |
| `AWARE_S3_Decision_Engine_Sim/AWARE_S3_Decision_Engine_Sim.ino` | Step 7: simulated engine | 13 Dec ~03:04 | ✅ WORKED | Decision Engine simulated run working completely on S3 |
| `AWARE_S3_GPS_Outdoor_Readout/AWARE_S3_GPS_Outdoor_Readout.ino` | GPS outdoor test | 14 Dec | ✅ WORKED | Cold fix ~6 min, 8 sats, HDOP 1.2, walking 3.2–4.5 km/h; fix-loss segment became safety-gate evidence |
| `AWARE_S3_Decision_Engine_GPS/AWARE_S3_Decision_Engine_GPS.ino` | Step 8: real-GPS engine | 14 Dec | ✅ WORKED | All 3 junctions worked successfully outdoors — Phase 4 complete |
| `AWARE_S3_Indoor_Demo/AWARE_S3_Indoor_Demo.ino` | Indoor demo | 20 Dec | ✅ WORKED — CURRENT | Separate sketch, proven GPS sketch untouched; full 140 s corridor run indoors |
| `AWARE_S3_Decision_Engine_GPS_BEARING/…ino` | Bearing guidance | 20 Dec | ⏳ NOT YET TESTED | Built (display-only copy); daylight walk test pending — it got dark |

## Vehicle units (20 Dec 2026, `firmware/vehicles/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `AWARE_Vehicle_Unit/AWARE_Vehicle_Unit.ino` | Vehicle V1 | 20 Dec | ✅ WORKED — CURRENT | Alert at I1 PREPARE (~t=10), cleared after I1 passage, silent for I2/I3 |
| `AWARE_Vehicle_V2/AWARE_Vehicle_V2.ino` | Vehicle V2 | 20 Dec | ⚠️ WORKED WITH ISSUE → FIXED | Alert logic correct, but OLED bottom line hardcoded "I1"; fixed to own junction, re-uploaded, "working properly" |
| `AWARE_Vehicle_V3/AWARE_Vehicle_V3.ino` | Vehicle V3 | 20 Dec | ✅ WORKED — CURRENT | NO ALERT throughout full run while receiving packets — never-alert proof passed |

## Bench tests (`firmware/tests/`)

| File | Unit | Date/step | Status | Evidence / note |
|---|---|---|---|---|
| `AWARE_Matrix_Test/AWARE_Matrix_Test.ino` | Single matrix bench test | 18 Dec | ✅ WORKED | Both new matrices proven working individually on spare ESP32 before junction wiring |

---

## Currently running code (the five live units)

Ambulance indoor demo · Signal Controller M4_FIXED · Vehicle V1 · V2 · V3 —
all ✅ above. Everything else is history, kept deliberately.
