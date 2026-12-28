# AWARE — Engineering Journal

**Project:** AWARE — AI-Based Adaptive Emergency Vehicle Corridor Management System using IoT and V2X
**Author:** Akhand Pratap
**Guide:** Dr. Tauseef Ahmad
**Period covered:** 14 November – 27 December 2026

This journal is chronological and deliberately honest: failed attempts, wrong instructions, and unverified items are recorded alongside the milestones, because most of the working design was earned by debugging. Anything not confirmed on hardware or in a checked record is marked **unverified**.

Final architecture reached in this period: one ambulance unit (ESP32-S3 with GPS + IMU, running the Decision Engine), one Signal Controller ESP32 driving 3 traffic-light modules and 4 LED matrices, and 3 vehicle ESP32s with OLEDs. All inter-unit links are ESP-NOW, direct from the ambulance. There is no roadside unit (RSU), no Raspberry Pi, and no Pi Camera.

---

## 14 Nov 2026 — Feasibility assessment

- **Attempted:** Assess the synopsis design (ambulance unit, Raspberry Pi Zero 2 W roadside unit with Pi Camera, 3 junctions, 3 vehicle units) for final-year feasibility and difficulty.
- **Result:** Feasible as a lab prototype, above-average difficulty (assessed 7.5/10 feasibility, 7.5/10 hardship). The honest core of the synopsis — AI proposes an ETA, a deterministic rule-based engine decides the signals, zero unsafe transitions allowed — was judged sound.
- **What failed:** The Pi Zero 2 W was already out of stock at every checked seller (ThinkRobotics, Robu, Robocraze, as of 12–13 Nov). Without it, the whole roadside unit stalled. This was the single biggest blocker, and it was a supply problem, not a technical one.
- **Fix or change:** Re-scoping began: the roadside-unit function would have to move onto hardware that could actually be bought. Guide approval would be needed because the approved synopsis says "roadside unit" in §9.6 and §13.1.

## 16–17 Nov 2026 — Equipment list and roadmap (later superseded)

- **Attempted:** Finalise the equipment list and a six-chunk roadmap (simulator → AI ETA → hardware/ESP-NOW → Decision Engine + safety gate → integration/evaluation → report/demo/viva).
- **Result:** Documents produced; the chunk plan and its critical path (1 → 4 → 5, with 2 and 3 in parallel) survived.
- **What failed:** The equipment list PDF, roadmap PDF, and detailed project description all still showed the Pi-based RSU design. They became stale within days and must not be treated as current.
- **Fix or change:** Superseded by the no-RSU lock on 19 Nov (below). Stale documents were flagged rather than quietly reused.

## 18 Nov 2026 — Hardware purchase

- **Attempted:** Buy the full hardware set in one order.
- **Result:** Purchased for **₹6,926.60 including GST** (invoice 010): 5× ESP32 dev kits, 1× ESP32-S3 CAM board (bought as optional only — it later saved the project), 1× GPS module, 9× traffic-light modules (3 used, 6 spare), 4× breadboards, 4× OLEDs (3 used, 1 spare), 2× 8×8 LED matrices, 1× MPU6050 IMU, 5× cables, 80 jumper wires, 1× battery pack. Keypad and toggle switch also in hand.
- **What failed:** No Pi Zero 2 W, no Pi Camera, and no microSD card could be bought. Only one battery pack was bought, so other units would need laptop USB or phone chargers.
- **Fix or change:** Proceed with ESP32-only hardware; keep the Pi question open rather than blocking the build.

## 19 Nov 2026 — Simulator and Decision Engine tests

- **Attempted:** Build the Chunk 1 simulator core and the Decision Engine against locked defaults: 1,400 m route, junctions I1/I2/I3 at 400/800/1,200 m, ETA thresholds MONITOR ≤60 s, PREPARE ≤30 s, ACTIVE ≤12 s, passage boundary ±25 m with 3 consecutive confirming updates, 45 s ACTIVE timeout, stale data >5 s → NORMAL, ambulance cruise 10 m/s.
- **Result:** Simulator run-verified: passage confirmed I1 at 45 s, I2 at 85 s, I3 at 125 s; vehicle V3 (separate road) correctly never alerted. Decision Engine scenario tests **4/4 PASS, unsafe transitions = 0**, including the ambulance-stops timeout fallback (t = 74 s) and the comms-gap stale fallback (t = 31 s).
- **What failed:** Nothing in the tests — but the thresholds and boundary numbers were draft defaults, none of them taken from the synopsis. That distinction matters for the viva.
- **Fix or change:** Standing rule set the same day: every configuration given must be FINAL, one definitive value per setting; if a part does not work, check wiring/power first, do not change the configuration. (This rule was later broken by wrong pin assignments — see 9 and 12 Dec.)

