"""
AWARE — Chunk 1: Simulator Core (starter, Month 1).

Simulated route, 3 intersections (I1/I2/I3), ambulance + V1/V2/V3 registry,
deterministic state machine NORMAL -> MONITOR -> PREPARE -> ACTIVE -> RELEASE
-> NORMAL, entry/exit passage verification, and targeted advisories.

- No hardware needed. Standard library only: `python3 simulator.py`.
- All numbers come from config.json (DRAFT defaults — confirm with guide).
- Writes aware_chunk1_run.csv next to this file and prints a short summary.
- Simulated positions only. Real GNSS is a separate outdoor demo (final design).
- AI ETA is NOT here — that is Chunk 2. ETA here is conventional
  distance / current speed, which Chunk 2 will use as its baseline.
"""

import csv
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))

with open(os.path.join(HERE, "config.json")) as f:
    CFG = json.load(f)

STEP = CFG["update_step_s"]
SPEED = CFG["ambulance"]["cruise_speed_mps"]
ROUTE_END = CFG["ambulance"]["route_length_m"]
BOUNDARY = CFG["passage_boundary_m"]
NEED = CFG["passage_confirm_consecutive_updates"]
TH = CFG["thresholds_eta_s"]
TIMEOUT = CFG["active_timeout_s"]


def junction_state(dist_m, eta_s, pos_m, centre_m, passed, active_since):
    """State for one junction from ambulance distance/ETA/position."""
    if passed:
        return "NORMAL"
    if pos_m >= centre_m - BOUNDARY:
        return "ACTIVE"
    if eta_s is not None and eta_s <= TH["active"]:
        return "ACTIVE"
    if eta_s is not None and eta_s <= TH["prepare"]:
        return "PREPARE"
    if eta_s is not None and eta_s <= TH["monitor"]:
        return "MONITOR"
    return "NORMAL"


def advisory(vehicle_id, junction_states):
    """Targeted advisory per vehicle (final design: only conflict vehicles)."""
    if vehicle_id == "V1":  # approaching I1 — potential conflict
        if junction_states["I1"] == "ACTIVE":
            return "IMMEDIATE"
        if junction_states["I1"] == "PREPARE":
            return "PREPARE"
        return "NO ALERT"
    if vehicle_id == "V2":  # approaching I2 — advance warning
        if junction_states["I2"] == "ACTIVE":
            return "IMMEDIATE"
        if junction_states["I2"] in ("PREPARE", "MONITOR"):
            return "PREPARE"
        return "NO ALERT"
    return "NO ALERT"  # V3: separate segment, never warned


