"""Independent request-to-commit proof for actual Bermuda raster files.

An engine request is not a committed rendered image. This supplements (never
replaces) the existing actual residency, root/marker, lighting and image review.
"""
import math
import re

PHASES = ("CalmA", "BreezeA", "CalmB", "BreezeB")
D = r"[-+0-9.eE]+"
REQUEST = re.compile(r"STUDIO_BERMUDA_OPTICAL_FRAME id=([a-f0-9]{16}) phase=(\w+) sample=(\d+) frame=(\d+) wind_mps=("+D+r"),("+D+r") mpc_mps=("+D+r"),("+D+r") drift_cm=("+D+r") angle_deg=("+D+r") fov=("+D+r") light=[\d.,+eE-]+ actual_shader_ready=1")
COMMIT = re.compile(r"STUDIO_BERMUDA_OPTICAL_FRAME_COMMITTED id=([a-f0-9]{16}) phase=(\w+) sample=(\d+) request_frame=(\d+) complete_frame=(\d+) bytes=(\d+) fov=("+D+r") wind_mps=("+D+r"),("+D+r") mpc_mps=("+D+r"),("+D+r") actual_owner_held=1")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def inspect_records(raw, sizes, target_id):
    expected = [(p, i) for p in PHASES for i in range(3)]
    require(set(sizes) == {p+str(i) for p, i in expected}, "exact twelve actual raster size observations")
    pending = None
    completed = []
    restore = False
    terminal = False
    for line in raw.splitlines():
        require("STUDIO_BERMUDA_OPTICAL_FAILED" not in line, "native optical route failed")
        m = REQUEST.search(line)
        if m:
            i, phase, sample, frame = m.groups()[:4]
            key = (phase, int(sample))
            v = tuple(map(float, m.groups()[4:]))
            require(pending is None and not restore and len(completed) < 12 and key == expected[len(completed)] and i == target_id, "actual request order or ownership")
            require(not completed or int(frame) > completed[-1]["complete_frame"], "actual next request before prior commit")
            require(all(map(math.isfinite, v)) and abs(v[6]-65.) <= .051, "actual requested camera state")
            pending = (key, int(frame), v)
        m = COMMIT.search(line)
        if m:
            i, phase, sample, request, complete, count = m.groups()[:6]
            key = (phase, int(sample))
            require(pending is not None and pending[:2] == (key, int(request)) and i == target_id and not restore, "actual asynchronous commit pairing")
            require(int(complete) > int(request) and int(count) > 8192 and int(count) == sizes[phase+sample], "actual completed frame or raster byte mismatch")
            v = tuple(map(float, m.groups()[6:])); old = pending[2]
            expected_wind = (3., 1.) if phase.startswith("Breeze") else (0., 0.)
            require(all(map(math.isfinite, v)) and abs(v[0]-old[6]) <= .01 and math.dist(v[1:3], expected_wind) <= .030001 and math.dist(v[3:5], v[1:3]) <= .030001 and math.dist(v[1:3], old[:2]) <= .030001 and math.dist(v[3:5], old[2:4]) <= .030001, "actual postwrite wind/lens mismatch")
            completed.append({"phase": phase, "sample": int(sample), "request_frame": int(request), "complete_frame": int(complete), "bytes": int(count), "fov": v[0], "wind": list(v[1:3]), "mpc": list(v[3:5])})
            pending = None
        if "STUDIO_BERMUDA_OPTICAL_RESTORE " in line:
            require(len(completed) == 12 and pending is None and not restore and not terminal, "owner restored before last actual screenshot commit")
            restore = True
        if "STUDIO_BERMUDA_OPTICAL_CAPTURE PASS " in line:
            require(restore and not terminal and target_id in line, "actual terminal after restore missing")
            terminal = True
    require(len(completed) == 12 and restore and terminal and pending is None, "complete twelve actual committed images and restored owner required")
    return {"actual_capture_commits": completed, "owner_restored_after_final_commit": True, "optical_semantic_motion": False}


def inspect(raw, profile, target_id):
    sizes = {}
    for phase in PHASES:
        for sample in range(3):
            tag = phase+str(sample)
            paths = list((profile/"Saved/Screenshots").rglob("StudioBermuda"+tag+".png"))
            require(len(paths) == 1 and paths[0].is_file(), "actual unique committed screenshot missing")
            sizes[tag] = paths[0].stat().st_size
    return inspect_records(raw, sizes, target_id)
