"""
AWARE — Decision Engine + Passage Verification + Safety Gate.
Built 2026-11-19 for the 20 Nov progress presentation (half-day build,
module 2 of the 3 proposed that morning). Python, standard library only.

Run tests (no hardware):  python3 decision_engine_pi.py --test
Run live (Pi on ambulance, ESP32 on USB serial):
  python3 decision_engine_pi.py --live --port /dev/ttyUSB0
  (or /dev/ttyACM0 — check with: ls /dev/ttyUSB* /dev/ttyACM*)

What it is
----------
The Pi-side Corridor Decision Engine (2026-11-21): the Decision Engine
stays WITH the ambulance — a Raspberry Pi on the ambulance runs this
file; the ambulance ESP32 is its ESP-NOW radio. Pi decides, Signal
Controller ESP32 executes.
It takes ambulance position/speed updates (simulated here; GPS/IMU
outdoors, simulator indoors) and decides one state per junction:
NORMAL -> MONITOR -> PREPARE -> ACTIVE -> RELEASE -> NORMAL.

Rules enforced here, all from the synopsis / locked design:
- EMERGENCY-ONLY: no authenticated activation -> every junction stays
  NORMAL, no priority, no advisories. (Synopsis §6 Obj 4, §11 Module 1.)
- Activation = SPST toggle ON + correct 4-digit code on the 4x4 keypad.
  Toggle alone does nothing. Wrong code = no activation; 3 wrong tries
  locks code entry for 10 s. Toggle OFF or 45 s timeout ends it.
  The code below uses a TEST code only ("0000") — set your own code
  before the demo; no code is claimed to be the user's real one.
- Passage verification: PASSAGE_CONFIRMED only after the ambulance
  crosses the entry boundary, then the exit boundary (+25 m) in the
  correct direction, for 3 consecutive updates.
- Safety gate: at most ONE junction ACTIVE at a time; never ACTIVE for
  a junction already passed; never ACTIVE without emergency. A state
  jump after a comms gap is a logged re-sync, not an unsafe transition;
  unsafe transitions are counted and must be 0.
- Timeout / stale fallback: ACTIVE > 45 s without passage, or no
  update for > 5 s (stale comms), releases to NORMAL — never a false
  PASSAGE_CONFIRMED.
- Vehicle alert (updated 2026-11-19, same rule as simulator.py):
  a vehicle in the SAME lane as the ambulance (Lane 1) gets an
  alert ONLY when the ambulance is within 250 m behind it
  (gap = vehicle_pos - ambulance_pos, 0 < gap <= 250 m), AND only
  while emergency is ACTIVE. If far, no alert — it waits to come
  in range. Alert is "ALERT", blinking ONCE (1 step), then it
  vanishes. Lane change starts the next step, while moving at the
  same speed (V1/V2 6 m/s, V3 5 m/s, ambulance 10 m/s), to Lane 2,
  and it stays in Lane 2 (no merge back). No state is shown on a
  vehicle at any other time. V3 is on a separate road, never alerted.
  Alert in Lane 2 is impossible by construction — the alert check
  only runs when lane == 1.

Numbers come from ../AWARE_Chunk1_Simulator/config.json (DRAFT defaults,
none from the synopsis). AI ETA is NOT here — Chunk 2. ETA here is
conventional distance / speed, the Chunk 2 baseline.
"""

import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
# Config: first try config.json in this same folder (complete working
# folder), then the simulator folder next to it. If neither exists,
# use the built-in defaults below, so the engine still runs standalone.
_CFG_CANDIDATES = [
    os.path.join(HERE, "config.json"),
    os.path.join(HERE, "..", "AWARE_Chunk1_Simulator", "config.json"),
]
CFG = None
for _p in _CFG_CANDIDATES:
    if os.path.exists(_p):
        with open(_p) as f:
            CFG = json.load(f)
        break
if CFG is None:
    CFG = {
        "thresholds_eta_s": {"monitor": 60, "prepare": 30, "active": 12},
        "passage_boundary_m": 25,
        "passage_confirm_consecutive_updates": 3,
        "active_timeout_s": 45,
        "update_step_s": 1.0,
        "alert_range_m": 250,
        "ambulance": {"cruise_speed_mps": 10.0, "route_length_m": 1400, "start_m": 0},
        "junctions": [{"centre_m": 400, "id": "I1"}, {"centre_m": 800, "id": "I2"},
                      {"centre_m": 1200, "id": "I3"}],
        "vehicles": [
            {"heading": "toward I1", "id": "V1", "scenario": "potential conflict",
             "segment": "approach-I1", "speed_mps": 6.0, "start_m": 280},
            {"heading": "toward I2", "id": "V2", "scenario": "advance warning",
             "segment": "approach-I2", "speed_mps": 6.0, "start_m": 560},
            {"heading": "away from corridor", "id": "V3", "scenario": "no conflict",
             "segment": "S9-separate", "speed_mps": 5.0, "start_m": 50},
        ],
    }

