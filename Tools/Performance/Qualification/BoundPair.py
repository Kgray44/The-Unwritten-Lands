"""Offline RainWalk skyward and tidal screenshot comparisons, no timing verdict."""
import argparse
import json
import re
from pathlib import Path

from . import WetRain as wet

COMMON = ('-unattended -nosplash -NoSound -NoLiveCoding -NoP4 -NoRestoreOpenAssets '
          '-ExecCmds="py {}.py" -NoSourceControl -NoAutoRecompile '
          '-ModelContextProtocolPort=PORT -NoThrottling -MeadowAudit ')
SKY = COMMON.format("RainWalk") + "-WaymarkTest -RainWalk -RainSky -RainAudit -Deterministic -benchmark -fps=60"
WATER = COMMON.format("CreekReview") + (
    "-FaceControls -WaymarkTest -CreekReview -StoneAudit -OutletFaces -OutletSprayReview -OutletSprayAudit "
    "-Deterministic -benchmark -fps=60 -OutletReview -ReachAudit -WashedReview -DepositBed -OutletSaved "
    "-WadeTest -CoastAudio -GroveTest -RainAudit -CoastShots")


def check(text, kind, verify):
    wet.require(kind in ("sky", "tidal") and len(text) <= 32 << 20)
    wet.require(not re.search(r"GENESIS_REVIEW YIELD|GENESIS_\w+ FAIL|: Error:|Ensure condition failed|"
                              r"Fatal error|marking job queue overflow|out of video memory|Capture started\. CSV ID:",
                              text, re.I))
    wet.require(wet.verification(text) == verify)
    command, = re.findall(r"LogInit: Command Line: ([^\r\n]+)", text)
    command, n = re.subn(r"(?<=-ModelContextProtocolPort=)\d{1,5}\b", "PORT", command)
    tokens = command.split()
    if verify:
        tokens.remove("-VerifyWaterBounds")
    wet.require(n == 1 and tokens == (SKY if kind == "sky" else WATER).split())
    wet.require(text.count("Log file closed,") == 1 and
                text.index("LogInit: Command Line: ") < text.index("GENESIS_RAIN_COST") and
                text.rindex("GENESIS_RAIN_BOUND") < text.index("Log file closed,"))
    if kind == "sky":
        wet.require(not re.search(r"LogScreenshot:|Screenshot (?:saved|taken)", text, re.I))
        pattern = r"GENESIS_RAIN_WALK target=([\d.]+) local=(\d\.\d{3}) wet=(\d\.\d{3}) sun=(\d+\.\d{3})"
        checks = list(re.finditer(pattern, text))
        wet.require([m[1] for m in checks] == ["0.52", "1.0", "1.0", "0.0"])
        pitch, = re.finditer(r"GENESIS_RAIN_SKY pitch=(\d+\.\d{2})", text)
        done, = re.finditer(r"GENESIS_RAIN_WALK PASS cm=(\d+\.\d) retained=(\d\.\d{3})", text)
        wet.require(checks[0].end() < pitch.start() < checks[1].start() and
                    checks[-1].end() < done.start() < text.index("Log file closed,"))
        wet.require(float(pitch[1]) > 65 and float(done[1]) > 400 and 0 < float(done[2]) <= 1)
        events = [*(m.groups() for m in checks), pitch.groups(), done.groups()]
    else:
        wet.tidal_review(text)
        events = []
    history = wet.slot_records(text, {0}, require_bound=True)
    mesh = [tuple(map(int, m.groups()[1:4])) for line in text.splitlines() if (m := wet.COST.fullmatch(line))]
    return history, events, mesh


def compare(candidate, control, kind):
    left, *a = check(candidate, kind, False)
    right, *b = check(control, kind, True)
    wet.require(a == b and left.keys() == right.keys())
    for key in left:
        x, y = left[key], right[key]
        wet.require(all(v == y[k] for k, v in x.items() if k not in ("probes", "saved")))
        wet.require(x["probes"]+x["saved"] == y["probes"])
    last = left[max(left)]
    return dict(route=kind, checkpoints=len(left), candidate=last,
                control_probes=right[max(right)]["probes"], timing=None,
                both_exercised=bool(last["saved"] and last["creek"]+last["ocean"]))


def load(path):
    wet.require(path.stat().st_size <= 32 << 20)
    return path.read_text(encoding="utf-8-sig", errors="replace")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("kind", choices=["sky", "tidal"])
    cli.add_argument("candidate", type=Path)
    cli.add_argument("control", type=Path)
    args = cli.parse_args()
    print(json.dumps(compare(load(args.candidate), load(args.control), args.kind), indent=2))
