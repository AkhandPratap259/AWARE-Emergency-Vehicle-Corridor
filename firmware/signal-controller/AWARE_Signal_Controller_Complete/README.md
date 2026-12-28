# AWARE — Signal Controller (Junction Unit) — COMPLETE DEVELOPMENT
## Built 2026-11-30

**What this unit is:** one ESP32 that drives all three junctions (I1/I2/I3)
plus the LED matrix. It receives the Pi's decision by ESP-NOW from the
ambulance ESP32 and carries it out. It never decides a state itself —
the Decision Engine on the ambulance decides. This board only applies
the decision, with three safety nets of its own: stale fallback, ACTIVE
timeout, and a one-ACTIVE safety gate.

This package is the complete junction unit only. It does NOT include the
ambulance unit — that is the `AWARE_Emergency_Vehicle_Complete` package
(built 2026-11-21). The two packages together are the two units of the
system. Vehicle units V1/V2/V3 are the next build after this one.

## 1. What is in this folder

| File | What it is |
|---|---|
| `signal_controller.ino` | ESP32 sketch — ESP-NOW receive, 3 traffic modules, LED matrix |
| `README.md` | This file — build it step by step |

## 2. Architecture — where this unit sits

```
Ambulance unit (moves)                          Junction unit (fixed)
  Raspberry Pi (Decision Engine)                  ┌─────────────────────┐
  decision_engine_pi.py --live                    │ Signal Controller   │
        ↕ USB cable, Serial 115200, JSON          │ ESP32               │
  ESP32 (radio + sensors)                         │ signal_controller   │
    ambulance_unit.ino                            │ .ino                │
        │                                         │  I1/I2/I3 traffic   │
        └────── ESP-NOW broadcast ───────────────►│  modules + LED      │
            type 10 decision packet               │  matrix             │
            (I1/I2/I3 states + V1/V2 alerts)      └─────────────────────┘
```

The ambulance broadcasts the decision every 500 ms while the emergency
is active. This board listens, checks the packet, and drives the lights.
Vehicle units V1/V2/V3 listen to the same broadcast for their alerts —
this board does not forward anything to them.

## 3. Bill of materials — signal controller only

From the purchased list (in hand unless noted):

| Part | Qty | In hand? |
|---|---|---|
| ESP32 dev kit | 1 | Yes |
| Traffic light module (3-in-1) | 3 | Yes (9 bought, 6 are spares) |
| 8x8 LED matrix, MAX7219 module | 1 | Yes (2 bought, 1 spare) |
| Pushbutton (for the test button) | 1 | **Optional — only if you have one; the button test can be skipped** |
| Jumper wires | — | Yes |
| USB cable ESP32 | 1 | Yes |
| 5V power for the ESP32 | 1 | Laptop USB or phone charger |

## 4. Wiring — FINAL, use exactly these pins

| Part | Pin on part | → ESP32 pin |
|---|---|---|
| I1 traffic module | GND | GND |
| I1 traffic module | G | GPIO 27 |
| I1 traffic module | Y | GPIO 26 |
| I1 traffic module | R | GPIO 25 |
| I2 traffic module | GND | GND |
| I2 traffic module | G | GPIO 14 |
| I2 traffic module | Y | GPIO 33 |
| I2 traffic module | R | GPIO 32 |
| I3 traffic module | GND | GND |
| I3 traffic module | G | GPIO 13 |
| I3 traffic module | Y | GPIO 17 |
| I3 traffic module | R | GPIO 16 |
| LED matrix | VCC | 5V (see the matrix check below) |
| LED matrix | GND | GND |
| LED matrix | DIN | GPIO 23 |
| LED matrix | CLK | GPIO 18 |
| LED matrix | CS | GPIO 5 |
| Test button (optional) | one pin | GPIO 19 |
| Test button (optional) | other pin | GND |

Traffic modules: 4 pins only — GND, G, Y, R. **No VCC pin.** Power comes
through the R/Y/G pins from the ESP32. No resistors (built into the
modules). ACTIVE_HIGH = true. Wire by the label printed on the module,
not by assumed position.

**Matrix check — do this before wiring the matrix (30 seconds):**
look at the back of your 8x8 matrix module. If it has a black chip
marked MAX7219 and pins VCC, GND, DIN, CS, CLK, it is the MAX7219
module this sketch is written for — wire it as above. If it has no
MAX7219 chip, or different pins, **stop and tell me what pins it has**
— do not guess the wiring. The Wokwi junction build used a MAX7219
module, and the purchased module at this price is normally the same
type, but the chip on the back is the proof, not the price.

**Breadboard tip (from 2026-11-19):** the ESP32 covers the holes in
its breadboard rows. Take the ESP32 out, lay it beside the board, and
use female-to-male jumpers directly onto its pins.

## 5. Lights and matrix — FINAL behaviour

Per junction, one colour at a time (bench-test rule, user-specified):