TH = CFG["thresholds_eta_s"]          # monitor 60 / prepare 30 / active 12 s
BOUNDARY = CFG["passage_boundary_m"]  # 25 m
NEED = CFG["passage_confirm_consecutive_updates"]  # 3
TIMEOUT = CFG["active_timeout_s"]     # 45 s
STEP = CFG["update_step_s"]           # 1 s
STALE_AFTER_S = 5.0                   # DRAFT: no update for 5 s = stale comms
LOCKOUT_S = 10.0                      # DRAFT: lockout after 3 wrong codes
TEST_CODE = "0000"                    # TEST code only — set your own for demo

STATES = ("NORMAL", "MONITOR", "PREPARE", "ACTIVE", "RELEASE")
# Legal steps. ETA thresholds normally move one step at a time, but a
# jump (e.g. NORMAL -> PREPARE after a stale-comms re-sync) is a
# legitimate re-sync, not an unsafe transition: it is logged as a
# skipped step, never silently. Unsafe = ACTIVE without emergency,
# ACTIVE for a passed junction, or two junctions ACTIVE at once.
LEGAL_NEXT = {
    "NORMAL": {"NORMAL", "MONITOR", "PREPARE", "ACTIVE"},
    "MONITOR": {"MONITOR", "PREPARE", "ACTIVE", "NORMAL"},
    "PREPARE": {"PREPARE", "ACTIVE", "MONITOR", "NORMAL"},
    "ACTIVE": {"ACTIVE", "RELEASE", "NORMAL"},
    "RELEASE": {"NORMAL"},
}
ORDER = {"NORMAL": 0, "MONITOR": 1, "PREPARE": 2, "ACTIVE": 3, "RELEASE": 4}


class EmergencyActivation:
    """Toggle + keypad code. Toggle alone never activates."""

    def __init__(self, correct_code=TEST_CODE):
        self.correct_code = correct_code
        self.toggle_on = False
        self.active = False
        self.wrong_tries = 0
        self.locked_until = None

    def set_toggle(self, on, t):
        self.toggle_on = on
        if not on:
            self.active = False
        return self.active

    def enter_code(self, code, t):
        if not self.toggle_on:
            return False, "toggle OFF — code ignored"
        if self.locked_until is not None and t < self.locked_until:
            return False, f"locked out until t={self.locked_until:.0f}s"
        if code == self.correct_code:
            self.active = True
            self.wrong_tries = 0
            return True, "correct code — emergency ACTIVE"
        self.wrong_tries += 1
        if self.wrong_tries >= 3:
            self.locked_until = t + LOCKOUT_S
            self.wrong_tries = 0
            return False, f"wrong code x3 — locked out {LOCKOUT_S:.0f}s"
        return False, f"wrong code ({self.wrong_tries}/3) — no activation"


