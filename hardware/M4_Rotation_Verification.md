# AWARE M4 fixed sketch — rotation verification (19 Dec 2026)

Sketch checked: `workspace/your_files/AWARE_Signal_Controller_M4_FIXED/AWARE_Signal_Controller_M4_FIXED.ino`
Diffed against the M4 sketch: only the CS order, the render transform, and the boot line changed. Junction pins I1 25/26/27, I2 32/33/14, I3 22/21/13, safety gate, fallbacks and intensity 3 untouched.

## Simulation
For every pixel in an 8x8 module (row 0 = top, col 0 = left):
- Sketch writes desired pixel (r, c) at software (7-c, r) — a 90° counter-clockwise pre-rotation.
- The breadboard mounting rotates the displayed image 90° clockwise, as reported 18 Dec: (r, c) -> (c, 7-r).
- Composed: (r, c) -> (7-c, r) -> (r, c). Identity for all 64 pixels, verified by script.

So with the tilt exactly as reported, AWARE should read upright after upload — no flip should be needed.

## Order check
CS array {4, 5, 19, 15} = M2, M1, M3, M4 left-to-right, matching the reported fixed order, on the assumption that order was stated facing the display.
Diagnosis if it looks wrong after upload:
- Upright letters but segments in wrong order -> the left-to-right assumption is reversed; only the CS array changes.
- Still tilted -> the mounting rotation differs from the report; only the render transform changes.
- Either way: no rewiring.
