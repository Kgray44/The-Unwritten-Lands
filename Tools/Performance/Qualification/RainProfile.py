"""Replay a bounded 054–055 fixed-camera Tempest profile. Exclude photography and paired PIE."""
import argparse
import csv
import json
import math
from pathlib import Path
import re

from Tools import FrameAudit
from . import Capture, FirTrial, Wake

FLAGS = ("-unattended -nosplash -NoSound -NoLiveCoding -NoP4 -NoRestoreOpenAssets "
         "-NoSourceControl -NoAutoRecompile -NoThrottling -MeadowAudit -FaceControls "
         "-WaymarkTest -CreekReview -WakeReview -StreamPullback -Deterministic -fps=30 "
         "-DepositBed -CreekFaces -ReachAudit -CreekRainProfile -csvGpuStats -csvCategories=GPUMem "
         "-WadeTest -CoastAudio -GroveTest -RainAudit -CoastShots").split()
CHOICES = {"-"+name+mode: mat for name, mat in (("StormGlint", "M_CreekStorm"), ("CreekRain", "M_CreekRain"),
                                                ("RainDrift", "M_CreekDrift"), ("Facet", "M_CreekFacets"))
           for mode in ("Saved", "Trial")}
CHOICES.update({"-RingFixedTrial": "M_CreekRingFixed", "-RingAgeTrial": "M_CreekRingAge"})
# Exact telemetry at the precision present in all six regular 054/055
# captures. The overhead shot and future drainage routes need separate pins.
RETURN_VIEW = {
    "PosX": 6474.2534, "PosY": -2632.7925, "PosZ": 579.4520,
    "Speed": 0., "Speed2D": 0.,
    "ForwardX": .3783, "ForwardY": -.5289, "ForwardZ": -.7597,
    "UpX": .4420, "UpY": -.6179, "UpZ": .6503,
}
WATER = "GPU/SingleLayerWater"
COLUMNS = ("FrameTime", "GPUTime", WATER, "GPU/SingleLayerWaterDepthPrepass",
           "GPU/VolumetricCloudShadow", "GPU/VolumetricCloud", "PSO/PSOMisses", "PSO/PSOComputeMisses",
           "GameThreadTime", "RenderThreadTime", "RHIThreadTime")
BED = "d3caa1eccfbdea3019b1adb4db3cca3991735afda6ff94678591d250dd662041"
CHANNEL = "e5187fb9812474750a82f85674c49a7547ae43cf30227944bc968f3182847491"


def require(ok):
    if not ok:
        raise ValueError("Unexpected fixed-camera rain profile")


def selector(command):
    launch = '-ExecCmds="py CreekReview.py"'
    require(command.count(launch) == 1)
    rest = command.replace(launch, " ").strip('"')
    words = [w for w in rest.split() if w.startswith("-")]
    require(not any(re.search(r"-[A-Za-z]", w) for w in rest.split() if not w.startswith("-")))
    selected, = [w for w in words if w in CHOICES]
    port, = [w for w in words if re.fullmatch(r"-ModelContextProtocolPort=\d{1,5}", w)]
    require(sorted(words) == sorted([*FLAGS, selected, port]))
    require(not Capture.SHOT.search(rest.replace("-CoastShots", "")))
    return selected


def parse(text):
    Capture.exclude_staging(text)
    require(not Wake.BAD.search(text) and not FirTrial.SELECTOR.search(text))
    command, = re.findall(r"LogInit: Command Line: (.*)", text)
    arm = selector(command)
    name = CHOICES[arm]
    # Match one ordered series. In particular, material=None can pass
    # CreekReview when invoked with no explicit trial or saved selector.
    keys = re.compile(r"GENESIS_(?:ISLAND|STORM|GLINT|SLATE|RILL|BED|CHANNEL|PULLBACK|FACE|CREEK_FACE|"
                      r"RAIN_SERIES|RAIN_PROFILE)\b|Capture started\. CSV ID:|CSVEvent \"Cmd:|"
                      r"Capture Ended\. Writing CSV|LogCsvProfiler: Display:\s+Frames :|LogExit: Exiting\.|Log file closed,")
    records = iter(line[m.start():].strip() for line in text.splitlines() if (m := keys.search(line)))

    def take(pattern):
        item = re.fullmatch(pattern, next(records, ""))
        require(item)
        return item

    for _ in range(2):
        take(r"GENESIS_ISLAND digest=6670f321 vertices=66049 .*")
    for row in ("GENESIS_STORM RainScatter=0.4200", "GENESIS_STORM WaterSpecular=0.2100",
                f"GENESIS_GLINT material={name} Relief=1.0000", f"GENESIS_GLINT material={name} GrainRelief=0.2050",
                "GENESIS_SLATE contrast=0.530 cover=0.780", "GENESIS_RILL recipe (1166, 512.0, 84.0, 4)",
                "GENESIS_RILL reverse=92 width_cm=140..550", "GENESIS_BED digest="+BED,
                "GENESIS_CHANNEL digest="+CHANNEL):
        take(re.escape(row))
    take(r"GENESIS_PULLBACK case=return along_cm_s=-52\.130 aim=<Struct 'Vector' "
         r"\(0x[0-9a-fA-F]{16}\) \{x: 6593\.479707, y: -2799\.476551, z: 340\.051952\}>")
    take(r"GENESIS_FACE selected=3 from=1\.000 sea=1\.000")
    take(r"GENESIS_FACE settled=3 air=2\.800 swell=1\.880")
    take(r"GENESIS_CREEK_FACE slot=3 title=Ocean Tempest rain=0\.657 runoff=0\.502")
    uid = take(r"Capture started\. CSV ID: ([a-fA-F0-9]{32})")[1]
    take(r'CSVEvent "Cmd: CsvProfile STOP" \[Frame 359\]')
    series = take(r"GENESIS_RAIN_SERIES ((?:[01]\.\d{4},){23}[01]\.\d{4})")[1]
    require(series.split(",") == ["0.6574", "0.7906", "0.9027", "0.9758"]+["1.0000"]*20)
    take(r"Capture Ended\. Writing CSV to file : .+")
    take(r"LogCsvProfiler: Display:\s+Frames : 360")
    take("GENESIS_RAIN_PROFILE PASS material="+name)
    take(r"LogExit: Exiting\.")
    take("Log file closed, .+")
    require(next(records, None) is None)
    return uid, arm


