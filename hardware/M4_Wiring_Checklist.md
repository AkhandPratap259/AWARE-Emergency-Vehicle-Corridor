# M4 wiring checklist — only after M3 passes on the junction

Prepared 18 Dec 2026. Do not start this until M3 with M1+M2 has passed on the junction unit: AWARE across 24 columns, Serial `t` cycle clean, no resets, flicker, dimming, or dark matrix on the 2 A charger. Both new matrices already passed alone on the spare ESP32 on 18 Dec.

Sketch: `AWARE_Signal_Controller_M4/AWARE_Signal_Controller_M4.ino`
Derived from the M3 sketch; only matrix count changed — CS pins 5/4/19/**15**, display 24→32 columns. Junction pins, safety gate, fallbacks, intensity 3 unchanged. Not compile-tested here; first compile is on your laptop, board **ESP32 Dev Module**, Serial 115200.

## Wiring — junction power OFF first
1. M4 **VCC → 3V3**, twist-joined with existing matrix VCC wires
2. M4 **GND → GND**, twist-joined with existing GND wires
3. M4 **DIN → GPIO 23**, same shared wire as M1/M2/M3 — straight to ESP32, never from M3 DOUT
4. M4 **CLK → GPIO 18**, same shared wire
5. M4 **CS → GPIO 15**, its own wire, nothing else on this pin
6. M4 **DOUT → unconnected**

Nothing else moves: I1 25/26/27, I2 32/33/14, I3 22/21/13, M1 CS 5, M2 CS 4, M3 CS 19. Wire by printed labels.

## Test — in order, stop at first failure
1. Power from a **2 A charger**, upload the M4 sketch
2. Boot line: `AWARE SIGNAL CONTROLLER (DIRECT SPI, PARALLEL, 4 MATRICES, 2s re-init) — boot complete`
3. Self-test R/Y/G each junction, then all NORMAL
4. **AWARE** scrolls across all four matrices as one 32-column display
5. Send **t** in Serial Monitor: I1 PREPARE → ACTIVE with AMBULANCE PASSING → RELEASE CLEAR → NORMAL
6. Watch for resets, flicker, dimming, dark matrix — any of these is power sag or a contact; stop and report which. Brief blank every ~2 s is the built-in re-init, expected.

If four matrices sag on USB: options are intensity 1, or the battery pack once its buck output is measured and set to 5.0 V — never connect it unmeasured.
