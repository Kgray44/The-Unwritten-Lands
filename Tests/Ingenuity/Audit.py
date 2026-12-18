"""Check one closed Unreal workshop run. Never infer success from process exit alone."""
from pathlib import Path
import math
import re
import struct
import sys
import zlib


def dynamic(text):
    markers = re.findall(r"INGENUITY motion ([^\r\n]*)", text)
    if markers not in ([], ["active"]):
        raise ValueError("ambiguous motion profile")
    return bool(markers)


def movement(text):
    samples = re.findall(r"INGENUITY MOTION ([^\r\n]+)", text)
    keys = ["gate_cm gate_fraction", "starting_rad_s", "tracer_cm rotor_J", "coasting_rad_s saw_rad_s"]
    if len(samples) != len(keys):
        raise ValueError("expected four mill motion samples")
    values = {}
    for sample, names in zip(samples, keys):
        items = [pair.partition("=") for pair in sample.split()]
        if [item[0] for item in items] != names.split():
            raise ValueError("unexpected motion sample")
        for name, _, value in items:
            values[name] = float(value)
    if not (all(math.isfinite(x) and x > 0 for x in values.values())
            and values["gate_fraction"] < 1 and abs(values["gate_cm"]-32*values["gate_fraction"]) < .01
            and values["tracer_cm"] < 92 and values["starting_rad_s"] < values["coasting_rad_s"]):
        raise ValueError("travel, startup, fill or coast")
    return values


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
    moving = dynamic(text)
    if moving:
        movement(text)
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
    lo, hi = (.45, .48) if moving else (.48, .53)
    require(lo < events["Lift"]["h_m"] < hi and events["Lift"]["gate"] == 4, "lift")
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
    if moving or "INGENUITY Preview parts=" in text or "INGENUITY board " in text or "IGE02-" in text:
        require("INGENUITY PortV1 binding=1 replay=1 mismatch=1 atomic=1 zero=1" in text, "single use")
        require(one(r"INGENUITY Preview parts=(\d+)") == "0", "preview changed machine")
        for name, wiring in zip(("Single","Series","Parallel","Trip","Free","Running","Float"), (1,2,3,4,3,3,3)):
            board = one(r"INGENUITY board " + name + r" (.+)")
            device = one(r"INGENUITY " + name + r" (parts=.+)")
            row = {k: float(v) for k, v in re.findall(r"(\w+)=(\S+)", device + " " + board)}
            require(all(math.isfinite(v) for v in row.values()) and row["layout"] == wiring and
                    abs(row["residual_J"]) < 1e-7, name)
            require(abs(row["volts"]*row["amps"]-row["a_W"]-row["b_W"]) < .0001, name+" terminal power")
            events[name] = row
        require(38 < events["Single"]["a_W"] < 40 and events["Single"]["b_W"] == 0, "one lamp")
        for name, lo, hi in (("Series",9,11),("Parallel",37,39)):
            r = events[name]
            require(lo < r["a_W"] == r["b_W"] < hi, name+" wiring")
        require(events["Trip"]["trip"] == 1 and events["Trip"]["amps"] == 0, "breaker")
        free = events["Free"]
        require(free["unloaded"] == 1 and free["gen_W"] == 0 and free["rad_s"] > 0 and
                free["cell_J"] < events["Parallel"]["cell_J"] and free["b_W"] > 0, "clutch")
        require(events["Running"]["gen_W"] > 0 and events["Running"]["unloaded"] == 0, "recouple")
        require("INGENUITY board Patch layout=1 " in text and "INGENUITY board Harness layout=2 " in text,
                "preview modified the active circuit")
        require(699.5 <= events["Float"]["upper_L"] <= 700 and events["Float"]["gate"] == 0 and
                events["Float"]["float"] == 1, "float")
        for i, key in enumerate(("AC","Wye","Delta")):
            row = {k:float(v) for k,v in re.findall(r"(\w+)=(\S+)",one("INGENUITY ac "+key+r" (.+)"))}
            require(0 < row["hz"] <= 60 and row["idle_dc"] == 1 and
                    0 < row["load_W"] <= row["kW_in"]*1000, key+" energy")
            require(abs(row["load_W"]-(1 if i == 0 else math.sqrt(3))*row["line_V"]*row["line_A"]) < .0001, key+" RMS")
            require(abs(row["line_V"]-row["branch_V"]*(math.sqrt(3) if i == 1 else 1)) < .00001, key+" topology")
            events[key] = row
        motor = {k:float(v) for k,v in re.findall(r"(\w+)=(\S+)",one(r"INGENUITY motor (.+)"))}
        require(all(math.isfinite(v) for v in motor.values()) and ("rotor_W" in motor) == moving,
                "motor motion profile")
        # A decelerating rotor can release work. Its signed rate of change
        # belongs on the output side exactly once, separate from shaft work.
        rotor = motor.get("rotor_W", 0.)
        require(0 < motor["Pa"] < 60000 and motor["heat_W"] >= 0 and motor["shaft_W"] > 0 and
                0 < motor["Nm"]*motor["rad_s"] <= motor["V"]*motor["A"] and
                abs(motor["V"]*motor["A"]-motor["heat_W"]-motor["shaft_W"]-rotor) < .0001, "motor balance")
        require(float(one(r"INGENUITY Impeller parts=.+pump_L_s=(\S+)")) < 0, "uphill pump")
        events["Impeller"] = motor
    return events


