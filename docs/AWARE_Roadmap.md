> **Update 2026-11-19 — no-RSU design locked:** No Roadside Unit / RSU, no Pi Zero 2 W, no Pi Camera. Laptop is the decision engine; one ESP32 is the Signal Controller (Wi-Fi from laptop, drives Traffic Light Modules + LED matrix, ESP-NOW to vehicles). All RSU/Pi lines below are superseded on this point. See `GOAL.md` and `AWARE_Equipment_List_Final.md` for the current design.

# AWARE — Complete Roadmap
AI-Based Adaptive Emergency Vehicle Corridor Management System Using IoT and V2X Communication
B.Tech Final-Year Project • Rajkiya Engineering College Azamgarh
Final design locked 2026-11-14 • Based on Synopsis_Updated.pdf + revised design

## Design in one line (the starting point)
Predefined simulated route (Python) for the indoor prototype + real GNSS demonstrated separately outdoors. 3 intersections I1/I2/I3, 3 simulated vehicles V1/V2/V3, deterministic state machine NORMAL → MONITOR → PREPARE → ACTIVE → RELEASE, safety gate, Random Forest ETA only, ESP-NOW (not standardised V2X), and two separate evaluation tracks — Track A simulation, Track B physical hardware. Pi Camera is optional/proposed, not core.

## The 6 chunks

### Chunk 1 — Foundation & Simulator Core
**When:** Month 1 (Weeks 1–4) — start first, no hardware needed
**Goal:** A working virtual road that can drive the whole system on a laptop.
**Tasks:**
1. Define the virtual road network: 3 intersections I1, I2, I3, segment lengths, entry/exit boundary per intersection, ambulance route.
2. Build the Python simulator: ambulance position, speed, heading, distance to each junction, traffic density, queue length. Update step e.g. every 500 ms / 1 s.
3. Build the vehicle registry: V1 approaching I1 (potential conflict), V2 approaching I2 (advance warning), V3 separate segment away (no conflict). Update positions/headings as the scenario progresses.
4. Define all fixed numbers now and write them in one config file: MONITOR / PREPARE / ACTIVE distance or ETA thresholds, timeout seconds, consecutive updates needed for PASSAGE_CONFIRMED (suggest 3).
5. Add logging: every position, state, advisory and passage event to CSV with timestamps.
6. Decide and document the simulator-to-RSU link — WIRELESS ONLY (user requirement 2026-11-16): simulator on laptop → Pi Zero 2 W RSU via Wi-Fi (same hotspot, UDP/TCP socket), RSU forwards via ESP-NOW. No USB serial link between units.
**Deliverable:** `simulator.py` + config + a run that prints ambulance + V1/V2/V3 positions and I1/I2/I3 states over a full route.
**Done when:** A full simulated run completes without manual input, states move I1 ACTIVE / I2 PREPARE / I3 MONITOR, and the log is complete.

### Chunk 2 — AI ETA Prediction (Random Forest only)
**When:** Month 2 (Weeks 5–8) — can start once Chunk 1 logs exist
**Goal:** One measurable AI job: predict ETA better than distance/speed, never control signals.
**Tasks:**
1. Generate dataset from the simulator: varied scenarios (light/heavy traffic, different speeds, blockers). Record features — distance remaining, current speed, recent average speed, traffic density, queue/congestion delay — and actual simulated arrival time.
2. Split train/test by scenario (not by random rows, to avoid leakage). Train Random Forest Regressor (scikit-learn).
3. Baseline: conventional ETA = distance / current speed. Compare on the same unseen test scenarios using MAE / RMSE.
4. Add fallback: if model file missing or input invalid, use conventional ETA and log it.
5. Wire the model as a function `predict_eta(features) -> seconds`, called by the decision engine only.
**Deliverable:** Training script + trained model + evaluation table (AI vs baseline, on unseen scenarios).
**Done when:** ETA error is reported on unseen scenarios, fallback works, and no signal decision depends directly on the model.
**Honesty rule:** Report as "simulated ETA error", never as real-world traffic improvement.

### Chunk 3 — Hardware & ESP-NOW Network
**When:** Start ordering in Week 1, build in Months 2–3 (Weeks 5–12)
**Goal:** All 5 ESP32 nodes talking, LEDs/OLEDs working.
**Hardware (locked):** 5× ESP32-DEVKIT-E (1 ambulance + 1 RSU + 3 vehicles), 4× OLED 0.96" SSD1306 (1 RSU + 3 vehicles), 9× traffic LEDs (3 R/Y/G per junction), 1× Pi Zero 2 W, 1× LED matrix 8×8 MAX7219, 1× GPS/GNSS + 1× IMU (ambulance only). Cost core ~₹5,600–8,400, all-in ~₹8,500–12,900. ESP32: ₹685 each, 5 = ₹3,425, in stock at Robocraze.
**Tasks:**
1. Order 5× ESP32 first — do not wait for the Pi. Register notify-me for Pi Zero 2 W at ThinkRobotics (₹1,799.99, cheapest, currently out of stock everywhere).
2. Ambulance ESP32: read GPS/GNSS + IMU, send authenticated activation + position packet. Test real GNSS outdoors separately.
3. RSU: Pi Zero 2 W + ESP32 + OLED + LED matrix. Receives simulator data, runs decision engine (or receives decisions from laptop — per Chunk 1 link decision).
4. Vehicle ESP32s (×3): receive ESP-NOW advisory, display "AMBULANCE APPROACHING" on OLED only when addressed to them.
5. Junction LEDs (×3 sets): driven by RSU ESP32, safe phased transitions only.
6. Test ESP-NOW delivery rate, ACK/timeout, and range on the bench before integration.
**Deliverable:** Bench demo — one ESP-NOW message from RSU lights the correct LED set and shows the correct OLED on the correct vehicle only.
**Done when:** All 5 nodes join, V1 gets a warning while V3 gets none, and LEDs change without unsafe jumps.
**Biggest risk:** Pi Zero 2 W stock. Mitigation: do all Python/ESP32 work on laptop + ESP32s first; Pi is only the RSU host, not needed for Chunks 1–2.

