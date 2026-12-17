"""Validate a temporary grass visibility diagnostic in two PIE worlds."""
import math
import re
from Tools import FrameAudit

TAG = "GENESIS_MEADOW_PULSE"
PREFIX = r"^\[[\d.:-]+\]\[\s*(\d{1,3})\]LogPython: "
DYNAMIC = "SceneCulling/NumDynamicInstances"
ADDED = "SceneCulling/NumAddedInstances"
REMOVED = "SceneCulling/NumRemovedInstances"
POSE = tuple("View/" + axis + xyz for axis in ("Pos", "Forward", "Up") for xyz in "XYZ")
COUNTERS = ("FrameTime", "GPUTime", "RHI/DrawCalls", "DrawCall/Basepass", "DrawCall/RenderVelocities",
            "DrawCall/BeginOcclusionTests", "GPU/Basepass", "GPU/RenderVelocities",
            "GPU/ShadowDepths", "GPU/TemporalSuperResolution", "GPUSceneInstanceCount", DYNAMIC)
GUARD = 8


def require(valid):
    if not valid:
        raise ValueError("Missing or inconsistent meadow visibility evidence")


def receipts(command, text, meadow, steady=None):
    require([w.strip('"') for w in command.split() if "-meadowpulse" in w.lower()] == ["-MeadowPulse"])
    require(text.lower().count(TAG.lower()) == 4)
    start = text.index("Capture started. CSV ID:")
    stop = text.index('CSVEvent "Cmd: CsvProfile STOP"')
    stamp = r"^\[[\d.:-]+\]\[\s*(\d{1,3})\]LogCsvProfiler: Display: Capture "
    begin, = re.finditer(stamp+"Starting$", text, re.M)
    finish, = re.finditer(stamp+"Ending$", text, re.M)
    require(begin.start() < start < stop < finish.start())
    marks = list(re.finditer(PREFIX + TAG + r" age=(\d{1,2}\.\d{4}) visible=([01]) "
                             r"batches=(\d{1,3}) patches=(\d{1,6})$", text, re.M))
    require(len(marks) == 4)
    edges = []
    times = (.5, 2.5, 4.5, 6.5) if steady else (3.3, 5.3, 7.6, 9.6)
    if steady:
        require(steady in ("direct", "reverse") and text.lower().count("genesis_meadow_steady") == 1)
        done, = re.finditer(PREFIX + r"GENESIS_MEADOW_STEADY PASS wind=17\.709 restored$", text, re.M)
        require(stop < done.start() < finish.start() and
                (int(done[1])+1) % 1000 == int(finish[1]))
    for i, (m, target) in enumerate(zip(marks, times)):
        age = float(m[2])
        visible = bool(i%2) != (steady == "reverse")
        require(start < m.start() < stop and target <= age < target+.25 and int(m[3]) == visible)
        require(int(m[4]) == meadow["host"] + meadow["peer"] <= int(m[5]))
        edges.append(dict(prefix=int(m[1]), age=age, visible=visible, batches=int(m[4]), patches=int(m[5]),
                          capture_origin=int(begin[1]), capture_count=(int(finish[1])-int(begin[1])) % 1000))
    require(len({e["patches"] for e in edges}) == 1)
    return edges


def columns(header, rows):
    data = {}
    for name in (*COUNTERS, ADDED, REMOVED, *POSE):
        require(header.count(name) == 1)
        i = header.index(name)
        column = [float(row[i]) if len(row) > i and row[i] else None for row in rows]
        require(all(v is None or (math.isfinite(v) and (name in POSE or v >= 0.)) for v in column))
        data[name] = column
    return data


def summary(data, lo, hi):
    sample = {}
    for name in COUNTERS:
        col = data[name][lo:hi]
        known = [v for v in col if v is not None]
        sample[name] = dict(missing=col.count(None), zeros=known.count(0.), reported=FrameAudit.summary(known))
    return sample


def analyze(edges, positions, header, rows, anchors):
    # CSV contains no grass marker. First project the log receipt near a
    # row using twelve independent input/stop stamps. Then require a unique
    # scene-count step with the requested sign and magnitude near each row.
    require(positions and positions["command_anchors"] == 12)
    _, release, wind, restore, _ = (i for i, _ in anchors)
    end = len(rows)-5
    data = columns(header, rows)

    def numbers(key, start, stop):
        part = data[key][start:stop]
        require(len(part) == stop-start and all(v is not None and v.is_integer() for v in part))
        return part

    dynamic = data[DYNAMIC]
    offset = positions["prefix_minus_raw"]
    switches = []
    for edge in edges:
        require(edge["capture_origin"] == offset and edge["capture_count"] == len(rows))
        proposed = edge["prefix"]-offset
        require(release < proposed and proposed+5 < end)
        added = edge["visible"]
        total = edge["patches"]
        field = ADDED if added else REMOVED
        numbers(DYNAMIC, proposed-1, proposed+5)
        numbers(field, proposed, proposed+5)
        matches = [j for j in range(proposed, proposed+5)
                   if (dynamic[j]-dynamic[j-1] == (total if added else -total) and data[field][j] >= total)]
        require(len(matches) == 1)
        j, = matches
        switches.append(dict(**edge, near_raw=proposed, observed_raw=j, scene_changes=int(data[field][j])))
    a, b, c, d = [s["observed_raw"] for s in switches]
    require(release < a < wind < b < c < restore < d < end)
    require(all(y-x > 20 for x, y in zip((a, b, c, d), (b, c, d, len(rows)))))
    # Preserve all timed intervals in Opening. Here, only compare the
    # suffix with a fixed reported pose and settled scene after movement.
    # The primary View fields cannot establish peer pose or actual FOV.
    shown = dynamic[a-1]
    hidden = shown-edges[0]["patches"]
    require(hidden >= 0)
    pose = [tuple(data[k][j] for k in POSE) for j in range(len(rows))]
    require(None not in pose[a] and all(.99 <= math.hypot(*pose[a][k:k+3]) <= 1.01 for k in (3, 6)))
    start = a
    while start > release and pose[start-1] == pose[a] and dynamic[start-1] == shown:
        start -= 1
    require(start+2*GUARD < a and all(p == pose[a] for p in pose[start:end]))
    for lo, hi, n in ((start, a, shown), (a, b, hidden), (b, c, shown), (c, d, hidden), (d, end, shown)):
        require(all(v == n for v in dynamic[lo:hi]))
        require(not any(v >= edges[0]["patches"] for key in (ADDED, REMOVED) for v in numbers(key, lo+1, hi)))

    # Split at wind inputs even when this leaves no usable rows. Exclude
    # transition neighborhoods symmetrically. No visibility or latency
    # inference from GPUSceneInstanceCount or one zero-fill draw cell.
    cuts = (start, a, wind, b, c, restore, d, end)
    windows = []
    labels = ["released"]*2 + ["wind_change"]*3 + ["restored"]*2
    for i, (lo, hi) in enumerate(zip(cuts, cuts[1:])):
        n = max(0, hi-lo-2*GUARD)
        windows.append(dict(begin_raw=lo, end_exclusive=hi, kept=n, visible=i in (0, 3, 6),
                            input=labels[i],
                            counters=summary(data, lo+GUARD, hi-GUARD) if n else None))
    return dict(qualification="NOT RUN", switches=switches, guard_rows=GUARD, windows=windows,
                constant_pose_from_raw=start, peer_pose=None, native_output=None, gameplay_baseline=False)