## 19 Nov 2026 — No-RSU design locked

- **Attempted:** Decide the architecture given the unavailable Pi.
- **Result:** **No-RSU design locked:** no Pi Zero 2 W, no Pi Camera, no RSU box. Laptop initially held the Decision Engine; 1 ESP32 as Signal Controller; ambulance 1 ESP32 + GPS + IMU; vehicles V1/V2/V3 as 3 ESP32s + 3 OLEDs; 5 ESP32s total. Emergency-only rule confirmed: corridor transitions happen only after authenticated emergency activation (toggle ON + correct 4-digit code); before that all junctions stay NORMAL.
- **What failed:** The synopsis still describes a roadside unit, so the change needs guide confirmation — **still outstanding / unverified** as formally approved. For presentations the honest line is: "roadside-unit function is implemented as laptop + signal controller, Pi not procured."
- **Fix or change:** Architecture frozen around buyable hardware; synopsis wording update deferred to guide approval.

## 20 Nov 2026 — Progress presentation

- **Attempted:** Present problem statement, literature review, methodology, results so far (simulator + engine tests), and future work, using the laptop-fixed design as built.
- **Result:** Presentation delivered.
- **What failed:** The outcome of this presentation was never recorded — **unverified**. The deck/report wording ("laptop is the brain") was already about to be superseded by the next day's decision.
- **Fix or change:** None possible retroactively; wording updates queued for the next deck draft.

## 21 Nov 2026 — Decision Engine moves onto the ambulance

- **Attempted:** Decide where the Decision Engine lives long-term. A laptop-fixed engine cannot travel with the ambulance.
- **Result:** Decision: **the Decision Engine stays with the ambulance.** At this stage the plan was a Pi on the ambulance running the Python engine, with the ambulance ESP32 as its ESP-NOW radio. The ambulance unit sketch was built the same day.
- **What failed:** This reintroduced dependence on the unobtainable Pi — now as the ambulance computer instead of the roadside unit. The ESP32 alone was assumed unable to run the engine/Random Forest.
- **Fix or change:** The assumption was revisited on 9–10 Dec, when the ESP32-S3 replaced both the Pi and the old ambulance ESP32 (below).

## 30 Nov 2026 — Junction unit verified; keypad + toggle pass; I3 left unwired

- **Attempted:** Wire and verify the Signal Controller (junction unit) and the ambulance activation hardware.
- **Result:** Junction unit complete and hardware-verified. Keypad + toggle test **passed on real hardware**: toggle ON alone does nothing, toggle ON + correct code + `#` activates, 3 wrong codes lock entry for 10 s, toggle OFF or 45 s timeout ends the emergency. A correction was recorded: the toggle in hand is 3-pin SPDT, not 2-pin SPST (middle pin to GPIO, one side pin to GND, other side unconnected).
- **What failed:** Only 2 of 3 traffic modules could be wired — a male-to-female jumper-wire shortage left I3 unwired. Separately, Akhand Pratap stated the Signal Controller board **has no GPIO 16/17**, which the I3 wiring plan still assumed. That fact was noted but not acted on until 9 Dec.
- **Fix or change:** I3 deferred until more jumper wires; pin plan correction deferred — a mistake that cost time later.

## 1 Dec 2026 — Ambulance unit verified on hardware

- **Attempted:** Run the ambulance unit end-to-end: GPS, IMU, OLED, ESP-NOW broadcast.
- **Result:** **Verified on real hardware:** ESP-NOW sequence numbers 178–180 delivered continuously, real GPS fix in Azamgarh (lat 25.75478, lon 82.94921, 5 satellites), speed shown in m/s, authentication ACTIVE. Activation PIN changed from the test code 1234 to **0000** on hardware. Junction integrated test behaved as expected without an engine host: link-live, then STALE after the 45 s timeout, restarting on PIN re-entry.
- **What failed:** Without the Pi/engine host the OLED shows "PI LINK LOST" after activation and the junction receives all-NORMAL decisions — the corridor could not yet move. Full corridor movement still waited for an engine host.
- **Fix or change:** None that day; the engine-host problem was solved by the ESP32-S3 in December's second week.

