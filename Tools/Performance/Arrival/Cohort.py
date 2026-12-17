"""Count recurring pre-exit PSO misses across independent Development smoke launches."""
import argparse
import json
from pathlib import Path
import re
from statistics import median

from . import Replay

# Only the private directory and log path vary on the Core 040–049 route.
VALUE = r'(?:"[^"\r\n]+"|[^\s"]+)'
COMMAND = re.compile(
    r'LogInit: Command Line: -unattended -NoSound -nosplash -RenderOffscreen -MeadowAudit '
    r'-ResX=1280 -ResY=720 -Windowed -UserDir='+VALUE+r' -SaveToUserDir -abslog='+VALUE+
    r' -benchmark -fps=60 -seconds=4 -LogCmds="LogCharacterMovement VeryVerbose" -ExecCmds="Input\.\+key W"')
KINDS = ("graphics", "compute")
WINDOWS = ("before_motion", "motion_through_3", "motion_after_3")


def spread(values):
    return dict(min=min(values), median=median(values), max=max(values)) if values else None


class Launch:
    def __init__(self):
        self.events = []
        self.windows = {label: set() for label in WINDOWS}
        self.late = []

    def command(self, line):
        if not COMMAND.fullmatch(line):
            raise ValueError("Different smoke controls")

    def miss(self, kind, key, frame, stamp, region):
        if len(self.events) >= 4096:
            raise ValueError("Too many records")
        self.events.append(((kind, key), frame, stamp, region))

    def finish(self, markers):
        self.start = markers["load"]
        self.end = markers["closed"]
        for identity, frame, stamp, region in self.events:
            if (not markers["init"] <= stamp <= markers["quit"] or frame > 240
                    or (region == "before_probe_motion" and stamp > markers["motion"])
                    or (region == "after_probe_motion" and stamp < markers["motion"])):
                raise ValueError("Outside the reviewed launch window")
            if region == "before_probe_motion":
                label = WINDOWS[0]
            elif region == "after_probe_motion":
                label = WINDOWS[1 if frame <= 3 else 2]
            else:
                raise ValueError("Missing movement probe")
            self.windows[label].add(identity)
            if label == WINDOWS[2]:
                self.late.append((frame, round((stamp-markers["init"]).total_seconds()*1000)))


def counts(sets):
    common = set.intersection(*sets)
    union = set.union(*sets)
    return {kind: dict(common=sum(k == kind for k, _ in common),
                       union=sum(k == kind for k, _ in union),
                       per_launch=spread([sum(k == kind for k, _ in s) for s in sets]))
            for kind in KINDS}


def audit(paths, *, launch=Launch):
    if not 2 <= len(paths) <= 32:
        raise ValueError("Use 2 to 32 independent closed launches")
    runs, reports, sets = [], [], []
    for path in paths:
        run = launch()
        report, missed = Replay.replay(path, observer=run)
        if (report["binary"] != "UnwrittenLands" or report["configuration"] != "Development"
                or (reports and reports[0]["engine"] != report["engine"])
                or report["floor_probes"] != 240 or report["final_dx_cm"] < 1500
                or not missed or any(max(r.start, run.start) <= min(r.end, run.end) for r in runs)):
            raise ValueError("Missing evidence, repeated launch or incompatible mode")
        runs.append(run)
        reports.append(report)
        sets.append(missed)

    spans = [r["shutdown_log_intervals"] for r in reports]
    bands = [s for s in spans if s is not None]
    warnings = [s for s in bands if s["slate_to_first_pso_warning_ms"] is not None]
    return dict(schema=1, launches=len(runs), engine=reports[0]["engine"], qualification="NOT RUN",
                unique_before_exit=counts(sets),
                windows={k: counts([r.windows[k] for r in runs]) for k in WINDOWS},
                duplicates_within_launch=sum(len(r.events)-len(s) for r, s in zip(runs, sets)),
                late_launches=sum(bool(r.late) for r in runs),
                first_late_frame=spread([min(f for f, _ in r.late) for r in runs if r.late]),
                first_late_ms_from_init=spread([min(t for _, t in r.late) for r in runs if r.late]),
                motion_probe_ms_from_init=spread([r["init_to_first_forward_probe_ms"] for r in reports]),
                stable_cache_open_errors=spread([r["pso"]["stable_cache_open_errors"] for r in reports]),
                exit_ms=spread([r["shutdown_ms"] for r in reports]),
                exit_bands=len(bands), bands_with_warning=len(warnings),
                slate_to_pre_exit_ms=spread([s["slate_to_pre_exit_ms"] for s in bands]),
                warning_to_pre_exit_ms=spread([s["slate_to_pre_exit_ms"]-s["slate_to_first_pso_warning_ms"]
                                                for s in warnings]))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("logs", nargs="+", type=Path)
    args = cli.parse_args()
    try:
        print(json.dumps(audit(args.logs), indent=2, allow_nan=False))
    except Replay.Deferred:
        raise SystemExit(75)
    except (ValueError, OSError, KeyError, IndexError, OverflowError):
        cli.error("Use complete, independent, compatible packaged smoke evidence")
