"""Companion steady wind visibility diagnostics, including the reversed control."""
import math
import re

from . import Capture
from . import MeadowPulse as m
from .MeadowPulse import require


def analyze(text, edges, header, rows, records, order):
    count = len(rows)
    require(order in ("direct", "reverse") and 100 <= count < 1000 and len(edges) == 4)
    require(records == [(count-1, "CsvProfile STOP")])
    commands = [(i, v) for i, row in enumerate(rows) for v in row[0].split(";") if v.lower().startswith("cmd:")]
    require(len(commands) == 1 and commands[0][0] == count-1)
    match = re.fullmatch(r"Cmd: CsvProfile STOP##(\d+\.\d+)", commands[0][1])
    require(match and 8.45 <= float(match[1]) < 8.75)
    origin = edges[0]["capture_origin"]
    stop, = re.finditer(r'^\[[\d.:-]+\]\[\s*(\d{1,3})\]LogCsvProfiler: Display: '
                        r'CSVEvent "Cmd: CsvProfile STOP" \[Frame (\d+)\]$', text, re.M)
    require((int(stop[1])-origin) % 1000 == int(stop[2]) == count-1)
    settled = [(int(x)-origin) % 1000 for x in re.findall(
        r"\[\s*(\d{1,3})\]LogTemp: Display: GENESIS_FACE settled=3 air=2\.800 swell=1\.880$", text, re.M)]
    require(len(settled) == 2 and max(settled) < count)
    data = m.columns(header, rows)
    for name in (m.DYNAMIC, m.ADDED, m.REMOVED):
        require(all(x is not None and x.is_integer() for x in data[name]))
    for name in ("FrameTime", "GPUTime"):
        require(all(x is not None and x > 0. for x in data[name]))
    dt = data["FrameTime"]
    require(abs(math.fsum(dt)/1000.-float(match[1])) < .1)
    pose = [data[k][0] for k in m.POSE]
    require(None not in pose and all(data[k] == [v]*count for k, v in zip(m.POSE, pose)))
    require(all(.99 <= math.hypot(*pose[k:k+3]) <= 1.01 for k in (3, 6)))
    require(abs(sum(x*y for x, y in zip(pose[3:6], pose[6:]))) < .01)

    # Derive the transition indices independently, then check the projected
    # receipts. Reverse begins with an already-visible state and no addition.
    dynamic = data[m.DYNAMIC]
    total = edges[0]["patches"]
    shown = dynamic[0]
    require(shown >= total > 0)
    switches, bounds, changes = [], [], {}
    for i, e in enumerate(edges):
        require(e["capture_origin"] == origin and e["capture_count"] == count and e["patches"] == total)
        near = (e["prefix"]-origin) % 1000
        require(0 < near < count-5 and abs(math.fsum(dt[:near])/1000.-e["age"]) < .1)
        require(e["visible"] == (bool(i%2) != (order == "reverse")))
        observed = None
        if i or not e["visible"]:
            delta = total if e["visible"] else -total
            observed, = (j for j in range(near, near+5) if dynamic[j]-dynamic[j-1] == delta)
            changes[observed] = m.ADDED if e["visible"] else m.REMOVED
        bounds.append(near if observed is None else observed)
        switches.append(dict(**e, near_raw=near, observed_raw=observed,
                             scene_changes=None if observed is None else int(data[changes[observed]][observed])))
    bounds.append(count)
    require(all(b-a > 20 for a, b in zip(bounds, bounds[1:])))
    for k in (m.ADDED, m.REMOVED):
        require([i for i, v in enumerate(data[k]) if v >= total] ==
                [i for i, key in changes.items() if key == k])
    require(dynamic[:bounds[0]] == [shown]*bounds[0])

    windows = []
    for e, a, b in zip(edges, bounds, bounds[1:]):
        require(dynamic[a:b] == [shown if e["visible"] else shown-total]*(b-a))
        lo, hi = a+m.GUARD, b-m.GUARD
        windows.append(dict(visible=e["visible"], begin_raw=lo, end_exclusive=hi, kept=hi-lo,
                            after_both_settled=lo > max(settled), counters=m.summary(data, lo, hi)))
    return dict(order=order, qualification="NOT RUN", gameplay_baseline=False, raw=count,
                guard_rows=m.GUARD, windows=windows, switches=switches, settled_raw=settled,
                wind_at_switches_mps=17.709, reported_pose=pose, peer_pose=None, native_output=None,
                game_thread_restored=True, rendered_restoration_verified=False,
                ended_visible_in_counts=dynamic[-1] == shown, raw_pacing=Capture.pace(dt, 60))
