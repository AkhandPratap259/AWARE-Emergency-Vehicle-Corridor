# AWARE — AI-Based Adaptive Emergency Vehicle Corridor Management System using IoT and V2X

AWARE creates a moving green corridor for an emergency vehicle. As an ambulance
approaches a sequence of intersections, the system estimates its time of arrival
at each junction, prepares the signals ahead of it, holds conflicting traffic
while it passes, releases each junction after verified passage, and warns nearby
vehicles directly — all without any roadside unit (RSU) infrastructure.

This is a final-year B.Tech project, built and hardware-tested as a working
prototype: one ambulance unit, one signal controller driving three junctions,
and three vehicle units.

## The problem

An ambulance loses critical time at signalised intersections. Fixed-time signals
do not know it is coming, drivers ahead of it often cannot tell where it is or
which way to move, and clearing a path depends on manual traffic control that
may not be present. The delay is worst exactly where it hurts most — at the
junctions, one after another, along the whole route.

AWARE's answer is to let the ambulance itself coordinate the corridor. The
ambulance knows where it is (GPS), how it is moving (IMU), and where the
junctions on its route are. It decides, junction by junction, when each signal
should prepare, when it must hold, and when it can safely release — and it
broadcasts those decisions directly to the signal controller and to nearby
vehicles over ESP-NOW. No roadside boxes, no camera network, no central server
in the loop: if the ambulance can reach the junction by radio, the corridor
works.

## Architecture

There is deliberately **no RSU** — no roadside unit, no Raspberry Pi, no camera.
The Decision Engine lives **on the ambulance**, and every other node simply
acts on what the ambulance decides.

```
                        ESP-NOW (decisions)
  ┌──────────────────┐ ─────────────────────► ┌──────────────────────┐
  │  AMBULANCE UNIT  │                        │  SIGNAL CONTROLLER   │
  │  ESP32-S3-N16R8  │                        │  ESP32               │
  │                  │                        │  ├─ I1 traffic module│
  │  GPS (NEO-6M)    │                        │  ├─ I2 traffic module│
  │  MPU6050 IMU     │                        │  ├─ I3 traffic module│
  │  Keypad + toggle │                        │  └─ 4× LED matrices  │
  │  OLED display    │                        │     (M2-M1-M3-M4)    │
  │  Decision Engine │                        └──────────────────────┘
  └────────┬─────────┘
           │  ESP-NOW (advisories, direct)
           ├──────────────► Vehicle V1 — ESP32 + OLED
           ├──────────────► Vehicle V2 — ESP32 + OLED
           └──────────────► Vehicle V3 — ESP32 + OLED
```

### Ambulance unit

- **ESP32-S3-N16R8** (40-pin ESP32-S3 CAM board, camera removed, SD slot empty).
  It replaced both the originally planned Raspberry Pi and the earlier ambulance
  ESP32, so the whole Decision Engine runs in C/C++ on this one board.
- **GPS — NEO-6M** for position and speed.
- **MPU6050 IMU** for motion sensing, on the same I2C bus as the OLED.
- **4×4 keypad + toggle switch** for emergency activation: the toggle alone
  does nothing, and the toggle plus the correct 4-digit code activates the
  emergency mode. Wrong codes are rejected, and three wrong codes in a row lock
  activation for 10 seconds.
- **OLED display** showing the next junction, distance, and ETA, plus
  activation and link status.
- **Decision Engine** — the state machine described below. It runs here, not on
  a laptop and not on the signal controller.

### Signal controller

- **One ESP32** driving all three junctions.
- **3 traffic-light modules** (I1, I2, I3). Each is a 3-in-1 module with only
  four pins — GND, G, Y, R — and no VCC pin; power comes through the R/Y/G
  lines from the ESP32.
- **4 LED matrices** (8×8 each, 32 columns total) showing status messages:
  `AWARE` normally, `AMBULANCE PASSING` while any junction is ACTIVE, and
  `CLEAR` after a release. Their physical order on the rigid base is
  **M2-M1-M3-M4** (M1 and M2 were swapped during mounting); the firmware
  compensates in software — chip-select order and a pre-rotation — so the
  displayed text reads correctly with no rewiring. The three junctions are
  mounted off-breadboard on a rigid base.
- The matrices are wired **in parallel, not chained**: shared DIN and CLK, one
  chip-select per matrix, DOUT left unconnected, powered from **3V3**, driven
  by direct SPI at intensity 3. (Chaining DOUT→DIN, powering from 5V, and
  higher intensity were all tried during bring-up and all caused failures;
  parallel-on-3V3 is the verified configuration.)

### Vehicle units

- **3 vehicle units (V1, V2, V3)**, each a regular **ESP32 + OLED**.
- They receive advisories **directly from the ambulance over ESP-NOW**. The
  signal controller does **not** relay anything to them.
- Each advisory carries an integrity hash, which the vehicle unit checks before
  acting on it.

### Communication

Everything is **ESP-NOW**: decisions from the ambulance to the signal
controller, and advisories from the ambulance directly to each vehicle. The
ambulance beacons every 500 ms while emergency mode is active. There is no
Wi-Fi laptop link in the control path.