## 1 Dec 2026 — LED matrix debugging saga

- **Attempted:** Drive two 8×8 LED matrices as one 16-column display (AWARE / AMBULANCE PASSING / CLEAR) from the Signal Controller.
- **Result:** By evening, "all good, everything is working perfectly" — direct-SPI parallel wiring, no matrix library, junction button test passed. Final wiring: M1 CS GPIO 5, M2 CS GPIO 4, shared DIN GPIO 23, shared CLK GPIO 18, **VCC from 3V3**, M1 DOUT unconnected.
- **What failed:** Almost everything, in sequence:
  1. **Daisy-chain fault:** M2 DIN fed from M1 DOUT corrupted the data — the right matrix showed all 64 LEDs on or random patterns while the left scrolled cleanly; M2 lit briefly at boot then went dark. Akhand Pratap diagnosed it correctly: the DOUT→DIN link was the failure.
  2. **Dark matrix at boot:** `matrixMode` started at 0 ("AWARE"), so the sketch believed AWARE was already drawn and never drew it.
  3. **Intensity sag:** at intensity 8, two matrices drew enough current to sag the 5 V line and the traffic modules went dull.
  4. **Radio-start wipe:** setting up the matrix before starting WiFi/ESP-NOW meant the radio startup current spike dipped the rail and wiped the matrix chips' setup — different behaviour on every reset press.
  5. **5 V bit errors:** the ESP32 sends 3.3 V logic, but chips powered at 5 V need ≥3.5 V to reliably read a "1" — intermittent bit errors, worst on single-bit patterns, M2 always breaking first.
  6. **M2 sleeping:** M2's chip lost its settings after 2–3 AWARE cycles while running.
- **Fix or change:** Parallel wiring with a separate CS per matrix (GPIO 4 for M2 — remember this pin); `matrixMode` starts at 255; intensity fixed at **3** ("do not raise this number"); radio started first with a 500 ms settle delay, matrix set up last; matrices powered from **3V3**, not 5 V; both chips re-initialised every 2 s; direct SPI at 100 kHz replaced the MD_Parola library.

## 2–3 Dec 2026 — GPS goes dark; Pi confirmed sold out

- **Attempted:** Re-run the ambulance GPS outdoors; re-check Pi availability.
- **Result:** Pi Zero 2 W confirmed sold out at ThinkRobotics, Robu, and Robocraze (verified 2 Dec). One alternative seller listing was page-data only from a new/unvetted seller — treated with caution, not bought.
- **What failed:** The GPS that fixed on 1 Dec showed **no light at all on 2 Dec after 30 minutes outdoors**. Suspected cause: a GPS power wire loose or a breadboard hole gone bad.
- **Fix or change:** None verified at the time. The fault note was later removed from records on instruction, explicitly **not recorded as fixed**. (The same class of fault — crowded-hole power contact — was finally proven and fixed on 13 Dec.)

## 7–8 Dec 2026 — Deck rebuild; reference mismatch found; advisory path corrected

- **Attempted:** Rebuild the progress deck on the official template; verify literature references; draw workflow/architecture figures.
- **Result:** Clean 20-slide deck delivered (PPT + PDF); figures corrected so the ambulance is the single source fanning out to the Signal Controller (decisions) and V1/V2/V3 (advisories). **Correction locked 8 Dec: vehicles take ESP-NOW advisories directly from the ambulance — the Signal Controller does not relay.**
- **What failed:**
  - **Reference author mismatch:** checking the deck's references [1]–[5] against the real papers showed the author lists do **not** match for [2]–[5]; [1] remains **unverified** at publisher level. The lists were left exactly as the source PDF has them.
  - **PDF vs PPTX divergence:** the LibreOffice-rendered PDF and PowerPoint showed different visuals — table grid came from a table style PowerPoint may not apply, dashed-arrow XML child order was wrong, and font glyphs (Wingdings bullets, arrow characters) vanished on devices without those fonts. A figure also labelled the small IMU board as "ESP32 — Ambulance Unit"; Akhand Pratap caught it.
