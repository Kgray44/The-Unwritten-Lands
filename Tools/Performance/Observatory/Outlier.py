"""Inspect the first second after release in a closed, settled Wren paired PIE capture.

Report the slowest interval and a separate landmark selected by GPU counter
coverage, independent of FrameTime. Raw CSV indices are zero based. Scopes
span different clocks and may overlap. No assignment to an actor or endpoint.
"""
import argparse
import csv
import json
import math
from pathlib import Path

from Tools import FrameAudit
from Tools.Performance.Atmosphere import Opening

SKINNING = "Exclusive/RenderThread/STAT_SkinningSceneExtension"
DELAY = "DrawSceneCommand_StartDelay"
WAIT = "Exclusive/GameThread/EventWait"
COUNTS = ("PSO/PSOMisses", "PSO/PSOComputeMisses", "TransientResourceCreateCount", "RHI/DrawCalls")
FIELDS = (*FrameAudit.TIMES, SKINNING, DELAY, WAIT, "Exclusive/RenderThread/EventWait",
          "Exclusive/GameThread/Animation", "Exclusive/GameThread/GarbageCollection",
          "Exclusive/GameThread/CsvProfiler_Stall", "GameThread/WandererHair",
          "GameThread/WandererHiddenHair", "GenesisRainPrepareMs", "GenesisRainSubmitMs", *COUNTS)


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent paired release window")


def measure(header, rows, opening):
    """Consume Opening.check output and its verified second-header rows."""
    window = opening["after_release"]
    require(window and len(rows) == opening["raw"] <= 3000)
    a, b = window["begin_raw"], window["end_exclusive"]
    anchors = opening["anchors"]
    require(a == anchors[1][0]+1 and 5 < a < b <= anchors[2][0] <= len(rows)-5)
    require(header.count("FrameTime") == 1 and all(header.count(k) <= 1 for k in FIELDS))
    indices = {k: header.index(k) for k in FIELDS if k in header}
    gpu = [j for j, name in enumerate(header) if name.startswith("GPU/")]
    require(len({header[j] for j in gpu}) == len(gpu))

    def cell(row, j):
        if j >= len(row) or not row[j]:
            return None
        x = float(row[j])
        require(math.isfinite(x) and x >= 0)
        return x

    samples = {}
    elapsed = 0.
    for i in range(a, b):
        values = {key: cell(rows[i], j) for key, j in indices.items()}
        dt = values["FrameTime"]
        require(dt and elapsed < 1000)
        require(all(values[k].is_integer() for k in COUNTS if values.get(k) is not None))
        passes = [cell(rows[i], j) for j in gpu]
        samples[i] = dict(raw=i, from_ms=elapsed, through_ms=elapsed+dt, values=values,
                          gpu_blank=passes.count(None), gpu_zero=passes.count(0.))
        elapsed += dt
    pace = window["pacing"]
    require(elapsed >= 1000 and b-a == pace["n"] and math.isclose(elapsed, pace["elapsed_s"]*1000))
    peak = max(samples, key=lambda i: samples[i]["values"]["FrameTime"])
    require(samples[peak]["values"]["FrameTime"] == pace["maximum"])

    # Use only complete GPU rows and require a unique positive maximum. Never
    # resolve ties by selecting the slowest row or assigning blanks to zero.
    landmark = None
    if gpu and all(not s["gpu_blank"] for s in samples.values()):
        zeros = max(s["gpu_zero"] for s in samples.values())
        hits = [i for i, s in samples.items() if s["gpu_zero"] == zeros]
        if zeros and len(hits) == 1:
            landmark = hits[0]
    context = sorted({i for center in (peak, landmark) if center is not None
                      for i in range(max(a, center-3), min(b, center+4))})

    def summary(name):
        reported = [(i, s["values"][name]) for i, s in samples.items() if s["values"][name] is not None]
        positive = [(i, v) for i, v in reported if v > 0]
        return dict(blank=b-a-len(reported), zero=len(reported)-len(positive),
                    positive=FrameAudit.summary(v for _, v in positive),
                    peak_raw=max(positive, key=lambda pair: pair[1])[0] if positive else None)

    return dict(release_raw=a-1, release_marker_s=anchors[1][1], wind_raw=anchors[2][0],
                begin_raw=a, end_exclusive=b, peak_raw=peak, most_gpu_zeros_raw=landmark,
                gpu_fields=len(gpu), absent=[k for k in FIELDS if k not in indices],
                release_pacing=pace, retained_pacing=opening["whole"]["pacing"],
                release_fields={k: summary(k) for k in indices},
                context=[samples[i] for i in context],
                retained_scope_coverage=opening["scope_coverage"])


def read(log, profile):
    # Opening owns the route, command, role, close, ID, bound and marker gates.
    # It does not export all row-level counters. Reopen the same stable archive
    # for an allowlisted projection without extending its shared API.
    def stamp():
        st = profile.stat()
        return st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns

    before = stamp()
    opening = Opening.check(log, profile, wren=True, settled=True)
    require(stamp() == before)
    with profile.open(encoding="utf-8-sig", newline="") as stream:
        header, rows, _ = FrameAudit.capture(stream)
    require(stamp() == before)
    return measure(header, rows, opening)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("profile", type=Path)
    args = cli.parse_args()
    try:
        print(json.dumps(read(args.log, args.profile), allow_nan=False, indent=2))
    except (OSError, ValueError, IndexError, KeyError, OverflowError, ZeroDivisionError, csv.Error):
        cli.error("Invalid or mismatched settled Wren archive")
