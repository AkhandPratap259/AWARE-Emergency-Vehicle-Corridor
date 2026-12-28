# AWARE — Demo Board Build Sheet
B.Tech Final-Year Project • Rajkiya Engineering College Azamgarh
Prepared 2026-11-16, after the user's question "where will the setup be placed in demonstration — cardboard or anything else?"

## Decision (from the side-chat answer, 2026-11-16 09:30 IST)
- **Final demo: plywood or MDF, 3–4 mm, about 120 × 60 cm (4 ft × 2 ft), on a flat lab table.** Stable, holds screws/glue for LED holders and breadboards, survives carrying to the lab.
- **First test: foam board / sunboard, 5 mm.** Light, easy to cut, much sturdier than cardboard, cheap.
- **Cardboard: no for the final demo.** It bends, sags under breadboards, LEDs come loose, and it looks weak in a viva.
- **Acrylic: no.** Costly, slippery, hard to drill — not worth it.
- The board is only the display. The real 1,400 m route lives in the Python simulator on the laptop beside the board. The toy ambulance and vehicles do **not** need to actually drive — their positions are simulated, and the LEDs and OLEDs show what is happening.

## Top-view layout — proposed, to confirm (not from the synopsis)
Board 120 cm wide (left → right) × 60 cm tall. All positions below are a proposal derived from the simulator's draft numbers (route 1,400 m; junctions at 400 / 800 / 1,200 m), so they change if those numbers change.

Scale: usable road 5 cm → 115 cm = 110 cm for 1,400 m, so **1 cm on the board ≈ 12.7 m simulated**.

| Item | Position on the board |
|---|---|
| Main road | Horizontal strip, 12 cm wide, centre line at 30 cm from the top edge (y = 24–36 cm). Black tape or black chart paper; white/yellow tape for lane markings. |
| Ambulance start | Left end of the road, x ≈ 5 cm. Toy ambulance model with its ESP32 + GPS/IMU mounted on it. |
| I1 | x ≈ 36 cm (400 m simulated) |
| I2 | x ≈ 68 cm (800 m simulated) |
| I3 | x ≈ 99 cm (1,200 m simulated) |
| Route end | x ≈ 115 cm |
| Entry/exit boundary at each junction | Yellow tape band **4 cm wide** centred on the junction (±25 m simulated ≈ ±2 cm on the board). Note: this is tight — mark it with tape, not with a physical barrier. |
| Traffic LEDs (3 per junction) | Small cluster just above the road (north side) at each junction, so they are visible and do not block the road. 9 LEDs total. |
| V1 (potential conflict at I1) | On the main road just before I1, x ≈ 25 cm, with its ESP32 + OLED. |
| V2 (advance warning at I2) | On the main road just before I2, x ≈ 57 cm, with its ESP32 + OLED. |
| V3 (no conflict) | **Off the main road** — on a separate side spur along the bottom edge, e.g. x ≈ 80 cm, y ≈ 48 cm, with its ESP32 + OLED. This is what makes "V3 gets nothing" visible. |
| Signal Controller (ESP32 + LED matrix) — no RSU, no Pi (locked 2026-11-19) | Top edge, centre, x ≈ 60 cm, y ≈ 5–12 cm, LED matrix facing the audience (front edge). |
| Laptop (simulator + decision engine) | Beside the board on the table, not on it. Wi-Fi to the Signal Controller ESP32; ESP-NOW from the Signal Controller to the other ESP32s. No data cable between units. |
| Power | USB supplies / power banks beside or under the board, cables routed off the back edge — keep them off the road strip. |

## Shopping list — board only (electronics are already in the equipment-list PDF / BOM)
| Item | Qty | Notes |
|---|---|---|
| Plywood or MDF, 3–4 mm, cut to 120 × 60 cm | 1 | Ask a local timber shop to cut it — do not buy a full 8 × 4 ft branded sheet for this. |
| Foam board / sunboard, 5 mm (test version) | 1 | A2 / ~100 × 75 cm is enough for a first test layout. |
| Black electrical tape or black chart paper | 1 roll / 1 sheet | Road surface. |
| White + yellow tape (thin) | 1 roll each | Lane markings; yellow for the ±25 m boundary bands. |
| Toy car / small vehicle models | 3 | For V1, V2, V3 — flat tops help mount an ESP32 + OLED. |
| Toy ambulance model | 1 | For the ambulance ESP32 + GPS/IMU. |
| Printed labels / markers | 1 set | I1, I2, I3, V1, V2, V3, junction states. |
| Double-sided tape / hot glue / small screws | as needed | Fix LED holders and breadboards to the plywood; glue only for the foam-board test. |

## Indicative board cost — not a quote
Prices below are indicative ranges from web guides checked 2026-11-16, and a local Azamgarh timber/stationery shop is likely to differ — check there first.
- Plywood 4 mm, branded guides: about ₹45–70 per sq ft (Greenply price guides). A 120 × 60 cm piece is 8 sq ft, so roughly **₹360–560 before cutting** at those rates; an unbranded cut piece from a local shop is usually less.
- Foam/sunboard 5 mm: about ₹200–400 for a ~100 × 75 cm sheet in market guides; an A3 pack of 2 (5 mm) was listed at ₹429 on Amazon.in; a full 8 × 4 ft 5 mm sunboard sheet was listed at ₹650 in a trade price list.
- **Board-only extra, excluding all electronics: roughly ₹500–1,000** for plywood + tape + labels, plus whatever the 4 toy models cost. The electronics total is unchanged: core ~₹5,600–8,400, all-in ~₹8,500–12,900 (BOM, Oct 2026 prices).

Sources: Greenply plywood price guides (https://www.greenply.com/blogs/greenply-plywood-price-guide-in-india-thickness-and-grade-wise-chart and https://www.greenply.com/blogs/greenply-plywood-per-square-feet-rate-latest-price-guide-for-all-grades); foam-board market guide (https://www.justdial.com/india/Foam-Board-Wholesalers); Amazon.in Lakeer A3 5 mm pack of 2, ₹429 (https://www.amazon.in/dp/B0BRXZ2QLX/ref=cm_sw_r_cso_cp_apan_dp_47ZD64D2QKCXWNB1FD03).

## Build order
1. Test layout first on foam board: tape the road, mark I1/I2/I3 at 36 / 68 / 99 cm, place the models, check the laptop + LEDs are all visible from the front.
2. Only then rebuild the same layout on plywood: screw/glue LED holders and breadboards down, tape or paint the road on it.
3. Do a full run on the board with the simulator: I1 ACTIVE → passage → RELEASE → NORMAL, V1 gets the advisory, V3 gets nothing.
4. Re-run it twice in a row without manual fixes before the viva (Chunk 6 definition of done).

## What this sheet does not decide
- The simulator numbers (junctions 400/800/1,200 m, ±25 m boundary, 60/30/12 s thresholds, 3 consecutive updates, 45 s timeout) are still **draft defaults in config.json only** — none come from the synopsis. If the user pins different numbers, the cm positions above move with them.
- The simulator-to-Signal-Controller link is **Wi-Fi** (user requirement 2026-11-16), not USB serial. No RSU, no Pi — design locked 2026-11-19.
- Hardware purchased 2026-11-18 (invoice 010, ₹6,926.60): 5× ESP32, 9× Traffic Light Modules, 4× OLED, 2× LED matrix, GPS, MPU6050, 4× breadboard, 80 jumper wires, 5 cables, 1 battery pack, 1× ESP32-S3 CAM (optional). Keypad + toggle switch ordering 2026-11-19.
