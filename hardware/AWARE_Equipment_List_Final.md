# AWARE — Final Equipment List (no-RSU design, locked 2026-11-19)

No Roadside Unit / RSU, no Raspberry Pi Zero 2 W, no Pi Camera. Laptop is the decision engine; one ESP32 is the Signal Controller.

- ESP32 development board — 5 (1 ambulance + 1 signal controller + 3 vehicles)
- GPS/GNSS module — 1 (ambulance only)
- IMU module — 1 (MPU6050, ambulance only)
- OLED display — 3 (1 per vehicle V1/V2/V3; 4th purchased is spare)
- LED matrix module — 1 (signal controller; 2nd purchased is spare)
- Traffic Light Module — 9 (as purchased; use 3 per junction if 1-colour each, or 1 per junction + spares if 3-in-1 — check module type first)
- ESP32-S3 CAM — 1 (optional only, replaces Pi Camera; not core)
- Membrane keypad, 4x4 — 1 (ambulance, IN HAND — received 2026-11-19: secret code for authenticated emergency activation)
- Toggle switch, SPST — 1 (ambulance, IN HAND — received 2026-11-19: latching switch to initiate / end emergency)
- Jumper wire, 80 pcs — 1 set (as purchased)
- Micro-USB cables — 5 (1 per ESP32)
- Breadboards, 830 pt — 4 (as purchased)
- Battery pack — 1 (as purchased; other units powered by laptop USB / phone chargers)
- Laptop — 1 (runs simulator + decision engine + safety gate; not counted in hardware purchase)

Removed from the 2026-11-17 list: Raspberry Pi Zero 2 W, Pi Camera, Pi Camera ribbon cable, microSD card, separate 220 ohm resistors (traffic light modules have built-in resistors).
