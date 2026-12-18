"""Check one closed Unreal workshop run. Never infer success from process exit alone."""
from pathlib import Path
import math
import re
import sys


def audit(text):
    def require(ok, name):
        if not ok:
            raise ValueError(name)

    def one(pattern):
        matches = re.findall(pattern, text)
        require(len(matches) == 1, pattern)
        return matches[0]

    require(not re.search(r"Fatal error:|Assertion failed:|Ensure condition failed:|INGENUITY .*FAIL", text), "runtime failure")
    require(one(r"INGENUITY route (\w+)") == "PASS", "route")
    require(abs(float(one(r"INGENUITY frame step ([\d.]+)")) - 1/60) < 1e-6, "60 Hz")
    mass, height, error = one(r"INGENUITY PortV1 mass_uL=(\d+) rise_m=(\S+) residual_J=(\S+)")
    require(int(mass) == 1_000_000_000 and .42 < float(height) < .44 and abs(float(error)) < 1e-7, "receipt")
    volume, released, available, shaft, useful, lost = map(float, one(
        r"INGENUITY work litres=(\S+) drop_J=(\S+) available_J=(\S+) shaft_J=(\S+) lift_J=(\S+) losses_J=(\S+)"))
    amount = volume / 1000
    require(0 < amount < .9 and 0 < useful <= shaft <= available <= released and lost >= 0, "work bounds")
    require(abs(9806.65 * amount * (2.3 - amount) - released) < 2e-5, "released head energy")
    require(abs(released - useful - lost) < 2e-6, "work and losses")
    require(abs(35 * 9.80665 * float(height) - useful) < .002, "crate potential")
    a, b, match = one(r"INGENUITY hidden one_J=(\S+) two_J=(\S+) matched=(\d+)")
    require(float(a) == float(b) > 0 and match == "1", "hidden state")
    prior = -1
    events = {}
    for key in ("Build", "185", "200", "215", "230", "245", "260", "Lift", "Top", "Charge",
                "Lamp", "Pump", "Saw", "Stall", "LowGear"):
        token = f"INGENUITY {key} parts="
        at = text.find(token)
        require(at > prior and text.count(token) == 1, key)
        prior = at
        line = text[at:].splitlines()[0]
        row = {k: float(v) for k, v in re.findall(r"(\w+)=(\S+)", line)}
        require(all(math.isfinite(v) for v in row.values()), f"{key} finite")
        require(abs(row["residual_J"]) < 1e-7 and 0 <= row["upper_L"] <= 1000, f"{key} closure")
        require(row["parts"] == (2 if key == "Build" else 4), f"{key} stage")
        events[key] = row
    lift = [events[k] for k in ("185", "200", "215", "230", "245", "260", "Lift", "Top")]
    require(all(y["h_m"] > x["h_m"] and y["upper_L"] < x["upper_L"]
                for x,y in zip(lift, lift[1:])), "moving load")
    require(.48 < events["Lift"]["h_m"] < .53 and events["Lift"]["gate"] == 4, "lift")
    require(events["Top"]["h_m"] == 1.5 and events["Top"]["rad_s"] == 0 and
            events["Charge"]["h_m"] == 1.5, "upper stop and ratchet")
    charge, lamp, pump, saw = [events[k] for k in ("Charge", "Lamp", "Pump", "Saw")]
    require([e["mode"] for e in (charge, lamp, pump, saw)] == [1, 2, 3, 4], "switch")
    require(charge["cell_J"] > lamp["cell_J"] > pump["cell_J"] > saw["cell_J"] >= 0, "depletion")
    require(lamp["gate"] == 0 and lamp["light_J"] > 20, "lamp")
    require(pump["pump_L_s"] < 0 and pump["upper_L"] > lamp["upper_L"], "pump")
    require(saw["saw_J"] > 20 and saw["pump_L_s"] == 0, "saw")
    require(events["Stall"]["rad_s"] == events["Stall"]["h_m"] == 0 and
            events["Stall"]["upper_L"] < 900 and events["LowGear"]["h_m"] > 0, "gear and stall")
    return events


if __name__ == "__main__":
    events = audit(Path(sys.argv[1]).read_text(encoding="utf-8-sig", errors="replace"))
    print("PASS Entry, fixed step, finite stores, hidden readers and", len(events), "ordered checkpoints")
