"""Separate slow runtime creations, D3D12 waits and motion on a closed smoke cohort."""
import argparse
from collections import Counter
import json
import ntpath
from pathlib import Path
import re

from Tools import FrameAudit
from . import Cohort, Replay


USER = re.compile("-UserDir=("+Cohort.VALUE+") -SaveToUserDir")
BASE = '-LogCmds="LogCharacterMovement VeryVerbose"'
VERBOSE = '-LogCmds="LogCharacterMovement VeryVerbose,LogPSOHitching Verbose"'
DETAIL = re.compile(r"LogPSOHitching: Verbose: Runtime (graphics|compute) PSO creation hitch "
                    r"\((\d{1,7}\.\d{2}) msec\) for Resource [^\r\n]* in Pass [^\r\n]* "
                    r"\(precache status: [^)\r\n]+\)(?: - Breadcrumbs: [^\r\n]*)?")
TOTAL = re.compile(r"LogPSOHitching: "+Replay.HITCH.pattern+r"\.")
WAIT = re.compile(r"LogD3D12RHI: "+Replay.WAIT.pattern)
BEFORE = "before_probe_motion"


def require(value):
    if not value:
        raise ValueError("Incompatible packaged startup evidence")


class Startup(Cohort.Launch):
    def __init__(self, verbose):
        super().__init__()
        self.verbose = verbose
        self.totals, self.waits, self.costs = [], [], []
        self.motion_frame = self.user = None
        self.slate = {}
        self.floor_tick = None

    def command(self, line):
        if self.verbose:
            require(line.count(VERBOSE) == 1)
            line = line.replace(VERBOSE, BASE)
        super().command(line)
        raw, = USER.findall(line)
        self.user = ntpath.normcase(ntpath.normpath(raw.strip('"')))

    def startup(self, frame, stamp, body, region, *, initialized):
        if initialized and frame == 0:
            for key, prefix in (("begin", "LogSlate: Display: Flushing composite font cache on Game thread."),
                                ("end", "LogSlate: Slate font cache was flushed")):
                if body.startswith(prefix):
                    require(key not in self.slate)
                    self.slate[key] = stamp
        if (initialized and frame == 1 and self.floor_tick is None and
                body.startswith("LogCharacterMovement:") and Replay.FLOOR.search(body)):
            self.floor_tick = stamp
        if region != BEFORE and self.motion_frame is None:
            self.motion_frame = frame
        if "WAYFINDER transition=" in body or "WAYFINDER condition=" in body:
            raise ValueError("Keep the menu diagnostic separate")
        if body.startswith("LogPSOHitching:") and "creation hitches so far" in body:
            m = TOTAL.fullmatch(body)
            require(m and len(self.totals) < 256)
            total, graphics, compute, cached = map(int, m.groups())
            # UE samples distinct atomics. Retain a split mismatch as evidence.
            require(total == (len(self.totals)+1)*50 and max(graphics, compute, cached) <= 2**32-1)
            self.totals.append((frame, stamp, region, total, graphics, compute, cached))
        elif "Waited for PSO creation" in body:
            m = WAIT.fullmatch(body)
            require(m and len(self.waits) < 512 and 0 < float(m[1]) < 1e7)
            self.waits.append((frame, stamp, region, float(m[1])))
        elif body.startswith("LogPSOHitching:") and "PSO creation hitch (" in body:
            m = DETAIL.fullmatch(body)
            require(self.verbose and m and len(self.costs) < 16384 and float(m[2]) > 0)
            self.costs.append((frame, stamp, region, m[1], float(m[2])))

    def finish(self, markers):
        super().finish(markers)
        require(self.motion_frame is not None and 0 <= self.motion_frame <= 240)
        require(markers["floor"] <= markers["motion"])
        for records in (self.totals, self.waits, self.costs):
            for frame, stamp, region, *_ in records:
                require(0 <= frame <= 240 and markers["init"] <= stamp <= markers["quit"])
                require(stamp <= markers["motion"] if region == BEFORE else stamp >= markers["motion"])

        def elapsed(stamp):
            return round((stamp-markers["init"]).total_seconds()*1000)

        def milestone(records):
            if not records:
                return None
            frame, stamp, _, total, graphics, compute, cached = records[-1]
            return dict(frame=frame, from_init_ms=elapsed(stamp), at_least=total, graphics=graphics,
                        compute=compute, precached=cached, split_skew=graphics+compute-total)

        def waits(region):
            selected = [(f, t, ms) for f, t, r, ms in self.waits if r == region]
            if not selected:
                return None
            return dict(warnings=len(selected), max_threshold_ms=max(v[2] for v in selected),
                        first_from_init_ms=elapsed(selected[0][1]), last_from_init_ms=elapsed(selected[-1][1]))

        details = None
        if self.verbose:
            # Do not treat verbosity suppression / truncated records as zero time.
            lower = self.totals[-1][3] if self.totals else 0
            require(self.costs and lower <= len(self.costs) < lower+50)
            details = {}
            for kind in Cohort.KINDS:
                times = [v for v in self.costs if v[3] == kind]
                # Per-kind counters advance after the individual verbose line
                # and can be ahead of the total printed by a concurrent thread.
                if self.totals:
                    require(len(times) >= self.totals[-1][4 if kind == "graphics" else 5])
                details[kind] = dict(logged=len(times), before_motion=sum(v[2] == BEFORE for v in times),
                                     elapsed_ms=FrameAudit.summary(v[4] for v in times))
        slate = None
        if self.slate:
            require(set(self.slate) == {"begin", "end"})
            begin, end = self.slate["begin"], self.slate["end"]
            require(markers["init"] <= begin <= end <= markers["motion"])
            if self.floor_tick:
                require(end <= self.floor_tick <= markers["motion"])
            slate = dict(begin_ms=elapsed(begin), end_ms=elapsed(end), span_ms=elapsed(end)-elapsed(begin),
                         to_motion_ms=elapsed(markers["motion"])-elapsed(end),
                         latest_milestone=milestone([e for e in self.totals if begin <= e[1] <= end]),
                         wait_warnings=sum(begin <= e[1] <= end for e in self.waits))
        self.result = dict(first_floor_ms=elapsed(markers["floor"]), frame_zero_slate=slate,
                           frame_one_floor_ms=elapsed(self.floor_tick) if self.floor_tick else None,
                           first_motion_ms=elapsed(markers["motion"]), motion_frame=self.motion_frame,
                           through_frame_zero=milestone([e for e in self.totals if e[0] == 0]),
                           before_motion=milestone([e for e in self.totals if e[2] == BEFORE]),
                           last_before_exit=milestone(self.totals),
                           milestones=len(self.totals), skewed_splits=sum(g+c != n for _, _, _, n, g, c, _ in self.totals),
                           waits_before_motion=waits(BEFORE), waits_after_motion=waits("after_probe_motion"),
                           slow_creations=details, input_receipt_ms=None, menu_ready_ms=None, displayed_response_ms=None)


