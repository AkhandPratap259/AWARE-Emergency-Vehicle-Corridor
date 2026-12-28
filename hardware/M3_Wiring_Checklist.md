# AWARE — M3 step only (USB power test)

Prepared 17 Dec 2026. One step at a time: M3 alone first, M4 only after M3 is proven. The working 2-matrix setup and sketch stay untouched until you say go.

## On the table
- Junction unit (Signal Controller ESP32, I1/I2/I3, M1, M2) as it is now
- One spare LED matrix (this becomes M3)
- 5 jumper wires for M3: VCC, GND, DIN, CLK, CS
- 2 A phone charger + good USB cable for power (laptop USB port is marginal)
- Sketch: `AWARE_Signal_Controller_M3/AWARE_Signal_Controller_M3.ino`

## Wiring — power OFF first
1. Switch the junction unit OFF / unplug USB before touching any wire.
2. If a test-button wire is on GPIO 19, remove it — GPIO 19 is now M3 CS.
3. M3 VCC -> 3V3 (twist-join with the existing M1/M2 VCC wires, same as before)
4. M3 GND -> GND (twist-join with the existing GND wires)
5. M3 DIN -> GPIO 23 (same shared DIN wire as M1/M2 — straight to the ESP32, never from M2 DOUT)
6. M3 CLK -> GPIO 18 (same shared CLK wire as M1/M2)
7. M3 CS -> GPIO 19 (its own wire, nothing else on this pin)
8. M3 DOUT -> leave unconnected.
9. Read the printed labels on M3 before powering — wire by label, not by position. Send a photo if any label is unclear.

Nothing else moves: I1 25/26/27, I2 32/33/14, I3 22/21/13, M1 CS GPIO 5, M2 CS GPIO 4 stay exactly as proven.

## Test — in this order, stop at the first failure
1. Power from the 2 A charger. Upload the M3 sketch, Serial Monitor 115200.
2. Boot line must read: `AWARE SIGNAL CONTROLLER (DIRECT SPI, PARALLEL, 3 MATRICES, 2s re-init) — boot complete`
3. Self-test: each junction R, Y, G in turn, then all NORMAL.
4. `AWARE` should scroll across all three matrices as one 24-column display, entering from the right.
5. Send `t` in Serial Monitor: I1 PREPARE 1 s -> ACTIVE 15 s (matrices: AMBULANCE PASSING) -> RELEASE 8 s (CLEAR) -> NORMAL. This replaces the old GPIO 19 test button.
6. Watch the whole cycle for: ESP32 resets, flicker, dimming, or any matrix going dark. Any of these = power sag or a contact — stop and report which, do not add M4.
7. Run it a few minutes. The brief blank every ~2 s is the built-in re-init, same as M1/M2 — that is expected, not a fault.

## If it sags
- First try intensity 1 (one line in the sketch, ask me) before touching wiring.
- Battery pack stays out of this until its buck output is measured and set to 5.0 V — no multimeter yet, so do not connect it.

## What the sketch changed (verified by diff against the proven sketch)
- Matrix count 2 -> 3: CS pins {5, 4, 19}, display width 16 -> 24 columns, scroll start -24.
- Test button removed (GPIO 19 is M3 CS); same test cycle now starts with Serial `t`.
- Unchanged: junction pins, packet format, safety gate, stale 5 s / ACTIVE 45 s fallbacks, intensity 3, 2 s re-init.
- Not compile-tested here (no Arduino toolchain in this environment) — first compile is on your laptop; send me any error exactly as shown.
