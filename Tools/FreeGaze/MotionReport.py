"""Summarize a completed Free Gaze course or Wren run. Never infer physical latency."""
import argparse
import json
import math
from pathlib import Path
import re


def timeline(log, prefix):
    rows = [[float(value) for value in line.split()] for line in
            re.findall(prefix+r" ([^\r\n]+)", log)]
    if not rows or not all(math.isfinite(v) for row in rows for v in row):
        raise ValueError("Missing or nonfinite samples")
    return rows


def measure(log):
    if any(msg in log for msg in ("LogPython: Error:", "Fatal error:", "Ensure condition failed", "DEFER player")):
        raise ValueError("Inspect failed or interrupted session")
    if "GAZE_ROUTE PASS" in log:
        rows = timeline(log,"GAZE_SAMPLE")
        if any(len(r)!=13 for r in rows) or any(
                not .0164 < b[0]-a[0] < .0169 for a,b in zip(rows,rows[1:])):
            raise ValueError("Requires the 60 Hz fixed-step course")
        events = re.findall(r"GAZE_EVENT ([\d.]+) ([^\r\n]+)", log)
        def at(t):
            return min(rows,key=lambda r: abs(r[0]-t))
        def event(key):
            return next(float(t) for t,action in events if action==key)
        def delay(key, test, last):
            tick = event(key)
            for r in rows:
                if tick < r[0] < last and test(r):
                    return round(1000*(r[0]-tick),1)
            return None
        held = [r[7] for r in rows if 3.85 <= r[0] <= 4.05]
        # Match the same distance threshold in both arms while walking
        # away from the wall. The unobstructed distances differ.
        return dict(session="60 Hz simulation", samples=len(rows),
                    mouse_to_yaw_ms=delay("+MouseX 10", lambda r: abs(r[7])>.1, .75),
                    held_mouse_to_yaw_ms=delay("+MouseX 12", lambda r: abs(r[7])>.1, 3.8),
                    wall_to_320_cm_ms=delay("+W", lambda r: r[5]>=320, 2.2),
                    wall_cm=at(.4)[5], sprint_cm=at(2.7)[5],
                    held_yaw_range_deg=[min(held), max(held)], body_deg=at(4.)[9], control_deg=at(4.)[8],
                    recenter_within_1deg_ms=delay("-LeftAlt",lambda r: abs(r[7])<1, 4.65),
                    sideways_cm=round(at(4.6)[2]-at(3.4)[2],3),
                    gap_below_100_cm_ms=delay("+V",lambda r: r[5]<100, 7.5),
                    max_jump_above_floor_cm=max(r[3] for r in rows if 6.4<r[0]<7.5),
                    max_reversal_gap_change_cm=max(abs(a[5]-b[5]) for a,b in zip(rows,rows[1:])
                                                   if 8.1<=a[0]<9.5))
    if "GAZE_WREN PASS" not in log:
        raise ValueError("No completed route")
    rows = timeline(log, "GAZE_WREN_SAMPLE")
    if len(rows) not in (360,600) or any(len(row)!=9 or row[0]!=i or
            row[1]!=i//(len(rows)//5) for i,row in enumerate(rows)):
        raise ValueError("Incomplete Wren sampling")
    selected = re.findall(r"GENESIS_FACE selected=(\d+)", log)
    settled = re.findall(r"GENESIS_FACE settled=(\d+)", log)
    peak = max(rows,key=lambda r:r[7])
    return dict(session="24 Hz simulation",samples=len(rows),
                selections=selected,settled=settled,peak_step_cm=peak[7],
                peak_step_frame=int(peak[0]),step_by_face_cm=[
                    max(r[7] for r in rows if r[1]==face) for face in range(5)])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    args = parser.parse_args()
    print(json.dumps(measure(args.log.read_text(encoding="utf-8",errors="replace")),indent=2))