## How it works

The route model is a 1,400 m corridor with three junctions — I1 at 400 m, I2 at
800 m, I3 at 1,200 m. For each junction, the Decision Engine continuously
estimates the ambulance's ETA (estimated time of arrival) and drives that
junction through five states:

| State | Meaning | ETA threshold | Signal shown |
|---|---|---|---|
| `NORMAL` | No emergency approach | — | Green |
| `MONITOR` | Ambulance is approaching; watch this junction | ETA ≤ 60 s | Green |
| `PREPARE` | Get ready to hold conflicting traffic | ETA ≤ 30 s | Yellow |
| `ACTIVE` | Ambulance is at the junction; hold the corridor | ETA ≤ 12 s | Red |
| `RELEASE` | Ambulance has passed; hand the junction back | After verified passage | Yellow, then `NORMAL` |

Because the thresholds are per-junction, the corridor rolls forward with the
ambulance: as it clears one junction, the next is already preparing and the one
after that is being monitored.

### Safety gate

The signals are decided by deterministic rules, never by a model. Emergency
mode can only be entered through the physical toggle plus the correct code,
with lockout after repeated wrong codes. Each junction shows exactly one
colour at a time, transitions follow the state machine above, and a junction
only leaves `ACTIVE` through verified passage or a fallback (below) — it is
never simply assumed clear.

### Passage verification

A junction is released only when the ambulance is verified to have passed it:
the ambulance must cross the junction's ±25 m passage boundary with **3
consecutive position updates in the correct direction of travel**. A single
noisy GPS fix cannot release a junction early.

### Fallbacks

If anything stops making sense, the system fails safe — back to normal signals:

- **Stale data:** if updates stop for more than 5 s, junctions return to
  `NORMAL`.
- **ACTIVE timeout:** a junction held `ACTIVE` for 45 s without verified
  passage returns to `NORMAL` rather than holding traffic forever.
- **Emergency end:** toggling emergency mode off ends the corridor and returns
  every junction to `NORMAL`.

### Vehicle advisories

When the junction a vehicle is assigned to enters `PREPARE`, that vehicle unit
alerts its driver on its OLED; the alert clears when that junction is released.
Vehicles assigned to other junctions — or to a separate road — stay silent, so
only drivers who actually need to move are warned.

## Current status

Honest state of the prototype as of the latest hardware tests:

**Proven on hardware**

- **Phase 3 complete** — ESP-NOW beaconing verified at 2 beacons/second
  (500 ms interval).
- **Phase 4 complete** — a real-GPS staged run in which all three junctions
  responded in sequence as the ambulance unit moved along the route.
- **Phase 5 complete (indoors)** — all three vehicle units proven against the
  indoor demo run: V1 alerted for I1 and cleared after I1's passage with no
  alert for I2/I3; V2 alerted for I2 and cleared with I2's release; V3, on a
  separate road, correctly never alerted.
- **Indoor demo mode proven** — a separate sketch (the proven GPS sketch is
  untouched) that runs the same Decision Engine over a virtual 1,400 m route
  at 10 m/s with junctions at 400/800/1,200 m and the same 60/30/12 s
  thresholds, for demonstrating the full corridor without GPS. Note that at
  400 m spacing and 10 m/s the states roll junction to junction, so I1
  `ACTIVE` + I2 `PREPARE` + I3 `MONITOR` are not all visible at one instant.
- **All 4 LED matrices working normally** in the M2-M1-M3-M4 physical order
  with the software rotation/order correction.

**In progress / pending**

- **Bearing guidance** — a copy of the proven GPS sketch with display-only
  guidance to the next junction (`STRAIGHT` / `TURN LEFT` / `TURN RIGHT` /
  `BEHIND YOU` on the OLED) is built; its outdoor daylight walk test is still
  pending.
- **Random Forest ETA model** — in progress. A dataset of roughly 3,000
  samples is being compiled to train a Random Forest regressor that would
  predict ETA in seconds and feed the same state machine. **It is not running
  in the Decision Engine today**: the tested engine uses conventional ETA
  (distance ÷ speed), and no accuracy figure is claimed for the model. Even
  once trained, the deterministic rules — not the model — will decide the
  signals.
- **Targeted alert by placement** — today, vehicle advisories are targeted by
  **pre-assignment** (V1→I1, V2→I2, V3 on a separate road), not by sensed
  position. Making a vehicle alert because of where it is physically placed in
  the ambulance's lane on a demo board is the next step; GPS cannot resolve
  board scale and RSSI is too unstable, so a placement-sensing approach is
  being chosen before anything is built.
- **Full-corridor integration scenarios** — the individual phases are proven;
  end-to-end scenario runs remain as final evidence.
- **Battery power** — the junction unit currently runs on **USB power** (a 2 A
  charger is preferred with four matrices). A 12V battery pack with an
  adjustable buck converter exists, but its output voltage is **unmeasured**,
  so it is not connected to any ESP32 until it has been set and verified at
  5.0 V.

## Repository map