def audit(paths, *, verbose=False):
    runs = []

    def launch():
        runs.append(Startup(verbose))
        return runs[-1]

    report = Cohort.audit(paths, launch=launch)
    groups = Counter(r.user for r in runs)
    require(None not in groups)
    spans = [r.result["frame_zero_slate"] for r in runs if r.result["frame_zero_slate"]]
    return dict(schema=1, arm="verbose" if verbose else "stock", distinct_user_dir_strings=len(groups),
                slate_coverage=len(spans), slate_span_ms=Cohort.spread([s["span_ms"] for s in spans]),
                after_slate_ms=Cohort.spread([s["to_motion_ms"] for s in spans]),
                cohort=report, launches=[r.result for r in runs], cache_temperature=None,
                input_latency_ms=None, qualification="NOT RUN")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("logs", nargs="+", type=Path)
    cli.add_argument("--verbose", action="store_true", help="Require the isolated verbose PSO arm")
    args = cli.parse_args()
    try:
        print(json.dumps(audit(args.logs, verbose=args.verbose), indent=2, allow_nan=False))
    except Replay.Deferred:
        raise SystemExit(75)
    except (OSError, ValueError, KeyError, IndexError, OverflowError):
        cli.error("Use independent, complete packaged Development startup logs with matching controls")
