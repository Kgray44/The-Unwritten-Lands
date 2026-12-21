"""Fixed 24 Hz, fresh solo WorkshopReview. Print the BookRoute or check the actual log.
--resume checks a same-session F10 exit and re-entry only. Never claims a disk restore.
"""
import argparse
import math
from pathlib import Path
import re
import runpy


def route(resume=False, dual=False):
    if dual and resume:
        raise ValueError("Use a fresh board for the dual circuit")
    harness = Path(__file__).resolve().parents[1] / "Ingenuity" / "Workshop.py"
    events = []
    for event in runpy.run_path(str(harness))["route"]().split(","):
        if event.endswith(" BenchStarter"):
            break
        events.append(event)
    if not events[-1].endswith(" BenchFrame"):
        raise ValueError("Workshop entry changed")
    frame = int(events[-1].split(":")[0]) + 12

    def steps(names, gap=8):
        nonlocal frame
        for name in names.split():
            events.append(f"{frame}:Genesis.BookRoute Bench{name}")
            frame += gap

    def fit(stock, site, capture=False):
        steps(f"{stock} Pointer Hoist{site}")
        if capture:
            steps("Frame")
        steps("Pointer")

    def leads(pairs):
        steps("Wire")
        for pair in pairs.split():
            steps(f"Hoist{pair[:2]} Click Hoist{pair[2:]} Click Confirm")
        steps("Back")

    steps("HoistGuide Pointer Frame Starter")
    fit("TraySwitch", "Charge")
    fit("TrayBattery", "Pack", True)
    leads("G0A0 A1B0 B1G1")
    steps("HoistBX HoistEnergy HoistAX Pointer")
    frame += 24
    start = frame
    steps("Crank HoistBX")
    frame = start + 24*35
    steps("HoistEnergy Frame")
    frame = start + 24*(75 if dual else 60) - 8
    steps("HoistAX Pointer")
    frame += 24
    steps("Crank")
    frame += 56
    steps("HoistBX HoistEnergy Frame")
    for stock, site in (("TrayBearing", "Upper"), ("TrayShaft", "Input"), ("TrayMotor", "Motor"),
                        ("StockGear", "Small"), ("TrayBearing", "Lower"), ("TrayShaft", "Output"),
                        ("StockGear", "Large"), ("HoistTrayDrum", "Drum"), ("HoistTrayLoad", "Load"),
                        ("HoistTrayLimit", "Limit"), ("TraySwitch", "Run")):
        fit(stock, site, site in ("Large", "Load", "Limit"))
    if dual:
        fit("HoistTrayLimit", "Bed", True)
        for site in ("RiseBack", "FallFeed", "FallBack"):
            fit("TraySwitch", site)
        # U/V up feed/return, J/K down feed/return. D remains single-route Run.
        leads("B0U0 U1T0 T1M0 M1V1 V0B1 B0J0 J1F0 F1M1 M0K1 K0B1")
        def sample():
            steps("HoistQX HoistDual Frame")
        def toggle(key):
            steps(f"Hoist{key}X Pointer")
            steps("HoistQX")
        sample()
        for up in (True, False, True):
            feed, back = ("U", "V") if up else ("J", "K")
            toggle(back)
            toggle(feed)
            frame += 24*(22 if up else 12)
            sample()
            if not up:
                # Both lower handles still closed. No extra draw after bed contact.
                frame += 24*22
                sample()
            toggle(feed)
            toggle(back)
            frame += 48
            sample()
        steps("Exit")
        return ",".join(events)
    leads("B0D0 D1T0 T1M0 M1B1")
    steps("HoistQX HoistSample Frame HoistDX Pointer")
    frame += 24*22
    steps("HoistTX HoistSample Frame HoistDX Pointer")
    frame += 48
    steps("HoistQX HoistSample Frame")
    if resume:
        steps("Exit")
        frame += 48
        steps("Open Enter", 32)
    frame += 48
    steps("HoistQX HoistSample Frame")
    for wire in ("Feed", "Live", "Return"):
        steps(f"HoistCut{wire} Delete")
    leads("D1M1 M0B1")
    steps("HoistQX HoistSample HoistDX Pointer")
    frame += 24*22
    steps("HoistDX Pointer")
    frame += 48
    steps("HoistQX HoistSample Frame Exit")
    return ",".join(events)


def require(value, error):
    if not value:
        raise ValueError(error)