def fixed_view(header, rows):
    require(len(rows) == 360)
    for field, expected in RETURN_VIEW.items():
        name = "View/"+field
        require(header.count(name) == 1)
        i = header.index(name)
        # Check both untrimmed ends too. A stationary but displaced view
        # or a single one-frame jump can invalidate the temporal history.
        require(all(i < len(row) and float(row[i]) == expected for row in rows))
    return dict(route="v4-return", stationary_rows=len(rows), fields=len(RETURN_VIEW))


def summarize(header, rows):
    require(len(rows) == 360 and all(rows) and all(not r[0] for r in rows[:-1]))
    require(re.fullmatch(r"Cmd: CsvProfile STOP##\d{1,3}\.\d{6}", rows[-1][0]))
    stats = {}
    for name in COLUMNS:
        require(header.count(name) <= 1)
        if name not in header:
            require(name not in ("FrameTime", "GPUTime", WATER))
            stats[name] = None
            continue
        column = header.index(name)
        values = [float(row[column]) for row in rows[5:-5] if len(row) > column and row[column]]
        require(all(math.isfinite(v) and v >= 0 for v in values))
        if name in ("FrameTime", "GPUTime", WATER):
            require(len(values) == 350 and all(values))
        stats[name] = dict(reported=FrameAudit.summary(values), blank=350-len(values), zeros=values.count(0.))
        if name.startswith("PSO/"):
            stats[name]["sum"] = math.fsum(values) if values else None
    return stats


def windows(header, rows):
    # After summarize validated all retained values, compare complete
    # simulation seconds 1..10. The outer seconds are affected by trimming.
    # These windows share a process and are not independent runs.
    index = {name: header.index(name) for name in COLUMNS if name in header}

    def sample(i):
        row = rows[i]
        return dict(raw=i, counters={name: float(row[j]) if j < len(row) and row[j] else None
                                    for name, j in index.items()})

    worst = max(range(5, 355), key=lambda i: float(rows[i][index["FrameTime"]]))
    blocks = []
    for first in range(30, 330, 30):
        medians = {name: FrameAudit.summary(float(row[index[name]]) for row in rows[first:first+30])["median"]
                   for name in ("FrameTime", "GPUTime", WATER)}
        blocks.append(dict(begin_raw=first, end_exclusive=first+30, medians=medians))
    return dict(inner_seconds=blocks, peak_raw=worst,
                peak_context=[sample(i) for i in range(max(5, worst-2), min(worst+3, 355))])


def check(log, profile, seen):
    require(log.stat().st_size <= 64 << 20)
    uid, arm = parse(log.read_text(encoding="utf-8-sig", errors="replace"))
    require(uid.upper() not in seen)
    verify = lambda command: require(selector(command) == arm)
    header, rows, _ = Capture.read_csv(profile, expected_id=uid, check_command=verify, rain_profile=True)
    view = fixed_view(header, rows)
    stats = summarize(header, rows)
    seen.add(uid.upper())
    return dict(material=CHOICES[arm], selector=arm, mode="fixed-step PIE", face=3, recipe=4,
                rain_samples=24, retained=350, view=view, counters=stats, windows=windows(header, rows))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--pair", type=Path, nargs=2, metavar=("LOG", "CSV"), action="append", required=True)
    args = cli.parse_args()
    try:
        require(len(args.pair) <= 24)
        seen_ids = set()
        print(json.dumps([check(log, profile, seen_ids) for log, profile in args.pair], indent=2, allow_nan=False))
    except (ValueError, IndexError, OSError, csv.Error, OverflowError):
        cli.error("Invalid or mismatched rain profile")
