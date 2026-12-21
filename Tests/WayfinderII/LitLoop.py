"""One fresh Windward BookRoute. Requires the FieldCircuit editor observations."""
from pathlib import Path
import math
import re
import runpy


def route(case="lit"):
    if case not in ("lit","live","ground","range"):
        raise ValueError(case)
    events = []
    for event in runpy.run_path(str(Path(__file__).resolve().with_name("RollRoute.py")))["route"]().split(","):
        if event.endswith(" BenchCableDesign"):
            break
        events.append(event)
    if not events[-1].endswith(" BenchFrame"):
        raise ValueError("changed Workshop entry")
    now = int(events[-1].split(":")[0]) + 15

    def steps(names, gap=10):
        nonlocal now
        for name in names.split():
            events.append(f"{now}:Genesis.BookRoute Bench{name}")
            now += gap

    def press(name, rest=15):
        steps(name+"Down", 2)
        steps(name+"Up", rest)

    def aim(site):
        steps(" ".join(["Loom"+site]*(9 if site in ("A1","A2","B1","B2","Toggle") else 4)), 8)

    def use(site, rest=15):
        aim(site)
        if site in ("S1","A1","Toggle","Handle"):
            steps("Frame", 15)
        press("WalkKeyUse", rest)

    if case == "range":
        steps("Exit", 42)
        press("WalkKeyView", 38)
        aim("Back")
        press("LoomStock")
        aim("Distant")
        steps("LoomPreview Frame", 15)
        press("WalkKeyUse")
        steps("ReachIdle Frame", 15)
        return ",".join(events)
    if case == "ground":
        steps("GroundRig Frame", 15)
        steps("Pointer", 42)
        press("WalkKeyView", 38)
        aim("Back")
        aim("First")
        steps("LoomPreview Frame", 15)
        press("WalkKeyCancel")
        steps("LoomCancelled")
        steps("ReachFront ReachFront ReachFront ReachFront", 8)
        steps("Open", 32)
        steps("Enter", 48)
        steps("GroundRig", 15)
        steps("Pointer", 42)
    else:
        steps("Exit", 42)
        press("WalkKeyView", 38)
    aim("Back")
    for part in ("First","Dynamo","Blade","Light"):
        if case == "ground" and part == "First":
            aim(part)
            steps("LoomPreview")
        else:
            press("LoomStock")
        use(part)
        steps("ReachIdle")
    steps("Frame", 18)
    use("G0")
    use("S0")
    steps("ReachIdle")
    steps("ReachFront ReachFront ReachFront ReachFront", 8)
    steps("Open", 32)
    steps("Enter", 48)
    steps("CableDesign Pointer Frame")
    steps("RollBundle", 48)
    use("Near")
    aim("Far")
    steps("RollTap RollRead Frame", 16)
    press("RollCut")
    steps("LoomRead")
    # Each side is selected physically even when it was already active.
    for end, post in (("A1","S1"),("B1","L0"),("A2","G1"),("B2","L1")):
        use(end)
        use(post)
        steps("LoomRead")
    steps("Frame", 16)
    press("WalkKeyCancel")
    steps("RollDone")
    # Face the switch squarely so the nearer binding post is clear of the handle.
    aim("Back")
    steps("WalkKeyRightDown", 4)
    steps("WalkKeyRightUp", 32)
    use("Toggle", 26)
    steps("LoomRead")
    use("Handle", 120)
    aim("Lamp")
    steps("LoomRead Frame", 20)
    if case == "live":
        # The same lamp must stay on through a click, Delete and a stray Enter.
        steps("SnipOff SnipShiftDown", 4)
        press("SnipEight")
        steps("SnipShiftUp", 16)
        steps("SnipOn")
        steps(" ".join(["SnipLiveAim"]*8), 7)
        steps("SnipLiveRead Frame", 14)
        steps("SnipTap SnipLiveRead")
        press("SnipDelete")
        steps("SnipLiveRead")
        press("SnipYes")
        steps("SnipLiveRead Frame", 14)
        press("WalkKeyCancel")
        steps("SnipOff")
    use("Toggle", 28)
    aim("Lamp")
    steps("LoomRead Frame", 20)
    use("Handle", 96)
    steps("LoomRead")
    return ",".join(events)