- **Fix or change:** References flagged to check with the guide before changing — **unverified, do not silently "fix"**. Drawing rule set: PowerPoint-native tools only, explicit cell borders, correct XML order, no font glyphs for arrows/bullets, so PDF and PPTX show the same visual. Figure label corrected to "MPU6050 — IMU".

## 9 Dec 2026 — Presentation; wrong sketch handed over; I3 pin change; Random Forest halted

- **Attempted:** Present (v17 deck, 18 slides, was the deck to present); wire I3 and upload its pin-corrected sketch; align the PIN everywhere (0000 in ambulance sketches and engine files; only the 19 Nov snapshot keeps 1234).
- **Result:** I3 pins corrected on paper: since the Signal Controller board has no GPIO 16/17, **I3 R 16→GPIO 22, I3 Y 17→GPIO 21, I3 G stays GPIO 13**.
- **What failed:**
  - **Wrong MD_Parola sketch:** the old 1-matrix MD_Parola sketch was handed over instead of the working direct-SPI parallel sketch. It broke the board: I3 dead, I1/I2 stopped, matrix stuck, test auto-running (also a loose wire on the GPIO 19 test button can self-trigger the test). It differed in every hard-won fix from 1 Dec — 1 matrix, intensity 8, `matrixMode` starting at 0, matrix set up before the radio, abort on ESP-NOW failure.
  - **GPIO 4 mistake:** I3 red was briefly assigned to GPIO 4 — which is M2's matrix chip-select from the 1 Dec fix. Driving it as a traffic pin corrupted/froze the matrix. Corrected the same day to GPIO 22.
  - Two similarly-named folders holding different sketch versions (stale PIN 1234 / km/h copy vs current PIN 0000 / m/s copy) caused the confusion; READMEs were also stale on matrix wiring.
- **Fix or change:** A verified hardware fact sheet was written (10 Dec) from the full transcript and the actual files, with a "never give this sketch / never assign this pin" list. **Random Forest training halted on 9 Dec** ("do not start now") — the tested engine uses conventional ETA (distance/speed); no Random Forest is running and no measured accuracy exists. It stays planned until restarted (see 27 Dec).

## 10 Dec 2026 — Phase 3 complete; Pi replaced by ESP32-S3; camera removed

- **Attempted:** Beacon retest (Phase 3); decide the engine host once and for all; identify the ESP32-S3 CAM board bought as "optional" on 18 Nov from photos.
- **Result:** **Phase 3 complete:** beacon retest passed at 2/second (BEACON_MS = 500). I3 + matrices confirmed working with the pin-corrected sketch. Board identified as a 40-pin ESP32-S3 CAM board, ESP32-S3-WROOM-1 **N16R8** (16 MB flash + 8 MB octal PSRAM), with OV2640 camera on a flex cable, microSD slot (empty — no card), and two USB-C ports.
- **What failed:** The Raspberry Pi was simply unavailable, and the Python engine/Random Forest cannot run on an ESP32. The plugged-in OV2640 camera owned GPIO 4–13, 15–18 and the SD slot owned GPIO 38/39/40 — most of the pins the ambulance unit needs. Early removal guidance also misdescribed the camera mounting (it is a loose module on a short stiff flex with a red pull-tab, not fixed to the shield); generated removal videos were misleading and stopped.
- **Fix or change:** **ESP32-S3 confirmed as the replacement for both the Pi and the old ambulance ESP32**; Decision Engine to be ported to C/C++ on the S3 (conventional ETA; Random Forest cannot run on it). **OV2640 camera removed from the board on 10 Dec** by its red pull-tab; SD slot stays empty. Both must stay that way before wiring. Deck/script "Pi" references still need updating to ESP32-S3 — outstanding.

## 12 Dec 2026 — S3 board test passes; USB pin mistake; port confusion; friction contacts proven