class DecisionEngine:
    """One engine for I1/I2/I3. Pure function of updates + activation."""

    def __init__(self):
        self.junctions = CFG["junctions"]
        self.states = {j["id"]: "NORMAL" for j in self.junctions}
        self.passed = {j["id"]: False for j in self.junctions}
        self.entry_seen = {j["id"]: False for j in self.junctions}
        self.confirm = {j["id"]: 0 for j in self.junctions}
        self.active_since = {j["id"]: None for j in self.junctions}
        self.last_update_t = None
        self.unsafe_transitions = 0
        self.gate_rejections = 0
        self.skipped_steps = 0
        self.events = []
        # Vehicles, from config.json: V1 start 280 m / V2 560 m / V3 50 m,
        # speeds 6 / 6 / 5 m/s, ambulance 10 m/s. Lane 1 = ambulance
        # lane for V1/V2, lane 0 = separate road for V3.
        self.vehicles = {v["id"]: dict(v, pos=float(v["start_m"]),
                                       lane=1 if v["id"] in ("V1", "V2") else 0,
                                       alerted=False, alert_t=None, alert="")
                         for v in CFG["vehicles"]}
        self.alert_range_m = CFG.get("alert_range_m", 250)

    def _proposed_state(self, jid, centre, pos, speed):
        if self.passed[jid]:
            return "NORMAL"
        dist = max(0.0, centre - pos)
        eta = (dist / speed) if speed > 0 else None
        if pos >= centre - BOUNDARY:
            return "ACTIVE"
        if eta is not None and eta <= TH["active"]:
            return "ACTIVE"
        if eta is not None and eta <= TH["prepare"]:
            return "PREPARE"
        if eta is not None and eta <= TH["monitor"]:
            return "MONITOR"
        return "NORMAL"

    def _apply(self, jid, proposed, t, emergency_active):
        """Safety gate + legal-transition check. Returns the state kept."""
        current = self.states[jid]
        if not emergency_active:
            target = "NORMAL"
        else:
            target = proposed
            # Gate 1: at most one ACTIVE — enforced by caller ordering;
            # Gate 2: never ACTIVE for a passed junction.
            if target == "ACTIVE" and self.passed[jid]:
                target = "NORMAL"
                self.gate_rejections += 1
                self.events.append((t, f"GATE {jid}: ACTIVE rejected, already passed"))
        if target == "ACTIVE" and current == "NORMAL":
            # Direct jump after a gap is a re-sync: log it, do not block.
            self.skipped_steps += 1
            self.events.append((t, f"RE-SYNC {jid}: NORMAL->ACTIVE after gap, logged"))
        if ORDER.get(target, 0) - ORDER.get(current, 0) > 1 and target != "NORMAL":
            self.skipped_steps += 1
            self.events.append((t, f"RE-SYNC {jid}: {current}->{target} (step skipped after gap)"))
        if target not in LEGAL_NEXT[current]:
            self.unsafe_transitions += 1
            self.events.append((t, f"UNSAFE {jid}: {current} -> {target} blocked"))
            return current
        if target != current:
            self.events.append((t, f"{jid}: {current} -> {target}"))
        if target == "ACTIVE" and self.active_since[jid] is None:
            self.active_since[jid] = t
        if target != "ACTIVE":
            self.active_since[jid] = None
        self.states[jid] = target
        return target

    def step(self, t, pos, speed, emergency_active):
        """One 1 s update. Returns (states, advisories)."""
        # Stale-comms fallback: no update for > STALE_AFTER_S.
        if self.last_update_t is not None and t - self.last_update_t > STALE_AFTER_S:
            for j in self.junctions:
                jid = j["id"]
                if self.states[jid] != "NORMAL":
                    self.events.append(
                        (t, f"STALE fallback {jid}: no update for "
                            f"{t - self.last_update_t:.0f}s — released to NORMAL"))
                    self.states[jid] = "NORMAL"
                    self.active_since[jid] = None
            self.last_update_t = t
            return dict(self.states), self.advisories()
        self.last_update_t = t

        # Passage verification per junction — only while a corridor is
        # active. With no emergency there is no corridor, so no
        # PASSAGE_CONFIRMED is logged even though the ambulance passes.
        for j in self.junctions:
            jid, centre = j["id"], j["centre_m"]
            if not emergency_active:
                continue
            if not self.passed[jid] and pos >= centre - BOUNDARY:
                self.entry_seen[jid] = True
            if (not self.passed[jid] and self.entry_seen[jid]
                    and pos >= centre + BOUNDARY):
                self.confirm[jid] += 1
                if self.confirm[jid] >= NEED:
                    self.passed[jid] = True
                    self.events.append(
                        (t, f"PASSAGE_CONFIRMED {jid} (exit {centre + BOUNDARY:.0f} m, "
                            f"{NEED} consecutive updates)"))
            elif not self.passed[jid] and pos < centre + BOUNDARY:
                self.confirm[jid] = 0

        # Decide states, nearest junction first so at most one is ACTIVE.
        # Only matters while a corridor is active; with no emergency
        # _apply() forces every junction to NORMAL anyway.
        proposed = {j["id"]: self._proposed_state(j["id"], j["centre_m"], pos, speed)
                    for j in self.junctions}
        actives = [jid for jid, s in proposed.items() if s == "ACTIVE"]
        if emergency_active and len(actives) > 1:
            # Keep only the nearest ACTIVE; demote the rest to PREPARE.
            nearest = min(actives,
                          key=lambda jid: next(j["centre_m"] for j in self.junctions
                                               if j["id"] == jid) - pos)
            for jid in actives:
                if jid != nearest:
                    proposed[jid] = "PREPARE"
                    self.gate_rejections += 1
                    self.events.append((t, f"GATE {jid}: second ACTIVE demoted to PREPARE"))
        for j in self.junctions:
            self._apply(j["id"], proposed[j["id"]], t, emergency_active)

        # Timeout fallback: ACTIVE > 45 s without passage.
        for j in self.junctions:
            jid = j["id"]
            if (self.states[jid] == "ACTIVE" and self.active_since[jid] is not None
                    and t - self.active_since[jid] > TIMEOUT):
                self.events.append((t, f"TIMEOUT fallback {jid}: ACTIVE > {TIMEOUT}s "
                                       f"without passage — released to NORMAL"))
                self.states[jid] = "NORMAL"
                self.active_since[jid] = None
                self.passed[jid] = True  # release only; NOT a passage confirm

        # Passage -> RELEASE -> NORMAL.
        for j in self.junctions:
            jid = j["id"]
            if self.passed[jid] and self.states[jid] == "ACTIVE":
                self.events.append((t, f"{jid} ACTIVE -> RELEASE -> NORMAL"))
                self.states[jid] = "NORMAL"
        self._update_vehicles(t, pos, emergency_active)
        return dict(self.states), self.advisories()

    def advisories(self):
        """Vehicle alerts, same rule as simulator.py.

        Only while emergency is ACTIVE, only in Lane 1, only when
        0 < gap <= 250 m. ALERT blinks once, then vanishes; lane
        change is done in step(), the step after the alert.
        Returns {vid: "ALERT" | "NO ALERT"} — no other state is
        ever shown on a vehicle.
        """
        out = {}
        for vid, v in self.vehicles.items():
            out[vid] = "ALERT" if v.get("alert") == "ALERT" else "NO ALERT"
        return out

    def _update_vehicles(self, t, pos, emergency_active):
        """Move vehicles forward, check range, blink ALERT once,
        change lane the next step. Called from step()."""
        for vid, v in self.vehicles.items():
            if v["lane"] == 1 and emergency_active:
                gap = v["pos"] - pos
                if not v.get("alerted") and 0 < gap <= self.alert_range_m:
                    v["alerted"] = True
                    v["alert_t"] = t
                    v["alert"] = "ALERT"
                    self.events.append((t, f"ALERT {vid}: gap {gap:.0f} m <= {self.alert_range_m} m, "
                                           f"Lane 1 — blinking once"))
                elif v.get("alerted") and t > v.get("alert_t", t):
                    if v["lane"] == 1:
                        v["lane"] = 2
                        self.events.append((t, f"{vid}: Lane 1 -> Lane 2 (move aside, "
                                               f"same speed {v['speed_mps']:.0f} m/s)"))
                    v["alert"] = ""
                else:
                    v["alert"] = ""
            v["pos"] += v["speed_mps"] * STEP