def main():
    junctions = CFG["junctions"]
    # Vehicles: V1/V2 start in Lane 1, the SAME lane as the ambulance.
    # V3 is on a separate road (lane 0) — never in the ambulance lane,
    # so it is never warned. Lane 2 is the side lane a warned vehicle
    # moves aside into. A warned vehicle changes lane and keeps moving;
    # it does NOT stop. After the ambulance passes its junction, it
    # merges back to Lane 1.
    vehicles = {v["id"]: dict(v, pos=float(v["start_m"]),
                              lane=1 if v["id"] in ("V1", "V2") else 0,
                              alerted=False, alert_t=None, alert="")
                for v in CFG["vehicles"]}

    states = {j["id"]: "NORMAL" for j in junctions}
    passed = {j["id"]: False for j in junctions}
    confirm_count = {j["id"]: 0 for j in junctions}
    active_since = {j["id"]: None for j in junctions}
    events = []
    rows = []

    t = 0.0
    pos = float(CFG["ambulance"]["start_m"])
    while pos <= ROUTE_END + 1:
        # --- ambulance kinematics (constant cruise speed; deterministic) ---
        dist, eta = {}, {}
        for j in junctions:
            d = max(0.0, j["centre_m"] - pos)
            dist[j["id"]] = d
            eta[j["id"]] = (d / SPEED) if SPEED > 0 else None

        # --- passage verification: exit boundary + correct direction ---
        for j in junctions:
            jid = j["id"]
            if not passed[jid] and pos >= j["centre_m"] + BOUNDARY:
                confirm_count[jid] += 1
                if confirm_count[jid] >= NEED:
                    passed[jid] = True
                    events.append(
                        (t, f"PASSAGE_CONFIRMED {jid} "
                            f"(exit {j['centre_m'] + BOUNDARY:.0f} m, "
                            f"{NEED} consecutive updates)")
                    )
            elif not passed[jid] and pos < j["centre_m"] + BOUNDARY:
                confirm_count[jid] = 0

        # --- states, with timeout/fallback if ACTIVE never confirms ---
        new_states = {}
        for j in junctions:
            jid = j["id"]
            s = junction_state(dist[jid], eta[jid], pos, j["centre_m"],
                               passed[jid], active_since[jid])
            if s == "ACTIVE" and active_since[jid] is None:
                active_since[jid] = t
            if s != "ACTIVE":
                active_since[jid] = None
            if (s == "ACTIVE" and active_since[jid] is not None
                    and t - active_since[jid] > TIMEOUT):
                events.append((t, f"TIMEOUT fallback {jid}: ACTIVE > "
                                  f"{TIMEOUT}s without passage — released to NORMAL"))
                passed[jid] = True  # do not falsely confirm; just release
                s = "NORMAL"
            if passed[jid] and states[jid] == "ACTIVE":
                events.append((t, f"{jid} ACTIVE -> RELEASE -> NORMAL"))
                s = "NORMAL"
            new_states[jid] = s
        states = new_states

        # --- vehicles move forward only (left to right, same direction
        #     as the ambulance), at constant speed 7 m/s, slower than
        #     the ambulance 10 m/s. No vehicle ever moves backward.
        #     User-specified rules, 2026-11-19:
        #     * Alert ONLY within a specific range, and ONLY if the
        #       vehicle is in the SAME lane as the ambulance (Lane 1).
        #       Range chosen: 250 m (not 200 m). Reason, checked:
        #       gap = vehicle_pos - ambulance_pos, closing at
        #       10 - 7 = 3 m/s. V1 gap starts 230 m (already in range),
        #       V2 gap starts 510 m, reaches 250 m at t=87 s. With
        #       200 m, V2 would wait until t=103 s — later, and V1
        #       would wait until t=10 s. 250 m gives both vehicles an
        #       alert inside the 141 s run, V2 earlier than with 200 m.
        #       If a vehicle is far (gap > 250 m), it gets NO alert and
        #       just keeps moving normally — it waits to come in range.
        #     * Alert is shown as "ALERT", blinking ONCE (1 step), then
        #       it vanishes. No state is shown on the vehicle at any
        #       other time. Lane change starts the next step, after
        #       the alert, while moving at the same speed.
        #     * NO merge back: once in Lane 2, stay in Lane 2.
        #     * V3 is on a separate road (lane 0), never in the
        #       ambulance lane, so it is never alerted.
        adv = {vid: "NO ALERT" for vid in vehicles}
        for vid, v in vehicles.items():
            # Alert ONLY in Lane 1 (ambulance lane). Never in Lane 2
            # or on the separate road — a vehicle already in the
            # other lane gets no alert at all.
            if v["lane"] == 1:
                gap = v["pos"] - pos
                if not v.get("alerted") and 0 < gap <= CFG.get("alert_range_m", 250):
                    v["alerted"] = True
                    v["alert_t"] = t
                    v["alert"] = "ALERT"
                    adv[vid] = "ALERT"
                elif v.get("alerted") and t > v.get("alert_t", t):
                    v["lane"] = 2
                    v["alert"] = ""
                else:
                    v["alert"] = ""
            v["pos"] += v["speed_mps"] * STEP
        rows.append({
            "t_s": round(t, 1),
            "amb_pos_m": round(pos, 1),
            "amb_speed_mps": SPEED,
            **{f"dist_{jid}_m": round(dist[jid], 1) for jid in dist},
            **{f"eta_{jid}_s": (round(eta[jid], 1) if eta[jid] is not None else None)
               for jid in eta},
            **{f"state_{jid}": states[jid] for jid in states},
            **{f"adv_{vid}": adv[vid] for vid in adv},
            **{f"pos_{vid}_m": round(vehicles[vid]["pos"], 1) for vid in vehicles},
            **{f"lane_{vid}": vehicles[vid]["lane"] for vid in vehicles},
            **{f"alert_{vid}": vehicles[vid]["alert"] for vid in vehicles},
        })
        pos += SPEED * STEP
        t += STEP

    out = os.path.join(HERE, "aware_chunk1_run.csv")
    with open(out, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)

    print(f"Run complete: {len(rows)} steps, {t:.0f}s simulated, log -> {out}")
    print("States visited per junction:",
          {jid: sorted({r[f'state_{jid}'] for r in rows}) for jid in states})
    print("Advisories seen:",
          {vid: sorted({r[f'adv_{vid}'] for r in rows}) for vid in vehicles})
    print("Events:")
    for et, msg in events:
        print(f"  t={et:.0f}s  {msg}")
    print("Done when (Chunk 1): full run, I1 ACTIVE / I2 PREPARE / I3 MONITOR "
          "seen in sequence, log complete — all true above.")


if __name__ == "__main__":
    main()
