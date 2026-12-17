"""Two independent 060 Ocean Tempest outlet diagnostics. No FPS attribution."""
import argparse
import json
import math
from pathlib import Path
import re

from Tools import FrameAudit
from . import Capture, Drainage, Wake


FLAGS = ('-unattended -nosplash -NoSound -NoLiveCoding -NoP4 -NoRestoreOpenAssets '
         '-ExecCmds="py CreekReview.py" -NoSourceControl -NoAutoRecompile '
         '-ModelContextProtocolPort=PORT -NoThrottling -MeadowAudit -FaceControls -WaymarkTest '
         '-CreekReview -StoneAudit MODE-OutletCost -csvGpuStats -csvCategories=GPUMem '
         '-OutletReview -ReachAudit -WashedReview -DepositBed -OutletSaved -WadeTest -CoastAudio '
         '-GroveTest -RainAudit')
BED = "85ca1cbe8f2881de019f74d9977bbc824d8e4cbd8b5ae78c7e88236e86cf5db6"
CHANNEL = "9e1852cbb299a7879db00da6b11d6e9865fc3c967ab124c2a4db8ea0b506c7a9"
POSE = dict(PosX=11631.96, PosY=-1667.184, PosZ=163., Speed=0., Speed2D=0.,
            ForwardX=.9313, ForwardY=.2, ForwardZ=-.3044, UpX=.2977, UpY=.063916, UpZ=.9525)
TIMES = ("FrameTime", "GPUTime", "GPU/SingleLayerWater", "GPU/SingleLayerWaterDepthPrepass")
COLUMNS = (*TIMES, "GPU/ShadowDepths", "GPU/VolumetricCloudShadow", "RHI/DrawCalls", "RHI/PrimitivesDrawn",
           "GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB", "PSO/PSOMisses", "PSO/PSOComputeMisses")


def require(ok):
    if not ok:
        raise ValueError("Inconsistent tidal timing capture")


def control(line, coarse):
    line, n = re.subn(r"(?<=-ModelContextProtocolPort=)\d{1,5}\b", "PORT", line)
    require(n == 1)
    # UE's CSV metadata may include the local project prefix. Never emit it.
    line = re.sub(r'^[^"\r\n]*?\.uproject" ', "", line)
    require(line.removesuffix('"') == FLAGS.replace("MODE", "-CoarseOutlet " if coarse else ""))


def grids(text, coarse, count):
    records = [line[m.start():].strip() for line in text.splitlines()
               if (m := re.search(r"GENESIS_(?:OUTLET_GRID|SEA|ISLAND)\b", line))]
    require(len(records) == 3*count)
    reports = []
    expected = (0, 16) if coarse else (2147, 70920)
    for i in range(0, len(records), 3):
        grid = re.fullmatch(r"GENESIS_OUTLET_GRID added=(\d+) cache_bytes=(\d+)", records[i])
        sea = re.fullmatch(r"GENESIS_SEA vertices=(\d+) triangles=(\d+) depth_m=5\.00 build_ms="+Drainage.TWO,
                           records[i+1])
        require(grid and sea and records[i+2].startswith("GENESIS_ISLAND digest=84252641 vertices=66049 "))
        n, cache = map(int, grid.groups())
        require((n, cache) == expected and (int(sea[1]), int(sea[2])) == (81192+n, 161358+2*n))
        require(float(sea[3]) > 0.)
        reports.append(dict(added=n, cache_bytes=cache, vertices=int(sea[1]), triangles=int(sea[2]),
                            build_ms=float(sea[3])))
    return reports


