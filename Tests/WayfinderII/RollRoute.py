"""Fresh 24 Hz Windward WorkshopReview. Run bundle, single and focus separately."""
import argparse
import math
from pathlib import Path
import re
import runpy


def route(case="bundle"):
    if case not in ("bundle", "single", "focus", "reel", "rewind"):
        raise ValueError(case)
    harness = Path(__file__).resolve().parents[1] / "Ingenuity" / "Workshop.py"
    events = []
    for event in runpy.run_path(str(harness))["route"]().split(","):
        if event.endswith(" BenchStarter"):
            break
        events.append(event)
    if not events[-1].endswith(" BenchFrame"):
        raise ValueError("entry changed")
    now = int(events[-1].split(":")[0]) + 12

    def step(keys, gap=10):
        nonlocal now
        for key in keys.split():
            events.append(f"{now}:Genesis.BookRoute Bench{key}")
            now += gap

    def aim(point):
        step(" ".join(["Roll" + point] * 4), 7)

    step("CableDesign Pointer RollAdd RollColour RollGauge Frame")
    step("RollSingle" if case in ("single", "rewind") else "RollBundle", 45)
    step("WalkKeyViewDown", 2)
    step("WalkKeyViewUp", 36)
    aim("Start")
    step("Frame", 16)
    step("WalkKeyUseDown", 2)
    step("WalkKeyUseUp RollRead")
    aim("End")
    step("RollTap RollRead")
    aim("Span")
    step("Frame", 16)
    # Down and up in one controller pass insert a real point under the jacket.
    step("RollTap RollRead")
    aim("Span")
    step("RollDown", 12)
    step("RollPull", 11)
    if case == "focus":
        step("RollDropFocus", 10)
        step("RollLost")
        return ",".join(events)
    step("RollUp RollRead Frame", 14)
    if case in ("reel", "rewind"):
        for _ in range(2):
            step("WalkKeyViewDown", 2)
            step("WalkKeyViewUp", 42)
            step("Frame", 12)
        aim("Span")
        step("RollDown", 12)
        step("RollTake", 11)
        step("RollUp RollRead Frame", 14)
        if case == "rewind":
            step("WalkKeyCancelDown", 2)
            step("WalkKeyCancelUp RollLost")
            return ",".join(events)
    step("RollCutDown", 2)
    step("RollCutUp RollRead Frame", 14)
    step("RollNextDown", 2)
    step("RollNextUp RollRead")
    step("WalkKeyCancelDown", 2)
    step("WalkKeyCancelUp RollDone")
    return ",".join(events)


def require(ok, label):
    if not ok:
        raise ValueError(label)


def verify(text, case="bundle"):
    expected = route(case)
    require("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean session")
    marks = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    require(",".join(f"{m[2]}:{m[1]}" for m in marks) == expected, "wrong input route")
    require(re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text) ==
            [(cmd, "1") for cmd in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)], "missing or rejected step")
    reads, releases = [], []
    for i, mark in enumerate(marks):
        chunk = text[mark.end():marks[i+1].start() if i+1 < len(marks) else None]
        rows = re.findall(r"BENCH_ROLL ([^\r\n]+)", chunk)
        require(len(rows) == int(mark[1].endswith(" BenchRollRead")), "sample count")
        if rows:
            raw = dict(re.findall(r"(\w+)=(\S+)", rows[0]))
            reads.append({k: float(v) if k in ("first","slack","second","other") else int(v)
                          for k,v in raw.items()})
        for run,age,held,changed,count in re.findall(
            r"CABLE_RELEASE id=(\d+) age=(\S+) held=(\d+) changed=(\d+) spans=(\d+)", chunk):
            require(mark[1].endswith(" BenchRollUp" if int(held) else " BenchRollTap"), "wrong release window")
            releases.append((int(run), float(age), int(held), int(changed), int(count)))
    focus = case == "focus"
    reel = case in ("reel", "rewind")
    require(len(reads) == ({"focus": 3, "reel": 7, "rewind": 5}.get(case, 6)), "missing cable observations")
    identity = reads[0]["id"]
    for s in reads:
        require(s["id"] == identity > 0 and s["rev"] > 0, "changed identity")
        require(all(math.isfinite(s[k]) and s[k] >= 0 for k in ("first","slack","second","other")), "invalid measure")
    require(len(releases) == (1 if focus else 3 if reel else 2), "unexpected release")
    for i, (run,age,held,changed,count) in enumerate(releases):
        require(run == identity and held == int(i > 0) and changed == 1 and count == 2 and
                math.isfinite(age) and age >= 0 and (age >= .25) == bool(i), "tap/hold classification")
    start, whole, split = reads[:3]
    require([s["count"] for s in reads[:3]] == [0,1,2] and
            start["rev"] < whole["rev"] < split["rev"] and
            all(s["installed"] == 0 for s in reads[:3]), "first point, span or insertion")
    require(whole["first"] > max(split["first"],split["second"]) > 0 and
            min(split["first"],split["second"]) > 0, "split lengths")
    if focus:
        return "grip cancelled, no release committed"
    paid = reads[3]
    require(paid["rev"] > split["rev"] and paid["count"] == 2 and not paid["installed"] and
            paid["first"] > split["first"] and paid["slack"] > split["slack"] and
            all(paid[k] == split[k] for k in ("second","other")), "wrong slack or span changed")
    if reel:
        taken = reads[4]
        require(taken["rev"] > paid["rev"] and taken["installed"] == 0 and
                0 < taken["first"] < paid["first"] and taken["slack"] < paid["slack"] and
                all(taken[k] == paid[k] for k in ("second","other","count")), "take-up missed")
        spool = Path(__file__).resolve().parents[2] / "Source/UnwrittenLands/Character/Tests/CheckExplorerSpool.py"
        runpy.run_path(str(spool))["check"](text.splitlines(), expected_runs=1)
        samples = re.findall(r"SPOOL_HAND f=\d+ run=(\d+) first=\d+ paid_cm=(\S+)",text)
        require(samples and all(int(key) == identity for key, _ in samples), "wrong roll in hand")
        for measure in reads[1:5]:
            require(any(abs(float(cm)-measure["first"]-measure["second"]) < .001
                        for _,cm in samples), "missing paid length on reel")
        if case == "rewind":
            return "single wire paid out, reeled in and cancelled"
        paid = taken
    cut, selected = reads[-2:]
    for s in (cut,selected):
        require(s["installed"] == 1 and s["side"] == 1 and
                all(s[k] == paid[k] for k in ("first","second","slack","other","count")), "cut or selection")
    require(cut["core"] == 1 and selected["core"] == (1 if case == "single" else 2), "core selection")
    return paid["slack"] - split["slack"], paid["second"], selected["core"]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--case", choices=["single","bundle","focus","reel","rewind"], default="bundle")
    parser.add_argument("--check", type=Path)
    args = parser.parse_args()
    print(verify(args.check.read_text(errors="replace"),args.case) if args.check else route(args.case))