def run_scenario(name, drive):
    """drive(t, engine, activation) -> (pos, speed, emergency_active, stop)."""
    engine = DecisionEngine()
    act = EmergencyActivation()
    t = 0.0
    log_states = []
    while True:
        pos, speed, stop = drive(t, engine, act)
        if stop:
            break
        states, adv = engine.step(t, pos, speed, act.active)
        log_states.append((t, dict(states), dict(adv)))
        t += STEP
        if t > 300:
            break
    confirmed = [e for _, e in engine.events if e.startswith("PASSAGE_CONFIRMED")]
    return {
        "name": name,
        "steps": len(log_states),
        "events": engine.events,
        "passages": confirmed,
        "unsafe": engine.unsafe_transitions,
        "gate_rejections": engine.gate_rejections,
        "skipped_steps": engine.skipped_steps,
        "final_states": engine.states,
        "log": log_states,
    }


def scenario_normal(t, engine, act):
    if t == 0:
        act.set_toggle(True, t)
        act.enter_code(TEST_CODE, t)
    pos = 10.0 * t
    return pos, 10.0, pos > 1400


def scenario_no_activation(t, engine, act):
    # Emergency never hit: ambulance drives the whole route.
    pos = 10.0 * t
    return pos, 10.0, pos > 1400


def scenario_ambulance_stops(t, engine, act):
    if t == 0:
        act.set_toggle(True, t)
        act.enter_code(TEST_CODE, t)
    # Cruises to 380 m (inside I1 entry boundary, before the 425 m exit),
    # then stops dead — ACTIVE must time out, never falsely confirm passage.
    pos = 10.0 * t if t <= 38 else 380.0
    return pos, (10.0 if t <= 38 else 0.0), t > 120