def require(test, reason):
    if not test:
        raise ValueError(reason)


def parse(line):
    values = {}
    for item in line.split():
        name, value = item.split("=")
        require(name not in values, "duplicate measurement")
        values[name] = int(value) if re.fullmatch(r"-?\d+", value) else float(value)
        require(math.isfinite(values[name]), "bad measurement")
    return values


def check_live(text, readings, powered):
    draw = re.findall(r"CUTTER_DRAW f=(\d+) id=(\d+)", text)
    stow = re.findall(r"CUTTER_STOW f=(\d+) id=(\d+) strokes=(\d+)", text)
    require(len(draw) == len(stow) == 1 and draw[0][1] == stow[0][1] and
            stow[0][2] == "0" and "CUTTER_USE" not in text, "unexpected cutter stroke or hand change")
    require(len(readings) == text.count("SNIP_LIVE ") == 4, "missing or extra live reading")
    require(len({r["ticket"] for r in readings}) == 4, "stale meter")
    prior = int(draw[0][0])
    for r in readings:
        require(prior < r["painted"] < int(stow[0][0]), "stale or unheld display")
        prior = r["painted"]
        require(r["ticket"] > 0 and all(r[k] == readings[0][k] > 0 for k in
                ("tool","wire","revision","metres","ohms")), "changed post wire")
        require(r["run"] == powered["id"] and r["rev"] == powered["rev"] and
                math.isclose(r["ohms"], powered["lead"], rel_tol=1e-8), "changed circuit")
        require(r["watts"] > 0 and abs(r["out"]) > 1e-8 and
                math.isclose(r["out"], -r["back"], rel_tol=1e-6), "load interrupted")
        amps = r["amps"]
        require(abs(amps) > 1e-8 and math.isclose(amps, r["expected"], rel_tol=1e-8) and
                math.isclose(amps, r["series"], rel_tol=1e-6) and
                math.isclose(r["volts"], amps*r["ohms"], rel_tol=1e-8) and
                math.isclose(r["loss"], amps*amps*r["ohms"], rel_tol=1e-8), "incorrect meter")


