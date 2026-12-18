"""Validate the fitted wall run and live Windward contact trial separately."""
from pathlib import Path
import re
import sys


def checked(data, tokens):
    for token in tokens:
        if token not in data:
            raise ValueError(f"Missing {token}")
    for line in data.splitlines():
        if any(mark in line for mark in ("LogUtils: Error:", "LogPython: Error:", "LogTemp: Error:",
                                        "Ensure condition failed", "Fatal error:", "GAZE_PROBE full FAIL",
                                        "GENESIS_SPRINT_STOP FAIL", "EXPEDITION_COLUMNS FAIL")):
            raise ValueError(line)


def wall(data):
    checked(data, ["-SprintStop", "-GazeSteps", "-FreeGaze", "GENESIS_OUTFIT Wren Ridge Welt",
                   "GENESIS_SPRINT_FITTED FreeGaze gear wardrobe motion", "GAZE_STRIDE v8 profile=full",
                   "GAZE_PROBE full PASS", "GENESIS_VIEW first=1", "LogExit: Exiting",
                   "GENESIS_STOP_GROUND PASS", "GENESIS_STOP_JUMP PASS", "GENESIS_OUTLET_DRIFT PASS"])
    rows = re.findall(r"GENESIS_SPRINT_STOP PASS frame=285 peak=([\d.]+) pinned=(\d+) min_cm=([\d.]+)", data)
    if len(rows) != 1 or data.count("GENESIS_SPRINT_STOP ") != 1:
        raise ValueError("Incomplete clearance check")
    speed, stopped, near = map(float, rows[0])
    if speed <= 550 or stopped < 24 or not 0 < near < 45:
        raise ValueError(rows)
    print(f"PASS fitted sprint at {speed*.01:.2f} m/s, {stopped:.0f} pinned frames, {near:.3f} cm minimum")


def ford(data):
    checked(data, ["-HullSurvey", "GENESIS_CONTACT_SURVEY PASS", "GENESIS_OUTFIT Wren Ridge Welt",
                   "LogExit: Exiting"])
    rows = re.findall(r"EXPEDITION_COLUMNS PASS dry=([01]) t=([\d.]+) mean_m=([\d.]+) mean_mps=([\d.]+)", data)
    if [row[0] for row in rows] != list("0000001") or data.count("EXPEDITION_COLUMNS ") != 7:
        raise ValueError("Expected six wet measurements and a final dry bank")
    last = -1.
    for dry, t, depth, speed in rows:
        if not float(t) > last:
            raise ValueError("Clock did not advance")
        last = float(t)
        if dry == "1":
            if float(depth) or float(speed):
                raise ValueError("Dry displacement")
        elif not (0 < float(depth) <= .3 and 0 < float(speed) < 10):
            raise ValueError("Missing current or invalid immersion")
    print("PASS six wet batches of four coherent columns, dry bank and stale-world rejection")


if __name__ == "__main__":
    mode, filename = sys.argv[1:]
    {"wall": wall, "ford": ford}[mode](Path(filename).read_text(errors="replace"))