- **Attempted:** Wire the S3 ambulance unit (OLED, MPU6050, GPS, keypad, toggle) and bring it up step by step.
- **Result:** Board test **passed**: test sketch uploaded via the USB-UART port, onboard LED blinking, chip reported as ESP32-S3 rev v0.2 at 240 MHz with 8 MB PSRAM.
- **What failed:**
  - **GPIO 19/20 native-USB mistake:** the first pin map listed GPIO 19/20 as free and I2C was tried on GPIO 20. GPIO 19/20 are the native USB D−/D+ pins — I2C scans found no devices in either orientation, hardware-confirmed. The board also has **no GPIO 22, 23, 25, 26, 27, 32, 33**, only one GND and one 3V3 header pin, and GPIO 35/36/37 are octal PSRAM (unusable).
  - **USB CDC On Boot + USB-UART/OTG confusion:** with "USB CDC On Boot" Enabled, Serial goes to the native USB-OTG port and the Serial Monitor on the USB-UART port shows nothing; an earlier instruction to enable it was wrong for one-cable use. Left/right port identification was also swapped at first because back-view silkscreen mirrors (front view, antenna top: right beside GND = USB-UART programming/Serial; left beside 5 V = USB-OTG). A wrong-port detour sent work to USB-OTG before correction.
  - **Intermittent contacts:** I2C scans through the breadboard found nothing; the OLED appeared at 0x3C only when direct-wired. Things worked once, then vanished after reset. A failure-causes report ranked **friction contacts** (unsoldered header holes, breadboard spring clips, cheap jumper crimps) as the proven main cause; pull-ups were adequate and brownout unlikely.
  - **No soldering equipment** (confirmed 12 Dec): fixes must be no-solder or third-party.
- **Fix or change:** Revised pin map: OLED/MPU6050 I2C SDA GPIO 21, SCL GPIO 47; **USB CDC On Boot must be DISABLED** for Serial on USB-UART; rebuild one unit at a time (OLED → MPU → toggle → keypad → GPS), direct-wired on a rigid base, reset via Serial Monitor instead of the RST button. Rule reinforced: go step by step, slowly, clarifying each thing — never hand a whole phase to a background task.

## 13 Dec 2026 (overnight) — S3 rebuild, steps 1–7; GPS contact fault fixed

- **Attempted:** Rebuild the ambulance unit on the S3 one verified step at a time.
- **Result:** Step 1 OLED passed (~00:35, after securing wires); step 2 OLED + MPU both OK to count 324, tilt detected, no loss (~00:56); step 3 toggle on GPIO 1 flips cleanly (~01:09); step 4 all 16 keypad keys working after reseating two row wires (~02:06), test-sketch PIN changed to 1111 at Akhand Pratap's request (whether 1111 replaces project PIN 0000 everywhere is **unconfirmed**); step 6 junction I1 cycled green/yellow/red with matrices from S3 ESP-NOW decisions (~02:56); step 7 **Decision Engine simulated run working completely on the S3**, driving the junction (~03:04).
- **What failed:** Step 5 GPS produced zero data — the same symptom as 2 Dec. The fault was not sky view and not the data pins: it was a **crowded-hole power contact** where GPS power wires shared the single 3V3/GND holes. The toggle's original GPIO 4 hole also made no contact during its test (toggle moved to GPIO 1; GPIO 4 was later marked a working pin on Akhand Pratap's instruction, but the proven assembly was not disturbed).
- **Fix or change:** **Twist-joining the GPS power wires into shared 3V3/GND holes** fixed it — GPS characters rising ~162/s on TX→GPIO 18 / RX→GPIO 7, where the GPS stayed permanently. Lesson recorded: friction contacts are the proven main failure cause on this build.

## 14 Dec 2026 — Phase 4 complete: real-GPS run, all 3 junctions

