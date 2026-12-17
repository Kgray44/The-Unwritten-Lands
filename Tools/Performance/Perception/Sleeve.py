"""Additional 075 Sleeve evidence check. Other input routes can legitimately have no gap."""
import argparse
from pathlib import Path
import re

from Tools import FordReview

ROW = re.compile(r"^\[[\d.:-]+\]\[ *(\d{1,3})\](LogPython|LogTemp: Display): GENESIS_(.*)$")
SHOT = re.compile(r"FORD (idle|dry|[+-][WD]|turn) t=(\d{1,3}\.\d{4}) legs=([012]) speed=(\d{1,4}\.\d\d)")
GAP = "AXIS_GAP held=0,0 pending=1.000,1.000 chord=1"
EXPECTED = ["idle"]*3+["+W", "+D", "turn", "-D", "-W"]


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent 075 Sleeve observation")


def observations(log):
    """A fixed 60 Hz archived scenario. Frame prefixes roll over every 1000 ticks."""
    actions = []
    active = False
    for line in log.splitlines():
        if not re.search(r"GENESIS_(?:FORD (?:idle|dry|[+-][WD]|turn)|STEER |AXIS_GAP )", line):
            continue
        m = ROW.fullmatch(line)
        require(m)
        frame, tag, event = int(m[1]), m[2], m[3]
        if event.startswith("FORD "):
            marker = SHOT.fullmatch(event)
            require(marker and tag == "LogPython")
            name, stamp, legs, speed = marker.groups()
            actions.append((name, float(stamp)))
            require(legs == ("0" if name == "dry" else "2"))
            if name == "idle":
                require(float(speed) < 1.)
            if name == "turn":
                require(float(speed) > 60.)
            if name == "+W":
                require(not active)
                active = True
                start = frame
                ticks, events = [], []
            if name == "-D":
                require(active)
                events.append((frame, "-D"))
            if name == "-W":
                require(active and (frame-start) % 1000 == 26)
                require(ticks == [(start+i) % 1000 for i in range(2, 27)])
                release = (start+18) % 1000
                require(events == [((release-1) % 1000, "-D"), (release, "gap"), (release, "held")])
                active = False
        elif active:
            require(tag == "LogTemp: Display")
            if event.startswith("AXIS_GAP "):
                require(event == GAP)
                events.append((frame, "gap"))
            else:
                ticks.append(frame)
                if event.startswith("STEER axes=0,0 "):
                    events.append((frame, "held"))
        elif event.startswith("STEER ") or not event.endswith(" chord=0"):
            raise ValueError("Unexpected movement outside Sleeve arcs")
    require(not active and [k for k, _ in actions] == EXPECTED*2+["dry"])
    times = [4.8, 5.05, 5.3, 6., 6.1, 6.23, 6.28, 6.43,
             60.1, 60.35, 60.6, 61.3, 61.4, 61.53, 61.58, 61.73, 63.5]
    require(all(-.0001 <= value-due < .065 for (_, value), due in zip(actions, times, strict=True)))


def check(log):
    flags, = re.findall(r"LogInit: Command Line: (.*)", log)
    tokens = flags.lower().split()
    require(all(tokens.count(k) == 1 for k in ("-steeringaudit", "-stepreview", "-footsurvey",
                                              "-deterministic", "-fps=60", "-legaudit", "-outletsaved")))
    require("-surveybaseline" not in flags.lower() and sum(k.startswith("-fps=") for k in tokens) == 1)
    require(log.count("Log file closed,") == 1 and log.index("GENESIS_CONTACT_SURVEY PASS") <
            log.index("Log file closed,"))
    require(not re.search(r"Traceback \(most recent|GENESIS_\w+ (?:FAIL|YIELD|DEFER)|"
                          r"Capture started\. CSV ID:|: (?:Error|Fatal):|Ensure condition failed", log, re.I))
    original = FordReview.check(log)
    observations(log)
    return original+" with both buffered releases"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    with args.log.open("rb") as stream:
        data = stream.read((12 << 20)+1)
    if len(data) > 12 << 20:
        parser.error("Oversized survey")
    print(check(data.decode("utf-8-sig", errors="replace")))