def parse(text, coarse):
    Capture.exclude_staging(text, outlet_cost=True)
    require(not Wake.BAD.search(text))
    command, = re.findall(r"^LogInit: Command Line: (.*)$", text, re.M)
    control(command, coarse)
    stream, take = Drainage.sequence(text)
    builds = [Drainage.build(take, "outlet") for _ in range(2)]
    take(r"GENESIS_RILL recipe \(1166, 512\.0, 84\.0, 5\)")
    take(r"GENESIS_RILL reverse=48 width_cm=140\.\.620")
    take("GENESIS_BED digest="+BED)
    take("GENESIS_CHANNEL digest="+CHANNEL)
    take("GENESIS_PHOTO clean=1")
    take(r"LogExit: Exiting\.")
    take("Log file closed, .+")
    require(next(stream, None) is None)
    keys = re.compile(r'GENESIS_(?:FACE|TIDAL_\w+)\b|Capture started\. CSV ID:|CSVEvent "Cmd:|'
                      r'Capture Ended\. Writing CSV|LogCsvProfiler: Display:\s+Frames :|LogExit: Exiting\.')
    records = iter(line[m.start():].strip() for line in text.splitlines() if (m := keys.search(line)))

    def event(pattern):
        match = re.fullmatch(pattern, next(records, ""))
        require(match)
        return match

    event(r"GENESIS_FACE selected=3 from=1\.000 sea=1\.000")
    event(r"GENESIS_FACE settled=3 air=2\.800 swell=1\.880")
    view = event(r"GENESIS_TIDAL_VIEW face=3 title=Ocean Tempest eye=<Struct 'Vector' \(0x[a-fA-F0-9]{16}\) "
                 r"\{x: 11631\.959701, y: -1667\.183976, z: 163\.000000\}> t=(\d+\.\d{4})")
    require(10 <= float(view[1]) <= 10.25)
    uid = event(r"Capture started\. CSV ID: ([a-fA-F0-9]{32})")[1]
    stop = event(r'CSVEvent "Cmd: CsvProfile STOP" \[Frame (\d+)\]')
    event(r"Capture Ended\. Writing CSV to file : .+")
    size = int(event(r"LogCsvProfiler: Display:\s+Frames : (\d+)")[1])
    require(size == int(stop[1])+1)
    event("GENESIS_TIDAL_COST PASS")
    event(r"LogExit: Exiting\.")
    require(next(records, None) is None and "Log file closed," in text.rstrip().splitlines()[-1])
    return uid, size, dict(coarse=coarse, builds=builds, sea=grids(text, coarse, 2), view_t=float(view[1]))


def summarize(header, rows):
    require(100 <= len(rows) <= 3000 and all(row and not row[0] for row in rows[:-1]))
    stop = re.fullmatch(r"Cmd: CsvProfile STOP##(\d+\.\d{6})", rows[-1][0])
    require(stop and 12 <= float(stop[1]) < 12.25)
    for name, value in POSE.items():
        require(header.count("View/"+name) == 1)
        j = header.index("View/"+name)
        require(all(j < len(row) and float(row[j]) == value for row in rows))
    stats, values = {}, {}
    for field in COLUMNS:
        require(header.count(field) == 1)
        j = header.index(field)
        col = [float(r[j]) if j < len(r) and r[j] else None for r in rows]
        require(all(v is None or math.isfinite(v) and v >= 0 for v in col))
        if field in TIMES:
            require(all(col))
        values[field] = col[5:-5]
        known = [x for x in values[field] if x is not None]
        stats[field] = dict(zero=known.count(0), blank=len(rows)-10-len(known), reported=FrameAudit.summary(known))
        if field == "FrameTime":
            require(abs(math.fsum(col)*.001-float(stop[1])) < .12)
    used, budget = (values["GPUMem/Local"+name+"MB"] for name in ("Used", "Budget"))
    spare = [b-u for u, b in zip(used, budget) if u and b]
    return dict(raw=len(rows), pacing=Capture.pace(values["FrameTime"], 60), counters=stats,
                valid_budget_pairs=len(spare), min_valid_spare_mib=min(spare, default=None))


def check(log, csv, coarse):
    require(log.stat().st_size <= 32 << 20)
    uid, count, evidence = parse(log.read_text(encoding="utf-8-sig", errors="replace"), coarse)
    header, rows, _ = Capture.read_csv(csv, expected_id=uid, check_command=lambda line: control(line, coarse),
                                       outlet_cost=True)
    require(len(rows) == count)
    return dict(**evidence, **summarize(header, rows), mode="PIE fixed camera", shader_identity=None,
                native_output=None, gameplay_baseline=False)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("profile", type=Path)
    cli.add_argument("--coarse", action="store_true")
    args = cli.parse_args()
    try:
        print(json.dumps(check(args.log, args.profile, args.coarse), indent=2, allow_nan=False))
    except (ValueError, OSError, IndexError, OverflowError):
        cli.error("Unsupported or inconsistent outlet evidence")