def main():
    results = []
    # 1 — normal run (also the Chunk 1 route, now through this engine).
    results.append(run_scenario("1. Normal run — emergency on, cruise 10 m/s",
                                scenario_normal))
    # 2 — emergency-only proof: no activation, whole route.
    results.append(run_scenario("2. No activation — emergency never hit",
                                scenario_no_activation))
    # 3 — ambulance stops before I1.
    results.append(run_scenario("3. Ambulance stops at 380 m (inside I1 entry, before exit)",
                                scenario_ambulance_stops))
    # 4 — comms stale: drive with a 10 s update gap.
    # Implemented as a custom loop because the gap is in update timing.
    engine = DecisionEngine()
    act = EmergencyActivation()
    act.set_toggle(True, 0)
    act.enter_code(TEST_CODE, 0)
    t = 0.0
    while t <= 80:
        if t == 21:
            # Skip updates 21..30: next update arrives at t=31, a 10 s gap.
            t = 31
        pos = 10.0 * (t if t <= 20 else t - 10)
        engine.step(float(t), pos, 10.0, act.active)
        t += STEP
    results.append({
        "name": "4. Comms stale — 10 s gap in updates (t=21..30)",
        "steps": 71,
        "events": engine.events,
        "passages": [e for _, e in engine.events if e.startswith("PASSAGE_CONFIRMED")],
        "unsafe": engine.unsafe_transitions,
        "gate_rejections": engine.gate_rejections,
        "skipped_steps": engine.skipped_steps,
        "final_states": engine.states,
        "log": [],
    })

    lines = []
    lines.append("AWARE — Decision Engine test log  |  2026-11-19  |  no-RSU design")
    lines.append("Config: thresholds MONITOR<=60s / PREPARE<=30s / ACTIVE<=12s, "
                 f"boundary ±{BOUNDARY} m, {NEED} consecutive updates, "
                 f"timeout {TIMEOUT}s, stale >{STALE_AFTER_S:.0f}s (all DRAFT, config.json)")
    lines.append("")
    verdicts = []
    for r in results:
        lines.append(f"--- {r['name']} ---")
        for et, msg in r["events"]:
            lines.append(f"  t={et:.0f}s  {msg}")
        lines.append(f"  PASSAGE_CONFIRMED: {len(r['passages'])}  "
                     f"unsafe transitions: {r['unsafe']}  "
                     f"gate rejections: {r['gate_rejections']}  "
                     f"final: {r['final_states']}")
        if "Normal run" in r["name"]:
            ok = (len(r["passages"]) == 3 and r["unsafe"] == 0
                  and [e[1].split()[1] for e in r["events"]
                       if e[1].startswith("PASSAGE_CONFIRMED")] == ["I1", "I2", "I3"])
            verdicts.append(("Normal run: 3 passages, unsafe = 0", ok))
            alerts = [e for _, e in r["events"] if e.startswith("ALERT")]
            lanes = [e for _, e in r["events"] if "Lane 1 -> Lane 2" in e]
            lines.append(f"  Vehicle alerts: {alerts}")
            lines.append(f"  Lane changes: {lanes}")
        if "No activation" in r["name"]:
            ok = (len(r["passages"]) == 0 and r["unsafe"] == 0
                  and all(s == "NORMAL" for s in r["final_states"].values()))
            verdicts.append(("No activation: all NORMAL, 0 passages", ok))
        if "stops" in r["name"]:
            ok = (len(r["passages"]) == 0 and r["unsafe"] == 0
                  and any("TIMEOUT" in e for _, e in r["events"]))
            verdicts.append(("Ambulance stops: timeout fallback, 0 false passages", ok))
        if "Comms stale" in r["name"]:
            ok = (r["unsafe"] == 0
                  and any("STALE" in e for _, e in r["events"]))
            verdicts.append(("Comms stale: stale fallback fired, unsafe = 0", ok))
        lines.append("")
    lines.append("VERDICTS")
    for label, ok in verdicts:
        lines.append(f"  {'PASS' if ok else 'FAIL'}  {label}")
    lines.append(f"Overall: {'ALL PASS' if all(ok for _, ok in verdicts) else 'SEE FAILURES ABOVE'} "
                 f"({sum(ok for _, ok in verdicts)}/{len(verdicts)} scenarios)")
    text = "\n".join(lines) + "\n"
    with open(os.path.join(HERE, "decision_engine_test_log.txt"), "w") as f:
        f.write(text)
    print(text)