| State | Light | Matrix |
|---|---|---|
| NORMAL | Green | AWARE |
| MONITOR | Green | AWARE |
| PREPARE | Yellow | AWARE |
| ACTIVE | Red | Scrolling: AMBULANCE PASSING |
| RELEASE | Yellow | CLEAR |

The matrix shows AWARE when nothing is active, CLEAR briefly after a
release, and scrolls AMBULANCE PASSING while any junction is ACTIVE.

## 6. Packet format — must match the ambulance

Type-10 DecisionPacket, packed struct, from `ambulance_unit.ino`:
type 10, i1/i2/i3 (0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE, 4 RELEASE),
alertV1/alertV2, check = FNV-1a over `AWARE-DEMO-KEY` + packet bytes
before `check`. A packet with a wrong check is counted and ignored —
never acted on. Type-1 beacons are counted only.

## 7. Safety nets (in this sketch)

- **Stale fallback:** no valid decision for more than 5 s → all
  junctions NORMAL, matrix AWARE.
- **ACTIVE timeout:** a junction ACTIVE for more than 45 s → NORMAL.
- **One-ACTIVE gate:** if one packet somehow carries two ACTIVE
  junctions, only the first stays ACTIVE; the others are demoted to
  PREPARE, and the event is logged as SAFETY GATE.
- **Impossible state:** a state value above RELEASE is treated as NORMAL.

## 8. Build it — step by step

### Step 1 — Upload the sketch (no ambulance needed)
1. Arduino IDE, board: ESP32 Dev Module.
2. Install libraries: MD_Parola, MD_MAX72xx (both by MajicDesigns).
3. Open `signal_controller.ino`, upload. Open Serial Monitor at 115200.
4. You must see: `AWARE SIGNAL CONTROLLER — boot complete`, then the
   self-test: each junction lights R, then Y, then G in turn, then all
   NORMAL and the matrix shows AWARE.
   If a colour does not light, check that module's pin first — do not
   change the pins.

### Step 2 — Button test (optional, needs a pushbutton)
1. Connect a pushbutton between GPIO 19 and GND (or touch a jumper
   from GPIO 19 to GND for a moment).
2. I1 must go PREPARE for 1 s → ACTIVE for 6 s (red, matrix scrolling
   AMBULANCE PASSING) → RELEASE for 2.5 s (yellow, matrix CLEAR) →
   NORMAL. Serial Monitor logs each step with `[TEST]`.
3. If you have no pushbutton, skip this step — Step 3 tests the same
   thing with the ambulance.

### Step 3 — With the ambulance (integrated test)
1. Build the ambulance unit from the `AWARE_Emergency_Vehicle_Complete`
   package and start the Pi engine in live mode.
2. On the ambulance: toggle ON, PIN 1234 + `#` (TEST ONLY).
3. The Signal Controller Serial Monitor must show decisions arriving
   and I1/I2/I3 moving NORMAL → MONITOR → PREPARE → ACTIVE in order,
   with passages at the times the engine reports, then RELEASE →
   NORMAL. The matrix must scroll AMBULANCE PASSING while a junction
   is ACTIVE.
4. Toggle OFF on the ambulance: within 5 s the controller must show
   `[STALE]`, all junctions NORMAL, matrix AWARE.

### Step 4 — Three-junction check
With the ambulance active, watch all three modules together: at any
moment at most one is red (ACTIVE), the next is yellow (PREPARE),
the one after is green (MONITOR). If two are ever red at once, the
safety gate has failed — stop and report the Serial Monitor log.

## 9. What is DONE, and what is NOT done

DONE in this package:
- Signal Controller: ESP-NOW receive + check, 3 traffic modules,
  LED matrix, safety nets, self-test, button test
- Final wiring, final pins, final light/matrix behaviour

NOT done (next builds):
- V1/V2/V3 vehicle units (receive advisories, OLED ALERT, move aside)
- AI ETA (Random Forest, Chunk 2) — current ETA is distance/speed
- Integrated ESP-NOW test with the ambulance (Step 3 above — needs
  both units powered and the Pi engine in live mode)
- LED matrix test on real hardware (only tested in Wokwi so far)
- Your own 4-digit code on the ambulance (replace 1234 before any demo)
- Guide approval for the ambulance-mounted Decision Engine

## 10. Honesty notes
- The sketch was syntax-checked in this environment with a C++ syntax
  check (Arduino/ESP32 library stubs) but the ESP32 core could not be
  downloaded here (network to Arduino's servers is blocked), so it has
  **not been compiled**. Arduino IDE compile on upload is the
  verification step in Step 1 — if it fails to compile, send me the
  exact error and do not change the pins to fix it.
- The matrix wiring assumes a MAX7219 module — see the matrix check
  in section 4. That is the one assumption in this package.
- The Wokwi junction build used separate corridor/cross LEDs and
  different pins; this package uses the real 3-in-1 modules and the
  final locked pins, not the Wokwi pins.