def verify_dual(store, lift):
    require(len(lift) == 8, "incomplete dual trial")
    ids = [int(x) for x in lift[0]["ids"].split(",")]
    require(len(ids) == len(set(ids)) == 14 and min(ids) > 0 and
            all(s["pack"] == ids[0] for s in store), "dual identity")
    require(all(s["ids"] == lift[0]["ids"] and s["binding"] == lift[0]["binding"] > 0 and
                s["wires"] == 13 for s in lift), "dual assembly changed")
    off, up, down = (0,0,0,0), (1,1,0,0), (0,0,1,1)
    require([tuple(s[k] for k in "uvdr") for s in lift] ==
            [off, up, off, down, down, off, up, off], "isolation or reversal")
    base, top, isolated, bed, waited, rest, again, end = lift
    require(math.isclose(base["joules"], store[2]["joules"], abs_tol=1.e-8) and
            base["joules"] > top["joules"] > bed["joules"] > again["joules"] > 0, "dual debit")
    for i, s in enumerate(lift):
        high = i in (1,2,6,7)
        require((s["top"], s["bed"]) == (int(high), int(not high)), "wrong roller")
        require(.379 <= s["height"] < .40 if high else s["height"] == 0, "dual height")
        require(abs(s["speed"]) < 1.e-7 and abs(s["amps"]) < 1.e-7 and s["tension"] >= 0 and
                math.isclose(s["lift"], 4.*9.81*s["height"], rel_tol=.001, abs_tol=1.e-7), "motion, current or work")
    for a, b in ((top, isolated), (bed, waited), (bed, rest), (again, end)):
        require(all(a[k] == b[k] for k in ("joules","height","spin")), "drain or creep at stop")
    return top, waited, end


def verify(text, resume=False, dual=False):
    require("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean session")
    marks = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    expected = route(resume, dual)
    require(",".join(f"{m[2]}:{m[1]}" for m in marks) == expected, "controls changed")
    accepted = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text)
    require(accepted == [(c, "1") for c in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)],
            "command refused or skipped")
    store, lift = [], []
    for i, m in enumerate(marks):
        name = m[1].split()[-1]
        if name not in ("BenchHoistDual" if dual else "BenchHoistSample", "BenchHoistEnergy"):
            continue
        chunk = text[m.end():marks[i+1].start()]
        samples = re.findall(r"BENCH_(STORE|HOIST|DUAL) ([^\r\n]+)", chunk)
        require(len(samples) == 1, "missing or duplicate measurement")
        kind, values = samples[0]
        require(kind == ("STORE" if name.endswith("Energy") else "DUAL" if dual else "HOIST"), "wrong measurement")
        fields = dict(re.findall(r"(\w+)=(\S+)", values))
        for key in fields:
            if key == "ids":
                continue
            fields[key] = int(fields[key]) if key == "binding" else float(fields[key])
            require(math.isfinite(fields[key]), "non-finite measurement")
        (store if kind == "STORE" else lift).append(fields)
    require(len(store) == 3 and len(lift) == (8 if dual else 6), "incomplete trial")
    require([(s["closed"], s["crank"]) for s in store] == [(0,0), (1,1), (0,0)], "charge controls")
    require(0 == store[0]["joules"] < store[1]["joules"] <= store[2]["joules"] and
            store[1]["amps"] > 0 and abs(store[2]["amps"]) < 1.e-7, "charge or isolation")
    if dual:
        return verify_dual(store, lift)
    ids = [int(x) for x in lift[0]["ids"].split(",")]
    require(len(ids) == len(set(ids)) == 8 and min(ids) > 0 and
            all(s["pack"] == ids[0] for s in store), "part identity")
    require(all(s["ids"] == lift[0]["ids"] and s["binding"] > 0 for s in lift), "rig replaced")
    require([(s["wires"], s["run"], s["pressed"]) for s in lift] ==
            [(7,0,0), (7,1,1), (7,0,1), (7,0,1), (6,0,1), (6,0,0)], "stop or polarity")
    base, hit, held, back, reversed_rig, down = lift
    require(base["height"] == down["height"] == 0 and hit["height"] >= .379 and
            math.isclose(base["joules"], store[2]["joules"], abs_tol=1.e-8) and
            base["joules"] > hit["joules"] > down["joules"] >= 0, "work or height")
    for s in lift:
        require(s["tension"] >= 0 and abs(s["speed"]) < 1.e-7 and
                math.isclose(s["lift"], 4.*9.81*s["height"], rel_tol=.001, abs_tol=1.e-7), "motion or lift energy")
    require(all(s[k] == held[k] for s in (hit, back, reversed_rig)
                for k in ("height", "spin", "joules")), "hold or wiring changed stored work")
    require(base["binding"] == hit["binding"] == held["binding"] and
            back["binding"] == reversed_rig["binding"] == down["binding"], "binding changed mid-edit")
    if not resume:
        require(held["binding"] == back["binding"], "unexpected re-entry")
    return held, back, down


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--resume", action="store_true")
    parser.add_argument("--dual", action="store_true")
    parser.add_argument("--check", type=Path)
    args = parser.parse_args()
    if args.check:
        print("PASS upper, powered bed, raised again" if args.dual else "PASS held, second observation, lowered",
              verify(args.check.read_text(errors="replace"), args.resume, args.dual))
    else:
        print(route(args.resume, args.dual))
