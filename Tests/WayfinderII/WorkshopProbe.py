"""Existing WorkshopReview controls. New private profile, same flags as
WorkshopMotor normal. Use --check LOG after exit. No direct host commands.
"""
import argparse
import math
from pathlib import Path
import re
import sys

import WorkshopMotor


def route():
    events = []
    for event in WorkshopMotor.route("normal").split(","):
        events.append(event)
        if sum(e.endswith(" BenchMotorMeter") for e in events) == 3:
            break
    if not events[-1].endswith(" BenchMotorMeter"):
        raise ValueError("missing closed-switch drive")
    start = int(events[-1].split(":")[0])+8
    for i, name in enumerate("""Probe M0 Pointer ReadProbe M1 Pointer ReadProbe Frame
        LiftProbe ReadProbe M1 Pointer M0 Pointer ReadProbe Frame
        Back Toggle Pointer Probe M0 Pointer M1 Pointer ReadProbe Frame ReadProbe
        Back Exit""".split()):
        events.append(f"{start+8*i}:Genesis.BookRoute Bench{name}")
    return ",".join(events)


def verify(text):
    if "LogExit: Exiting." not in text or re.search(r"Fatal error|Ensure condition failed|: Error:", text):
        raise ValueError("unclean exit")
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
    if ",".join(f"{f}:{cmd}" for cmd, f in events) != route():
        raise ValueError("incorrect controls")
    expected = re.findall(r"Genesis.BookRoute (Bench\w+)", route())
    if re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text) != [(name, "1") for name in expected]:
        raise ValueError("input not handled")
    rows = re.findall(r"BENCH_MOTOR id=(\d+).*?closed=(\d).*?volts=([-\d.]+)", text)
    if len(rows)!=3 or rows[-1][1]!="1" or float(rows[-1][2])<=0:
        raise ValueError("motor not running forward")
    motor, _, target = rows[-1]
    red, black = motor+".0", motor+".1"
    observations = re.findall(r"BENCH_PROBE red=(\S+) black=(\S+) live=(\d) volts=(\S+)", text)
    pins = [(red,"0.-1"), (red,black), ("0.-1",black), (black,red), (red,black), (red,black)]
    if [(a,b) for a,b,_,_ in observations] != pins:
        raise ValueError(("wrong probe tips", observations))
    for i in (0,2):
        if observations[i][2:] != ("0","none"):
            raise ValueError("missing clip reported a number")
    volts = [float(v) for a,b,live,v in observations if live=="1"]
    if len(volts)!=4 or not all(math.isfinite(x) for x in volts):
        raise ValueError("four finite readings required")
    v, inverse, coast, last = volts
    if not (math.isclose(v,float(target),rel_tol=.03) and math.isclose(v,-inverse,rel_tol=.03)
            and 0 <= last < coast < v):
        raise ValueError(("terminal voltage, polarity or coast",volts))


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", type=Path)
    args = parser.parse_args()
    if args.check:
        verify(args.check.read_text(errors="replace"))
        print("PASS meter contact, open tip, reversal and coast")
    else:
        commands = route()
        last = int(commands.split(",")[-1].split(":")[0])+48
        print(f"CsvProfile FRAMES={last} -seconds={math.ceil(last/24)+2}", file=sys.stderr)
        print(commands)