- **Attempted:** Outdoor GPS test, then a real-GPS Decision Engine staged run over a walked route (~127 m leg), junction unit placed outdoors.
- **Result:** GPS outdoor test **passed**: cold-start fix after ~6 min, 8 satellites, HDOP 1.2, position age ~40 ms, walking speed 3.2–4.5 km/h. Junction coordinates captured from the walked route — I1 25.754731, 82.949409; I2 25.754701, 82.948824; I3 25.754281, 82.948489. Walking-demo thresholds 30/15/6 s (locked design stays 60/30/12 s), proximity ACTIVE 8 m, passage enter 10 m / exit 15 m with confirm-3. By night Akhand Pratap reported **all 3 junctions worked successfully — Phase 4 complete**.
- **What failed:**
  - **Fix loss:** in the GPS log, satellites dropped to 0, HDOP hit 100.0, STALE flagged after 5 s, and a bogus position jump appeared on reacquire — exactly the data a corridor controller must never act on.
  - **Latch-vs-staged misunderstanding:** "all 3 lit up when I reach the unit" was first built as latch mode; Akhand Pratap corrected it — over the same distance, I1 responds first at far range, I2 at middle range, I3 when close, all three lit on reaching the unit. The staged order replaces the latch-only interpretation (latch-ACTIVE kept as a switchable demo behaviour; switching it off restores true corridor release-after-passage sequencing).
  - **Direction confusion:** walking the route, which junction was ahead vs behind was not obvious from distance alone; the readout gave no heading guidance.
  - **M2 dark again:** matrix M2 blanking returned — a contact fault, fixed the same day by refixing connections. (The sketch also re-initialises both matrices every 2 s, so a brief blank of both every ~2 s is built in, not a fault.)
  - The toggle button was forgotten indoors; a GPIO 1→GND wire stood in as toggle ON. The MPU dropped (LOST) and recovered within the same run — contacts again.
- **Fix or change:** **Safety gate added from the fix-loss evidence:** decisions require satellites ≥4, HDOP ≤5, position age ≤5 s; stale/invalid GPS for over 5 s returns all junctions to NORMAL. Bearing guidance was queued as the fix for direction confusion (built 20 Dec). Which placement option was used for the final night run (unit moved vs coordinate recaptured) was not stated — **unverified**, not assumed.

## 15 Dec 2026 — 3 junctions stay, matrices go to 4; Phase 5 parked

- **Attempted:** Decide the final physical form: matrices 2→4, and whether junctions should drop 3→2 because only two traffic modules stand on the breadboard without colliding directions.
- **Result:** Decision locked: **3 junctions stay**, mounted off-breadboard on a rigid base; **matrices raised to 4 on Dr. Tauseef Ahmad's instruction**. CS pins settled for resumption (M3 GPIO 19, freeing the test button; M4 GPIO 15). Indoor demo mode and bearing guidance agreed as engine changes. A 9-page learning-notes PDF (Pi vs ESP32-S3, conventional ETA vs Random Forest, proven vs planned, viva traps) was delivered; Akhand Pratap confirmed on 17 Dec he had read and understood it.
- **What failed:** The synopsis specifies three intersections and **one** roadside LED matrix, so 4 matrices is a deliberate deviation on the guide's instruction, to be stated as such. Phase 5 (vehicle units) was parked the same night at Akhand Pratap's word — "leave matrix setup now that are not needed right now" applied to the matrices too, briefly.
- **Fix or change:** Build order set: add M3 alone before M4; battery pack never connected direct at 12 V.

## 17 Dec 2026 — Battery pack inspected; no multimeter

- **Attempted:** Check whether the 4-matrix junction could run from the 12 V battery pack instead of USB.
- **Result:** Photo check agreed with the supplier: the pack already has an adjustable buck converter (LM2596-type board, IN+/IN−, 470 inductor, W103 potentiometer, OUT+/OUT−) plus a USB-C board and power switch. An M3-only sketch and wiring checklist were prepared and diff-verified (not compile-tested).
- **What failed:** **No multimeter** (confirmed 17 Dec) — the buck output voltage is **unmeasured**, so it cannot be set to 5.0 V or trusted. Whether the pack is rechargeable, its charging input, capacity, and BMS/protection are all **unconfirmed** with the supplier. Combined with no soldering equipment, power work is constrained.
- **Fix or change:** Battery power on hold: never connect the pack to an ESP32 unmeasured, do not charge it until the supplier confirms. Junction stays on USB (2 A charger preferred for 3–4 matrices). Matrices to be tested from ESP32 3V3 first; a second 3.3 V buck only if four matrices sag.

## 18 Dec 2026 — New matrices bench-tested; M3/M4 added; order swap and 90° tilt

- **Attempted:** Test both new matrices individually on a spare regular ESP32, then add M3 and M4 to the junction (32 columns total).
- **Result:** Both new matrices **working** alone (direct SPI, 3V3, intensity 3) — so any junction fault would be wiring/power, not a dead matrix. All 4 matrices lit up on the junction.
- **What failed:**
  - An IDE board-selection error first (ESP32-S3 selected for a regular ESP32) — board must be switched per chip.
  - M3 was added, then "go for M4" was said without explicitly reporting the M3 result — **M3 on-junction success is not explicitly confirmed**.
  - **Order swap + tilt:** the physical order as fixed in the breadboard is **M2, M1, M3, M4** (swapped by mistake), and scrolling text was **tilted 90° clockwise** from that mounting.
