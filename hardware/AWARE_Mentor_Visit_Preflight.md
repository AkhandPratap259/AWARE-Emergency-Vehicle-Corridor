# AWARE — Mentor Visit Preflight

Akhand Pratap · prepared 21 December 2026

## The one sequencing call

**Do not upload the bearing-guidance sketch before the mentor visit.**
It would replace the proven indoor-demo sketch on the ambulance ESP32-S3,
and you would then have to re-upload the indoor demo and re-prove the run
before showing it. The bearing daylight walk waits until after the visit —
nothing about the mentor demo needs it.

## Before leaving — one full run at home (~140 seconds)

Power the junction unit first (USB, 2 A charger preferred), then V1, V2, V3,
then the ambulance unit. Toggle ON, enter PIN **1111**. Check against the
sketch's own expected timeline:

| Time | What should happen |
|---|---|
| t = 0 | I1 MONITOR at once |
| t = 10 s | I1 PREPARE (yellow) — **V1 alerts** |
| t = 20 s | I2 MONITOR — **V2 alerts** (~10 s after V1) |
| t = 28 s | I1 ACTIVE (red), matrices scroll AMBULANCE PASSING |
| t = 45 s | I1 passage confirmed → RELEASE → NORMAL, V1 clears |
| t = 50 s | I2 PREPARE |
| t = 60 s | I3 MONITOR |
| t = 68 s | I2 ACTIVE (red) |
| t = 85 s | I2 passage → RELEASE → NORMAL, V2 clears |
| t = 90 s | I3 PREPARE |
| t = 108 s | I3 ACTIVE (red) |
| t = 125 s | I3 passage → RELEASE → NORMAL |
| t = 140 s | Run ends, all NORMAL |

**V3 must stay silent for the whole run** — that is its proof, not a fault.
If the full run passes once at home, do not change anything afterwards:
no re-upload, no rewiring, no "small improvement".

## Carry

- All five units: ambulance (ESP32-S3), Signal Controller with 3 traffic
  modules + 4 matrices, V1, V2, V3
- 2 A USB charger + cables for every unit, plus one spare cable
- The 28-page codes PDF (`AWARE_All_Five_Running_Codes_Explained.pdf`) —
  only your name in it, per your rule
- **Not** the 12 V battery pack: its buck output is still unmeasured, so it
  stays off the ESP32s until it is set to 5.0 V

## If something misbehaves in front of the mentor

1. Toggle OFF first — that is the fail-safe: everything returns to NORMAL
   and the run resets. Toggle ON + PIN 1111 restarts cleanly.
2. A dark OLED or matrix is most likely a friction contact (the proven main
   failure cause) or power — check seating and the charger before touching
   any wiring. Do not rewire live.
3. Wrong PIN three times means a 10-second lockout — wait it out, don't
   power-cycle in a panic.

## Say it before he asks (honest status)

- Random Forest: planned, not yet trained — the engine currently uses
  conventional ETA (distance / speed), thresholds 60 / 30 / 12 s.
- Vehicle advisories today are by pre-assignment (V1→I1, V2→I2, V3 separate
  road), proven as such. Placement-based targeted alert on a drawn board is
  the next design step — magnet spots vs camera still to be decided, and
  that is a good question to put to him.
- The ESP32-S3 replacing the Pi + old ambulance ESP32 still needs his
  formal confirmation — this visit is the moment to get it.
