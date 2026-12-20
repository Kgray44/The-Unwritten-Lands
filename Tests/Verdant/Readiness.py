"""Wall-clock milestones on a mixed forest BookRoute. Registration is not presentation."""
from datetime import datetime
from pathlib import Path
import argparse
import re

STANDS = {
    "845b1ddb": (8594, 81399, 77),
    "996ef6ce": (6062, 57766, 77),
    "cdc194a5": (7701, 72973, 78),
}
MARKS = {
    "canopy": "WOODLAND_CANOPY complete=1 ",
    "placed": "VERDANT_ARRIVAL placed=1 fallback=0 ",
    "residents": "WILDS_UNDERSTORY digest=",
    "litter": "WILDWOOD_LITTER bound=1 ",
    "floor": "WOODLAND_REVEAL first=0 ",
    "landscape": "LANDSCAPE ready trees=",
    "leaders": "WOODLAND_MIDSTORY ready=1 ",
    "nursery": "WOODLAND_NURSERY_READY complete=1 ",
}
REQUEST = "WILDWOOD_ENTRY requested=1"
BACK = ('CsvExecCommand : Input.+key F5"', 'CsvExecCommand : Input.+key B"')  # Archived runs predate crouch.
WALK = "CsvExecCommand : Input.+key W\""
LEAVE = "CsvExecCommand : Input.+key N\""


def stamp(line):
    return datetime.strptime(line[1:24], "%Y.%m.%d-%H.%M.%S:%f")


def measure(lines, controls=False):
    visits = []
    world = None
    current = None
    for line in lines:
        if not line.startswith("["):
            continue
        if REQUEST in line or any(key in line for key in BACK):
            assert current is None and (any(key in line for key in BACK)) == bool(visits), "overlapping travel"
            current = {}
            start = stamp(line)
            continue
        if current is None:
            continue
        if "VALLEY_RETURN action=visited" in line:
            key = re.search(r"version=8 id=([A-F0-9]{32}) digest=(\w+)", line).groups()
            assert world in (None, key) and "visit" not in current
            world = key
            current["visit"] = 1
        if MARKS["landscape"] in line:
            counts = re.search(r"LANDSCAPE ready trees=(\d+) total=(\d+) groups=(\d+) ",line)
            assert world and counts and tuple(map(int, counts.groups())) == STANDS[world[1]], line
        for name, token in MARKS.items():
            if token in line:
                assert name not in current, ("duplicate", name)
                current[name] = round((stamp(line)-start).total_seconds()*1000)
        if WALK in line and "walk" not in current:
            current["walk"] = round((stamp(line)-start).total_seconds()*1000)
        if "WOODLAND_INPUT " in line or "WOODLAND_LANDED " in line:
            kind, uid, back, elapsed = re.search(
                r"WOODLAND_(INPUT|LANDED) id=(\w+) restore=(\d) elapsed_ms=([\d.]+)", line).groups()
            assert world and uid == world[0] and int(back) == int(bool(visits)) and kind not in current
            current[kind] = float(elapsed)
        if LEAVE in line or "LogExit: Exiting." in line:
            assert current.pop("visit", None) and "walk" in current
            assert MARKS.keys() <= current.keys(), MARKS.keys() - current.keys()
            last = max(MARKS, key=current.get)
            assert 0 <= min(current.values()) and current["placed"] <= current["walk"]
            assert current["floor"] <= current["leaders"] <= current["nursery"]
            if controls or {"INPUT", "LANDED"} & current.keys():
                assert 0 <= current["LANDED"] <= current["INPUT"]
                assert abs(current["LANDED"] - current["placed"]) < 500
                # Align log timestamps with the actual monotonic request clock.
                current["post_input_ms"] = round(current[last]-current["placed"] +
                                                 current["LANDED"]-current["INPUT"])
            current["last"] = last
            current["before_walk_ms"] = current["walk"] - current[last]
            visits.append(current)
            current = None
    assert visits and current is None, "missing or unfinished visit"
    return visits


def selftest():
    # A late landscape must never be hidden by a fast nursery.
    uid = "A"*32
    rows = [REQUEST, MARKS["canopy"], "VALLEY_RETURN action=visited version=8 id="+uid+" digest=845b1ddb",
            "WOODLAND_LANDED id="+uid+" restore=0 elapsed_ms=30.0", MARKS["placed"],
            "WOODLAND_INPUT id="+uid+" restore=0 elapsed_ms=50.0",
            MARKS["residents"], MARKS["litter"], MARKS["floor"], MARKS["leaders"], MARKS["nursery"],
            WALK, MARKS["landscape"]+"8594 total=81399 groups=77 ", LEAVE]
    def run(events):
        return measure([f"[2026.12.19-18.10.00:{i*10:03d}] "+r for i,r in enumerate(events)], True)
    result, = run(rows)
    assert result["last"] == "landscape" and result["before_walk_ms"] == -10
    for i in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13):
        try:
            run(rows[:i]+rows[i+1:])
        except (AssertionError, KeyError):
            continue
        raise AssertionError(("missing marker accepted", i))
    for row in (rows[5].replace(uid,"B"*32), rows[5].replace("restore=0","restore=1"),rows[3]):
        try:
            run(rows[:5]+[row]+rows[6:])
        except (AssertionError, KeyError):
            continue
        raise AssertionError("stale visit accepted")
    print("Readiness controls PASS")


if __name__ == "__main__":
    selftest()
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("logs", nargs="+", type=Path)
    p.add_argument("--controls", action="store_true", help="require the new input and landing markers")
    p.add_argument("--return-trip", action="store_true")
    args = p.parse_args()
    for path in args.logs:
        with path.open(errors="replace") as stream:
            results = measure(stream, args.controls)
        assert not args.return_trip or len(results) == 2
        for i, result in enumerate(results):
            print(path.name, "return" if i else "fresh", result)
