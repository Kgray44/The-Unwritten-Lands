"""Read one completed 034 pair log or a single-actor Meadow work stream."""
import argparse
import json
from pathlib import Path

from .MeadowAudit import audit


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("log", type=Path)
parser.add_argument("--expected-ticks", type=int, help="Independent expected update count, required for work")
parser.add_argument("--trim", type=int, default=0, help="Exclude this many updates at each edge after validation")
args = parser.parse_args()
try:
    if args.log.stat().st_size > 64 << 20:
        parser.error("Use a completed log of at most 64 MiB")
    with args.log.open(encoding="utf-8-sig", errors="replace") as stream:
        report = audit(stream, expected=args.expected_ticks, trim=args.trim)
except OSError:
    parser.error("Cannot read the supplied log")
except ValueError as error:
    parser.error(str(error))
print(json.dumps(report, indent=2, allow_nan=False))
if report["issues"]:
    raise SystemExit(75 if "yield" in report["issues"] else 1)