```
firmware/
  ambulance/          Ambulance unit sketch(es) for the ESP32-S3
                      (Decision Engine, GPS, IMU, keypad/toggle, OLED,
                      indoor demo and bearing-guidance variants)
  signal-controller/  Signal Controller sketch for the junction ESP32
                      (3 traffic modules + 4 LED matrices, direct SPI)
  vehicles/           Vehicle unit sketches V1 / V2 / V3 (ESP32 + OLED)
  tests/              Standalone test sketches (e.g. single-matrix test,
                      keypad/toggle test) — bench tools, not the system
simulator/            Route/state-machine simulation used to validate the
                      Decision Engine logic off-hardware
docs/                 Project documentation
  presentation-history/  Earlier presentation decks, kept for reference
hardware/             Wiring notes, pin maps, and hardware fact sheet
JOURNAL.md            Build journal — what was tried, what failed, what fixed it
```

## Build and upload notes

All firmware is Arduino sketches. Serial Monitor is **115200** everywhere.

| Unit | Board | Board selection |
|---|---|---|
| Ambulance | ESP32-S3-N16R8 (40-pin ESP32-S3 CAM board, camera removed, SD slot empty) | ESP32-S3 board |
| Signal controller | ESP32 | ESP32 Dev Module |
| Vehicles V1/V2/V3 | ESP32 | ESP32 Dev Module (set `VEHICLE_ID` = 1, 2, or 3 at the top of the sketch) |

**Ambulance (ESP32-S3) — read before uploading:**

- **USB CDC On Boot must be DISABLED**, or Serial will not appear on the
  USB-UART port.
- The board has two USB-C ports (front view, antenna at top): the **right**
  port, beside GND, is USB-UART (programming/Serial); the **left** port,
  beside 5V, is USB-OTG. Upload and monitor through the USB-UART port.
- GPIO 19/20 are the native USB D−/D+ pins — never use them for sensors.
  GPIO 35/36/37 are octal PSRAM; strapping pins 0, 3, 45, 46 and UART0 pins
  43/44 must not be used for sensors. This board has no GPIO 22, 23, 25, 26,
  27, 32, or 33, and only one GND and one 3V3 pin — power wires are
  twist-joined into the shared 3V3/GND.
- Keep the proven assembly undisturbed: camera removed, SD slot empty.

### Pin summary — ambulance unit (ESP32-S3)

| Function | Pin | Notes |
|---|---|---|
| OLED SDA | GPIO 21 | I2C, shared with MPU6050 |
| OLED SCL | GPIO 47 | I2C, shared with MPU6050 |
| MPU6050 SDA | GPIO 21 | Same I2C bus as OLED |
| MPU6050 SCL | GPIO 47 | Same I2C bus as OLED |
| GPS NEO-6M TX | GPIO 18 | GPS TX → ESP32-S3 RX |
| GPS NEO-6M RX | GPIO 7 | GPS RX ← ESP32-S3 TX |
| Keypad rows R1–R4 | GPIO 13, 12, 14, 15 | In that order |
| Keypad cols C1–C4 | GPIO 9, 10, 11, 8 | In that order |
| Toggle switch | GPIO 1 | Emergency activation switch |
| TX LED | GPIO 2 | Flashes on ESP-NOW send |
| Power | 3V3 / GND | Twist-joined shared rails |

### Pin summary — signal controller (ESP32)

| Function | Pin | Notes |
|---|---|---|
| I1 traffic module R / Y / G | GPIO 25 / 26 / 27 | 4-pin module (GND, G, Y, R), no VCC |
| I2 traffic module R / Y / G | GPIO 32 / 33 / 14 | 4-pin module, no VCC |
| I3 traffic module R / Y / G | GPIO 22 / 21 / 13 | 4-pin module, no VCC |
| LED matrices DIN | GPIO 23 | Shared by all 4 matrices |
| LED matrices CLK | GPIO 18 | Shared by all 4 matrices |
| LED matrix M1 CS | GPIO 5 | |
| LED matrix M2 CS | GPIO 4 | GPIO 4 is M2's chip-select — never assign it to anything else |
| LED matrix M3 CS | GPIO 19 | |
| LED matrix M4 CS | GPIO 15 | |
| LED matrices VCC / GND | 3V3 / GND | 3V3, not 5V; DOUT unconnected; parallel, never chained |

Physical matrix order is **M2-M1-M3-M4**; the firmware chip-select array is
`{4, 5, 19, 15}` to match, with each matrix pre-rotated in software. This
board has no GPIO 16/17 — do not assign them on the signal controller.

### Pin summary — vehicle units V1/V2/V3 (ESP32)

| Function | Pin | Notes |
|---|---|---|
| OLED VDD | 3V3 | |
| OLED GND | GND | |
| OLED SDA | GPIO 21 | |
| OLED SCK | GPIO 22 | SCK label = I2C clock (SCL) |

## Author

**Akhand Pratap** — B.Tech, Information Technology (final year),
Rajkiya Engineering College Azamgarh.

Project guide: **Dr. Tauseef Ahmad**.
