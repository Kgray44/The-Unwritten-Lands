"""Log-only preflight for the 076 Quiet/Froth comparison before FoamPixels.

FootSurvey.py at 1bd75f9. Fixed 60 Hz, survey starts at world second 2.
A receipt records a request and a trace, not the exposure or rendered pose.
Keep FoamReview's separate motion check and FoamPixels' image check.
"""
import argparse
from pathlib import Path
import re

from . import Sleeve


# Elapsed ticks include the first 60 Hz sample at or after each due time.
SHORT = (("rock", 102), ("rock", 126), ("rock", 150), ("ford", 174),
         ("idle", 288), ("idle", 303), ("idle", 318), ("+W", 360), ("+D", 366),
         ("turn", 374), ("-D", 377), ("-W", 386), ("reset", 450), ("low", 540),
         ("side", 600), ("side", 615), ("side", 630), ("high", 660))
FULL = SHORT + (("idle", 3606), ("idle", 3621), ("idle", 3636), ("+W", 3678),
                ("+D", 3684), ("turn", 3692), ("-D", 3695), ("-W", 3704),
                ("bank", 3750), ("dry", 3810))
ROW = re.compile(r"^\[[\d.:-]+\]\[ *(\d{1,3})\](.*)$")
EVENT = re.compile(r"LogPython: GENESIS_FORD (\S+) t=(\d{1,2}\.\d{4}) legs=([012]) speed=(\d{1,4}\.\d\d)")
VIEW = re.compile(r"LogPython: GENESIS_FOAM_VIEW (\w+) t=(\d{1,2}\.\d{5}) "
                  r"x=(-?\d{1,7}\.\d{4}) y=(-?\d{1,7}\.\d{4}) z=(-?\d{1,7}\.\d{4}) "
                  r"pitch=(-?\d{1,3}\.\d{5}) yaw=(-?\d{1,3}\.\d{5}) fov=(\d{1,3}\.\d{4}) control=([01])")
TRACE = re.compile(r'LogCore: Display: Tracing Screenshot "ScreenShot(\d{1,10})" taken with size: '
                   r'([1-9]\d{0,4}) x ([1-9]\d{0,4})')


def require(ok, why):
    if not ok:
        raise ValueError("076 foam pair: "+why)


def route(log, control):
    schedule = SHORT if control else FULL
    commands = re.findall(r"LogInit: Command Line: (.*)", log)
    require(len(commands) == 1, "command line")
    flags = commands[0].lower().split()
    require("-fleckshower" not in flags and "GENESIS_FLECK_WEATHER" not in log, "weather in dry pair")
    for flag in ("-deterministic", "-fps=60", "-benchmark", "-steeringaudit", "-stepreview",
                 "-footsurvey", "-legaudit", "-outletsaved", "-streamfoamaudit", "-coastshots"):
        require(flags.count(flag) == 1, "missing or duplicate "+flag)
    require(sum(f.startswith("-fps=") for f in flags) == 1 and "-surveybaseline" not in flags
            and flags.count("-streamfoamcontrol") == int(control), "clock or control mode")
    require(not re.search(r"Traceback \(most recent|GENESIS_\w+ (?:FAIL|YIELD|DEFER)|"
                          r"Capture started\. CSV ID:|: (?:Error|Fatal):|Ensure condition failed", log, re.I),
            "interrupted survey")
    require(("GENESIS_FLECK " in log) != control, "unexpected fleck evidence")
    if not control:
        Sleeve.check(log)

    events, views, ids, lenses = [], [], [], {}
    end = (["GENESIS_FOAM_CONTROL PASS"] if control else []) + ["GENESIS_CONTACT_SURVEY PASS"]
    pending = None
    for line in log.splitlines():
        if not any(k in line for k in ("GENESIS_FORD ", "GENESIS_FOAM_VIEW", "GENESIS_FOAM_CONTROL",
                                       "Tracing Screenshot", "GENESIS_CONTACT_SURVEY", "Log file closed,")):
            continue
        m = ROW.fullmatch(line)
        require(m, "malformed frame prefix")
        frame, body = int(m[1]), m[2]
        if body.startswith("Log file closed,"):
            require(not end and not pending and len(events) == len(schedule), "early close")
            end.append("closed")
        elif event := EVENT.fullmatch(body):
            require(not pending and len(events) < len(schedule), "extra event or missing shot")
            action, tick = schedule[len(events)]
            if not events:
                origin = frame-tick
            require(event[1] == action and frame == (origin+tick) % 1000
                    and abs(float(event[2])-tick/60) < .00006, "unexpected action or elapsed tick")
            events.append(event.groups())
            if action in ("rock", "idle", "turn", "side"):
                pending = "view"
        elif view := VIEW.fullmatch(body):
            require(pending == "view" and frame == (origin+tick) % 1000 and view[1] == action
                    and int(view[9]) == control and abs(float(view[2])-2-tick/60) < .000012,
                    "misplaced view, control or world time")
            view_time, lens = view[2], view.groups()[2:-1]
            key = "idle" if action == "turn" else action
            require(0 < float(view[8]) < 180 and lenses.setdefault(key, lens) == lens, "lens drift")
            pending = "trace"
        elif trace := TRACE.fullmatch(body):
            require(pending == "trace" and frame == (origin+tick+1) % 1000, "missing or delayed receipt")
            number, width, height = map(int, trace.groups())
            require(not ids or number == ids[-1]+1, "duplicate or skipped screenshot")
            ids.append(number)
            views.append((action, view_time, lens, width, height))
            pending = None
        elif body.startswith("LogPython: GENESIS_FORD continuous="):
            require(not control and len(events) == len(schedule) and end == ["GENESIS_CONTACT_SURVEY PASS"],
                    "unexpected phase summary")
        else:
            require(len(events) == len(schedule) and not pending and end and end[0] != "closed"
                    and body == "LogPython: "+end[0] and frame == (origin+tick) % 1000,
                    "unexpected survey record")
            end.pop(0)
    require(end == ["closed"] and len(views) == (10 if control else 14), "incomplete route")
    return events, views, ids


def check(quiet, froth):
    short, off, disabled = route(quiet, True)
    full, on, enabled = route(froth, False)
    require(short == full[:len(short)] and off == on[:len(off)], "unmatched movement, time, lens or size")
    require(set(disabled).isdisjoint(enabled) and len({v[-2:] for v in on}) == 1,
            "reused receipt or changed dimensions")
    width, height = off[0][-2:]
    return (f"PASS dry control 10 / enabled 14, {width}x{height}, 24 next-frame receipts, "
            "10 matched requests, 9 eligible for FoamPixels (turn skipped), 4 unpaired. "
            "Exposure, pixel visibility and render timing unverified.")


def read(path):
    limit = 12 << 20
    with path.open("rb") as stream:
        data = stream.read(limit+1)
    require(len(data) <= limit, "oversized log")
    return data.decode("utf-8-sig", errors="replace")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("quiet", type=Path)
    parser.add_argument("froth", type=Path)
    args = parser.parse_args()
    try:
        print(check(read(args.quiet), read(args.froth)))
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
