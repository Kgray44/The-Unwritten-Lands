"""Bind the temporary 053 process-wide cloud-shadow switch to its actual CSV rows."""
from math import isfinite
import re

from Tools import FrameAudit
from .CloudEpisodes import SHADOW

CVAR = "r.VolumetricCloud.ShadowMap"
CLOUD = "GPU/VolumetricCloud"
SIGNALS = ("FrameTime", "GPUTime", SHADOW, CLOUD, "Exclusive/RenderThread/EventWait/Visibility")
PREFIX = r"^\[[\d.:-]+\]\[\s*(\d{1,3})\]"


def require(valid):
    if not valid:
        raise ValueError("Invalid or mismatched cloud-shadow pulse")


def control(command, active):
    switches = [v.strip('"') for v in command.split() if "-cloudshadowpulse" in v.lower()]
    require(switches == (["-CloudShadowPulse"] if active else []))


def commands(text, rows, release, active):
    # Count *every* occurrence. A third command, an unlogged fallback,
    # or an extra receipt makes the diagnostic ambiguous.
    tokens = re.compile(re.escape(CVAR)+r"\b|GENESIS_SHADOW_PULSE", re.I)
    lines = [s for s in text.splitlines() if tokens.search(s)]
    cells = [(i, s) for i, row in enumerate(rows) for s in row[0].split(";") if tokens.search(s)]
    require(len(lines) == (6 if active else 0) and len(cells) == (2 if active else 0))
    if not active:
        return None
    edges = []
    start = text.index("Capture started. CSV ID:")
    stop = text.index('CSVEvent "Cmd: Input.-key W"')
    previous = start
    for state, (i, cell) in enumerate(cells):
        block = lines[state*3:state*3+3]
        pattern = re.escape(CVAR)
        event = re.fullmatch(PREFIX+rf'LogCsvProfiler: Display: CSVEvent "Cmd: {pattern} {state}" \[Frame {i}\]', block[0])
        applied = re.fullmatch(PREFIX+rf'{pattern} = "{state}"', block[1])
        record = re.fullmatch(PREFIX+rf"LogPython: GENESIS_SHADOW_PULSE age=(\d+\.\d{{4}}) enabled={state}", block[2])
        require(event and applied and record and event[1] == applied[1] == record[1])
        for line in block:
            pos = text.index(line)
            require(previous < pos < stop)
            previous = pos
        value = re.fullmatch(rf"Cmd: {pattern} {state}##(\d+\.\d+)", cell)
        require(value and 0 < i < release)
        age, seconds = float(record[2]), float(value[1])
        require(isfinite(age) and isfinite(seconds) and (.6, 1.5)[state] <= age < 2.55)
        edges.append(dict(raw=i, seconds=seconds, world_age=age, enabled=bool(state)))
    a, b = edges
    require(a["raw"] < b["raw"] and a["seconds"] < b["seconds"] and a["world_age"] < b["world_age"])
    return edges


def analyze(text, header, rows, release, active):
    edges = commands(text, rows, release, active)
    if not edges:
        return None
    data = {}
    for name in SIGNALS:
        require(header.count(name) == 1)
        idx = header.index(name)
        data[name] = [float(r[idx]) if len(r) > idx and r[idx] else None for r in rows[:release]]
        require(all(x is None or (isfinite(x) and x >= 0.) for x in data[name]))
    off, on = [e["raw"] for e in edges]

    def window(a, b):
        if b <= a:
            return None
        result = {}
        for key, column in data.items():
            valid = [v for v in column[a:b] if v is not None]
            result[key] = dict(blank=b-a-len(valid), zero=valid.count(0.), stats=FrameAudit.summary(valid))
        return dict(begin_raw=a, end_exclusive=b, counters=result)

    # No assumed GPU delay. Preserve command edges and report contiguous
    # observed zeros separately. A missing row cannot establish a transition.
    shadow = data[SHADOW]
    first = next((i for i in range(off, on) if shadow[i] == 0.), None)
    restored = next((i for i in range(on, release) if shadow[i] and shadow[i] > 0.), None)
    clean = bool(first and restored and all(v is not None and v > 0. for v in shadow[:first])
                 and all(v == 0. for v in shadow[first:restored])
                 and all(v is not None and v > 0. for v in shadow[restored:release]))
    observed = None
    if clean:
        ticks = {}
        for name in ("Ticks/VolumetricCloud", "Ticks/Total"):
            if name not in header:
                continue
            require(header.count(name) == 1)
            j = header.index(name)
            values = [float(r[j]) if len(r) > j and r[j] else None for r in rows[first:restored]]
            require(all(x is None or (x.is_integer() and 0 <= x < 2**31) for x in values))
            ticks[name] = dict(missing=values.count(None), zero=values.count(0.),
                               both_clouds=sum(x == 2 for x in values) if name.endswith("Cloud") else None,
                               reported=FrameAudit.summary(v for v in values if v is not None))
        observed = dict(zero_start_raw=first, resumed_raw=restored, off_lag_rows=first-off,
                        ticks=ticks, resumed_shadow_ms=shadow[restored],
                        on_lag_rows=restored-on, zero_window=window(first, restored),
                        cloud_volume_positive_rows=sum(bool(v) for v in data[CLOUD][first:restored]))
    return dict(commands=edges, observed=observed, before=window(0, off),
                requested_off=window(off, on), requested_on=window(on, release),
                qualification="NOT RUN")