### Chunk 4 — Decision Engine, Safety Gate & Passage Verification
**When:** Months 3–4 (Weeks 9–16)
**Goal:** The brain — deterministic, safe, and provably correct.
**Tasks:**
1. Implement the state machine: NORMAL, MONITOR, PREPARE, ACTIVE, RELEASE. Assign I1 ACTIVE, I2 PREPARE, I3 MONITOR and advance as the ambulance progresses.
2. Implement conflict assessment: segment + heading + distance + ETA + junction state (+ occupancy where sensed) → NO ALERT / PREPARE / IMMEDIATE.
3. Implement passage verification: entry boundary → exit boundary in correct direction + consecutive valid updates → PASSAGE_CONFIRMED → ACTIVE → RELEASE → NORMAL.
4. Implement the safety gate (between decision and execution): authenticated activation only, safe phased signal transitions, message-validity checks, signal-clearance timing, timeout/fallback, automatic restoration. Target: unsafe transitions = 0.
5. Implement timeout/fallback: ambulance stops, route changes, comms stale, or no crossing event → release priority, return to NORMAL, log the fallback.
6. Unit-test the engine in Python with scripted scenarios before putting it on hardware.
**Deliverable:** Decision engine + safety gate code with a test log showing all 5 states, all 3 conflict levels, a confirmed passage, and a timeout fallback.
**Done when:** No scenario produces an unsafe transition, a missed passage stays ACTIVE past its timeout, or an unauthenticated activation triggers priority.

### Chunk 5 — Integration & Two-Track Evaluation
**When:** Month 5 (Weeks 17–20)
**Goal:** Prove it end-to-end, with simulation and hardware reported separately.
**Track A — Software Simulation:**
- Same route, same traffic, baseline (no AWARE) vs AWARE. Measure: total simulated travel time, waiting time per intersection, corridor success rate, unnecessary disruption, ETA prediction error, correctness of state transitions and passage events.
**Track B — Physical Hardware:**
- Measure: ESP-NOW delivery success rate, ACK/timeout behaviour, activation-to-state-change latency, conflict-to-advisory-display latency, correct LED sequences, correct OLED/LED-matrix advisories, passage handling + restoration, unsafe transitions.
**Tasks:**
1. Run the full 11-step sequence: activation → route load → position updates → AI ETA → corridor coordination → safety check → targeted alerts → signal execution → passage verification → restoration → evaluation.
2. Run failure scenarios: light/heavy traffic, route blocker, communication loss, GPS uncertainty (simulated), conflicting emergency requests.
3. Record everything. Claim nothing before testing.
**Deliverable:** Two separate results tables (Track A and Track B) + failure-scenario log.
**Done when:** Both tracks have numbers, every failure scenario has a logged outcome, and no simulation result is presented as real-world performance.

### Chunk 6 — Documentation, Demo & Viva Prep
**When:** Month 6 (Weeks 21–24)
**Goal:** A report, a repeatable demo, and answers ready for the viva.
**Tasks:**
1. Final report: map every chapter back to the 5 objectives, 8 modules, and the revised design. Keep labels exact: "simulated", "proposed" (camera), "V2X-ready" (not standardised V2X).
2. Presentation + live demo script: one full route run, plus one failure run (e.g. comms loss → timeout → restoration) to show the safety gate.
3. Viva pack: 2-minute pitch, plus Q&A on state machine, conflict levels, ESP-NOW vs V2X, safety gate, hardware counts, AI ETA limits, and why simulation ≠ real-world.
4. Final check: code, wiring diagram, BOM, and test logs in one folder. Re-run the full demo the day before submission.
**Deliverable:** Final report + presentation + demo video/log.
**Done when:** The demo runs twice in a row without manual fixes, and the report matches the built system.

## Overall timeline
- Month 1: Chunk 1
- Month 2: Chunk 2 + start Chunk 3 (ordering/build)
- Month 3: Chunk 3 + start Chunk 4
- Month 4: Chunk 4
- Month 5: Chunk 5
- Month 6: Chunk 6
- Critical path: Chunk 1 → Chunk 4 → Chunk 5. Chunks 2 and 3 run in parallel with it. Pi Zero 2 W is off the critical path if Chunks 1–2 run on laptop first.

## Decisions still open (pin down in Chunk 1)
1. Exact numbers: thresholds, boundaries, timeout seconds, consecutive updates.
2. ML train/test split by scenario.
3. ESP32 order go-ahead + email for Pi Zero 2 W notify-me.
4. Guide confirmation of the revised design against the original synopsis objectives.

## What NOT to do
- Do not make the Pi Camera core — it stays optional.
- Do not replace ESP-NOW with real V2X.
- Do not let the AI control signals directly.
- Do not present Track A simulation results as real-world traffic results.