- **Fix or change:** Software correction instead of rewiring: CS array {4, 5, 19, 15} for M2-M1-M3-M4, each 8×8 pre-rotated 90° counter-clockwise, junction pins/safety gate/fallbacks/intensity untouched. The M2-M1-M3-M4 order was taken as left-to-right facing the display — **not explicitly confirmed** by Akhand Pratap.

## 19 Dec 2026 — Rotation fix verified before upload

- **Attempted:** Verify the software-corrected 4-matrix sketch before it touched hardware.
- **Result:** Diffed against the M4 sketch: only CS order, render transform, and boot line changed. Pre-rotation composed with the reported 90° clockwise tilt gives identity for all 64 pixels in simulation, so no flip should be needed; if letters were upright but segments out of order, only the CS array would change.
- **What failed:** Nothing in verification; hardware result was not yet reported that day.
- **Fix or change:** None needed. (Proven on hardware the next day.)

## 20 Dec 2026 — 4 matrices normal; indoor demo; bearing guidance; Phase 5 vehicles proven

- **Attempted:** Confirm the 4-matrix junction; build the indoor demo and bearing guidance; revive Phase 5 vehicle units indoors the same evening.
- **Result:**
  - Akhand Pratap reported **all 4 matrices working normally** with the software-corrected sketch, on USB power. Dr. Tauseef Ahmad's 2→4 matrix instruction is done.
  - **Indoor demo done** as a **separate sketch** (his choice; proven GPS sketch untouched): thresholds 60/30/12 s, 1,400 m route, junctions 400/800/1,200 m, virtual speed 10 m/s, Serial narration, OLED next junction/distance/ETA. Honest note recorded: at 400 m spacing and 10 m/s the states roll junction to junction — I1 ACTIVE + I2 PREPARE + I3 MONITOR are not all visible at one instant.
  - **Bearing guidance built** as a copy of the proven GPS sketch (original untouched, display-only): target = first unpassed junction, OLED shows distance with STRAIGHT / TURN LEFT / TURN RIGHT / BEHIND YOU, "WALK FOR DIR" below 0.5 m/s. **Outdoor walk test pending** — it was getting dark; daylight test still owed, including deliberately walking the wrong way once to confirm BEHIND YOU.
  - **Phase 5 vehicle hardware complete:** V1 alerted at I1 PREPARE (~t=10) and cleared after I1 passage, no alert for I2/I3; V2 alerted ~10 s later at I2 and cleared with I2 release; V3 (separate road) showed NO ALERT throughout. Full indoor run: "all worked." Targeted advisories proven on hardware — by **pre-assignment** (V1→I1, V2→I2, V3 separate), not by sensed position.
- **What failed:** **V2 OLED hardcoded-label bug:** V2's OLED bottom line was hardcoded to I1 state (an assistant bug; the alert logic itself was already correct). Akhand Pratap caught it from the display. Battery buck still unmeasured (no multimeter).
- **Fix or change:** V2 label fixed to show its own junction, re-uploaded, "working properly." Only that line was changed.

## 20 Dec 2026 (late) — Mentor-board targeted alert: the hard problem

- **Attempted:** Design Akhand Pratap's mentor-demo scenario: a board with roads/intersections drawn and a traffic module at each intersection; the ambulance is placed on the board and emergency toggled; the mentor then picks any vehicle unit himself and places it in the ambulance's lane — that vehicle must alert **because of where it was placed**, and stay silent on a different road.
- **Result:** Difficulties laid out in detail; no design chosen yet. Options given: magnets under marked spots + reed/hall sensors (recommended — binary and cheap), resistor-ID docking, RFID; camera vision with a separate ESP32-CAM + laptop OpenCV and coloured markers would allow free placement but is fragile live (occlusion, lighting, calibration).
- **What failed:** The proven advisories are targeted by pre-assignment, not sensed position — this scenario demands position sensing. **GPS cannot resolve board scale and RSSI is too unstable.** Further problems: the ambulance's own board position is also unknown; marked spots vs anywhere-in-lane; alignment/tolerance; spot encoding; per-unit power; junction wiring spread across the board; false triggers/debounce; and honest framing as simulated positioning. Whether the available "ESP CAM" is a separate ESP32-CAM board or the OV2640 removed from the S3 is **unconfirmed** — the S3's camera stays removed and the proven assembly undisturbed either way.
- **Fix or change:** Awaiting Akhand Pratap's choice (magnet board with camera as documented upgrade, vs camera version; marked spots vs anywhere; okay buying small parts; board size; ambulance at marked spots or anywhere). **Do not build either until he chooses.**