def verify(text, case="lit"):
    expected = route(case)
    require("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean session")
    marks = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    require(",".join(f"{m[2]}:{m[1]}" for m in marks) == expected, "wrong input route")
    require(re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text) ==
            [(cmd, "1") for cmd in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)], "input refused")
    samples, readings, previews = [], [], []
    for i, m in enumerate(marks):
        chunk = text[m.end():marks[i+1].start() if i+1 < len(marks) else None]
        ground = re.findall(r"BENCH_GROUND ([^\r\n]+)", chunk)
        require(len(ground) == int(m[1].endswith(" BenchLoomPreview")), "misplaced ground preview")
        previews.extend(parse(row) for row in ground)
        live = re.findall(r"SNIP_LIVE ([^\r\n]+)", chunk)
        require(len(live) == int(m[1].endswith(" BenchSnipLiveRead")), "misplaced live reading")
        readings.extend(parse(row) for row in live)
        rows = re.findall(r"BENCH_(CIRCUIT|CORE|ROLL) ([^\r\n]+)", chunk)
        if m[1].endswith(" BenchRollRead"):
            require([r[0] for r in rows] == ["ROLL"], "missing uncut run")
            run = parse(rows[0][1])
            require(run["count"] == 1 and run["first"] > 0 and not run["installed"], "not one span")
        elif m[1].endswith(" BenchLoomRead"):
            require([r[0] for r in rows] == ["CIRCUIT","CORE","CORE"], "missing circuit or core")
            samples.append([parse(r[1]) for r in rows])
        else:
            require(not rows, "unexpected evidence")
    if case == "range":
        mounts = [parse(line) for line in re.findall(r"FIELD_RANGE ([^\r\n]+)", text)]
        require(len(previews)==len(mounts)==1, "missing distant stand")
        mount = mounts[0]
        require(mount["binding"]==previews[0]["binding"]>0 and mount["ticket"]>=previews[0]["ticket"]>0
                and mount["cut"]==mount["stand"]==1 and mount["metres"]>=10., "distant registration failed")
        return mount["metres"]
    require(len(samples) == 9, "reads")
    if case == "ground":
        require(len(previews) == text.count("BENCH_GROUND ") == 2, "missing ground preview")
        left, right = previews
        for k in ("binding","ticket"):
            require(left[k] > 0 and right[k] > 0 and left[k] != right[k], "stale ground preview")
        require(abs(math.remainder(left["yaw"]-right["yaw"],360.)) < .01 and
                math.hypot(left["x"]-right["x"],left["y"]-right["y"]) < 1., "placement drift")
    first = samples[0][0]
    parts = [first[k] for k in ("crank","gen","blade","lamp")]
    require(len(set(parts)) == 4 and min(parts) > 0, "part identity")
    ends = [(parts[2],1),(parts[3],0),(parts[1],1),(parts[3],1)]
    for i,(s,a,b) in enumerate(samples):
        require(s["id"] == run["id"] > 0 and s["rev"] > 0 and
                all(s[k] == first[k] for k in ("crank","gen","blade","lamp","lead")), "changed rig")
        if i:
            prior = samples[i-1][0]["rev"]
            require(s["rev"] > prior if i <= 4 else s["rev"] == prior, "unexpected cable edit")
        require(s["editing"] == int(i < 5) and s["wires"] == 1 and s["lead"] > 0 and
                s["complete"] == min(i//2,2) and s["trip"] == 0 and abs(s["balance"]) < 1e-5, "rig or ledger")
        require(s["closed"] == int(i in (5,6)) and s["turning"] == int(i in (6,7)), "handle states")
        for j,c in enumerate((a,b)):
            require(c["n"] == j+1 and c["measured"] in (0,1), "core")
            for k,side in enumerate("ab"):
                ix = 2*j+k
                require((c[side],c[side+"p"]) == (ends[ix] if i > ix else (0,-1)), "wrong terminal")
            if i >= 2*j+2:
                require(c["ohms"] == samples[2*j+2][j+1]["ohms"] > 0, "conductor changed")
        if i == 6:
            require(s["watts"] > 0 and s["live"] == 2 and a["measured"] and b["measured"] and
                    abs(s["omega"]) > 0 and abs(a["amps"]) > 1e-8 and a["amps"]*b["amps"] < 0 and
                    math.isclose(a["amps"],-b["amps"],rel_tol=1e-6), "no series current")
        else:
            require(abs(s["watts"]) < 1e-8 and s["live"] == 0 and
                    all(not c["measured"] or abs(c["amps"]) <= 1e-8 for c in (a,b)), "unexpected load")
    require(abs(samples[7][0]["omega"]) > 0, "switch test lost rotation")
    if case == "live":
        check_live(text, readings, samples[6][0])
    return {"lamp_W":samples[6][0]["watts"],"out_A":samples[6][1]["amps"],
            "return_A":samples[6][2]["amps"],"open_W":samples[7][0]["watts"]}


if __name__ == "__main__":
    import sys
    mode = "ground" if "--ground" in sys.argv else "live" if "--live" in sys.argv else "lit"
    logs = [arg for arg in sys.argv[1:] if arg not in ("--live","--ground")]
    print(verify(Path(logs[0]).read_text(errors="replace"), mode) if logs else route(mode))
