# AWARE — Chunk 1 Starter: Simulator Core

Built from the final design locked 2026-11-14 (`AWARE_Roadmap.md`).
No hardware needed — runs on a laptop, standard library only.

## Run it

```bash
cd AWARE_Chunk1_Simulator
python3 simulator.py
```

It prints a summary and writes `aware_chunk1_run.csv` (one row per second:
ambulance position/speed, distance + ETA to I1/I2/I3, state per junction,
advisory per vehicle).

## What it already proves

- Full route completes with no manual input; states move
  I1 ACTIVE / I2 PREPARE / I3 MONITOR in sequence.
- Passage verification: PASSAGE_CONFIRMED only after the ambulance crosses
  the exit boundary (+25 m) for 3 consecutive updates, then
  ACTIVE → RELEASE → NORMAL.
- Targeted advisories: V1 gets IMMEDIATE at I1, V2 gets advance warning at
  I2, V3 (separate segment) gets NO ALERT throughout.
- Timeout/fallback: if ACTIVE lasts > 45 s without a passage, it releases
  to NORMAL and logs the fallback instead of falsely confirming passage.

## Decisions to pin down before Chunk 3 (from the roadmap)

1. **Simulator-to-Signal-Controller link — settled, no-RSU design locked 2026-11-19:** simulator + decision engine on laptop → Signal Controller ESP32
   via Wi-Fi (same hotspot, UDP/TCP socket); Signal Controller forwards via ESP-NOW to vehicles.
   No RSU, no Pi Zero 2 W. No USB serial link between units. The code is written so the link is a
   separate step, not baked into the state machine.
2. **Exact numbers — all in `config.json`, all DRAFT:** junctions at
   400 / 800 / 1,200 m; entry/exit boundary ±25 m; ETA thresholds
   MONITOR ≤ 60 s, PREPARE ≤ 30 s, ACTIVE ≤ 12 s; 3 consecutive updates
   for PASSAGE_CONFIRMED; 45 s ACTIVE timeout; cruise 10 m/s.
   None of these come from the synopsis — confirm or change them with
   your guide, then edit only `config.json`.
3. **ML train/test split (Chunk 2):** split by scenario, not by random rows.
   The simulator's conventional ETA (distance / speed) is Chunk 2's baseline.

## Honesty rules (same as the roadmap)

- Positions are **simulated**; real GNSS is a separate outdoor demo.
- ESP32-S3 CAM stays **optional only**; V2X is **V2X-ready**, not demonstrated. No Pi Camera, no RSU.
- Track A (simulation) results are never presented as real-world performance.

## Files

- `simulator.py` — the simulator + state machine + passage verification.
- `config.json` — every number in one place.
- `aware_chunk1_run.csv` — generated on each run.