## 21 Dec 2026 — All-five-codes PDF; mentor visit preparation

- **Attempted:** Prepare for going to the mentor with the hardware to report progress since the last presentation.
- **Result:** A **28-page PDF of all five currently running codes** (ambulance indoor demo, Signal Controller with 4 matrices, V1, V2, V3) verbatim with function-by-function explanations, carrying only Akhand Pratap's name. A mentor-visit preflight checklist was prepared: one full home run (~140 s) first; power junction on 2 A USB, then V1/V2/V3, then ambulance; toggle ON + PIN 1111; carry the codes PDF and explicitly **not** the 12 V pack; failure playbook — toggle OFF first, then check friction contacts/power.
- **What failed:** No visit date was given — **unverified** whether the visit was that day or later. Verbatim code comments still carry internal history (test PIN/project PIN note, 18 Dec rotation note, M2 going dark), flagged before handing over. Uploading the bearing-guidance sketch before the visit would replace the proven indoor-demo sketch on the ambulance S3 and force a re-upload and re-proof.
- **Fix or change:** Bearing daylight walk waits until after the visit if the visit is imminent; proven sketches stay untouched.

## 27 Dec 2026 — Final-step document; Random Forest restarted (in progress)

- **Attempted:** Produce the final-step document covering each unit, and restart the Random Forest work halted on 9 Dec.
- **Result:** **Final-step PDF delivered** (`AWARE_Final_Step_Each_Unit.pdf`, with editable DOCX alongside). **Random Forest restarted and in progress:** an approximately **3,000-sample dataset is being compiled** for a Random Forest Regressor predicting ETA in seconds, to feed the state machine while deterministic rules — not the AI — decide the signals.
- **What failed:** Nothing new failed, but the honest status must be stated plainly: the Random Forest is **not built into the Decision Engine, not running on the ESP32-S3, and has no measured accuracy**. The tested engine still uses conventional ETA (distance/speed). The dataset size is approximate and the training/evaluation is unfinished — any accuracy number at this stage would be invented.
- **Fix or change:** Continue dataset compilation and training offline; report only measured results when they exist. Remaining open items carried forward: bearing-guidance daylight walk test, full-corridor integration scenarios as final evidence, mentor-board targeted-alert choice, battery buck measurement (needs a multimeter or supplier/lab help), deck "Pi" references to update to ESP32-S3, reference author lists [1]–[5] to check with Dr. Tauseef Ahmad, and Phase 6 documentation/demo/viva.

---

## Summary of proven vs planned (as of 27 Dec 2026)

**Proven on hardware:** junction unit with 3 traffic modules and 4 LED matrices; ambulance unit on ESP32-S3 (GPS, IMU, OLED, keypad, toggle, ESP-NOW); Decision Engine simulated run and real-GPS staged run over all 3 junctions; indoor demo; V1/V2 targeted advisories and V3 never-alert; safety gate against stale/invalid GPS; beacon at 2/second.

**Built but not yet proven:** bearing guidance (daylight walk test pending).

**Planned / in progress, not proven:** Random Forest ETA (dataset being compiled, no accuracy); mentor-board placement-based targeted alert (design unchosen); battery-pack power (buck unmeasured, no multimeter, no soldering equipment); full-corridor integration scenarios; final report/demo/viva.

**Unverified items explicitly flagged in this journal:** 20 Nov presentation outcome; formal guide approval of the no-RSU change; reference [1] at publisher level and author lists [2]–[5] vs the real papers; M3 on-junction success as an isolated step; M2-M1-M3-M4 as left-to-right facing the display; battery pack rechargeability/capacity/BMS; identity of the available ESP-CAM; whether test PIN 1111 replaces project PIN 0000 everywhere; mentor visit date; final Random Forest dataset size and any accuracy.