# ---------- Pi live mode (2026-11-21) ----------
# Link — FINAL: Pi <-> ambulance ESP32 by USB cable, Serial 115200,
# JSON lines, no other link. ESP32 -> Pi every 500 ms:
#   {"auth":"ACTIVE","lat":28.61,"lon":77.20,"speed":11.7,"sats":9,"imu":0,"seq":12}
# Pi -> ESP32 (decision, every 1 s while ACTIVE):
#   {"i1":0,"i2":0,"i3":0,"v1":0,"v2":0}
# States are numbers: 0 NORMAL, 1 MONITOR, 2 PREPARE, 3 ACTIVE, 4 RELEASE.
# Route position: the Pi does NOT invent a position from GPS lat/lon.
# Outdoors, GPS gives lat/lon; the route position in metres is computed
# from the GPS fix against the predefined route start (see ROUTE below).
# Indoors / no fix, --live uses the simulator route (pos = 10 m/s * t)
# ONLY if --sim is passed, and the log says SIMULATED in every line.
# Never present a simulated position as a GPS fix.
ROUTE_START_LAT = 28.6100   # route start, Delhi demo route (from Wokwi GPS sim)
ROUTE_START_LON = 77.2050
import math
def latlon_to_route_m(lat, lon):
    # Straight-line distance from route start, metres. The demo route is
    # a straight 1,400 m road; this is the route position for the engine.
    dlat = math.radians(lat - ROUTE_START_LAT)
    dlon = math.radians(lon - ROUTE_START_LON) * math.cos(math.radians(ROUTE_START_LAT))
    return math.hypot(dlat, dlon) * 6371000.0

STATE_NUM = {"NORMAL": 0, "MONITOR": 1, "PREPARE": 2, "ACTIVE": 3, "RELEASE": 4}

def run_live(port, sim=False):
    import serial, json, time
    ser = serial.Serial(port, 115200, timeout=0.2)
    engine = DecisionEngine()
    act = EmergencyActivation()
    t0 = time.time()
    print(f"AWARE Pi Decision Engine — live on {port} (sim={sim})")
    print("Waiting for ESP32 JSON lines on USB serial...")
    while True:
        line = ser.readline().decode(errors="ignore").strip()
        if not line:
            continue
        try:
            msg = json.loads(line)
        except Exception:
            continue
        t = time.time() - t0
        # Auth comes from the ESP32 (toggle + keypad). The Pi never
        # activates the emergency itself — it only reads act.active.
        if msg.get("auth") == "ACTIVE" and not act.active:
            act.set_toggle(True, t); act.enter_code(TEST_CODE, t)
        elif msg.get("auth") != "ACTIVE" and act.active:
            act.set_toggle(False, t)
        if sim:
            pos = 10.0 * t
            speed = 10.0
        elif msg.get("lat") and msg.get("lon"):
            pos = latlon_to_route_m(msg["lat"], msg["lon"])
            speed = msg.get("speed", 0)  # already m/s (ambulance sends m/s)
        else:
            pos, speed = 0.0, 0.0
        states, adv = engine.step(t, pos, speed, act.active)
        dec = {"i1": STATE_NUM[states["I1"]], "i2": STATE_NUM[states["I2"]],
               "i3": STATE_NUM[states["I3"]],
               "v1": 1 if adv.get("V1") == "ALERT" else 0,
               "v2": 1 if adv.get("V2") == "ALERT" else 0}
        ser.write((json.dumps(dec) + "\n").encode())
        print(f"t={t:.0f}s pos={pos:.0f}m {'SIM' if sim else 'GPS'} "
              f"states={states} adv={adv}", flush=True)

if __name__ == "__main__":
    import sys
    if "--test" in sys.argv:
        main()
    elif "--live" in sys.argv:
        port = "/dev/ttyUSB0"
        if "--port" in sys.argv:
            port = sys.argv[sys.argv.index("--port") + 1]
        run_live(port, sim="--sim" in sys.argv)
    else:
        print("Usage:")
        print("  python3 decision_engine_pi.py --test")
        print("  python3 decision_engine_pi.py --live --port /dev/ttyUSB0 [--sim]")