def checkpoint(text, root):
    actions = re.findall(r"INGENUITY checkpoint (\w+) bytes=(\d+)",text)
    if actions != [("write","136"),("read","136"),("read","136")]:
        raise ValueError("incomplete native checkpoint round trip")
    candidates = list(root.rglob("Mill-1541.igen"))
    if len(candidates)!=1 or candidates[0].stat().st_size!=136:
        raise ValueError("expected one private 136-byte checkpoint")
    data = candidates[0].read_bytes()
    header = b"IGEN\x05\x01" if dynamic(text) else b"IGEN\x03\x01"
    if (data[:6]!=header or zlib.crc32(data[:132])!=int.from_bytes(data[132:],"little") or
        struct.unpack_from("<8I",data,6)!=(0x49474501,1,1,1,0x42454e43,1,1,1) or
        data[38:44]!=bytes((4,4,3,1,0,19))):
        raise ValueError("checkpoint identity, CRC or controls")
    high, low, charge, speed = struct.unpack_from("<4d",data,44)
    if not (0.7<high<0.9 and abs(high+low-1)<1e-12 and 0<charge<1200 and 0<speed<=9):
        raise ValueError("checkpoint stores")
    return candidates[0]


def captures(root, stills, motion):
    # A motion frame and a named still may refer to the same screen.
    # Unreal accepts at most one screenshot request per frame.
    files = {p.stem:p for p in root.rglob("*.png")}
    sequences = list(range(20,1053,2))+list(range(1300,2451,2))
    if motion:
        missing = [i for i in sequences if f"Sequence-{i:03}" not in files]
        if missing:
            raise ValueError(f"Missing {len(missing)} frame(s) starting at {missing[0]}")
    if stills:
        even = {"Top":510, "Stall":944, "200":200, "230":230, "260":260}
        expected = ("Preview Build 185 200 215 230 245 260 Lift Top Charge Lamp Pump Saw Stall LowGear "
                    "Single Patch Series Harness Parallel Trip Free Running Float AC Wye Delta Impeller")
        for key in expected.split():
            stem = f"Sequence-{even[key]:03}" if motion and key in even else "Rig-"+key
            if stem not in files:
                raise ValueError(f"Missing still {stem}")
    for stem,path in files.items():
        if not stem.startswith(("Rig-","Sequence-")):
            continue
        with path.open("rb") as stream:
            hdr = stream.read(24)
        if hdr[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II",hdr[16:]) != (1280,720):
            raise ValueError(f"Unexpected image {path.name}")
    print("PASS Entry image headers and requested coverage",len(files), "images")


if __name__ == "__main__":
    events = audit(Path(sys.argv[1]).read_text(encoding="utf-8-sig", errors="replace"))
    if len(sys.argv)>2:
        captures(Path(sys.argv[2]),"stills" in sys.argv,"motion" in sys.argv)
        if Path(sys.argv[2]).name.startswith("IGE02-Review-"):
            checkpoint(Path(sys.argv[1]).read_text(encoding="utf-8-sig",errors="replace"),Path(sys.argv[2]))
    print("PASS Entry, fixed step, finite stores, hidden readers and", len(events), "ordered checkpoints")
