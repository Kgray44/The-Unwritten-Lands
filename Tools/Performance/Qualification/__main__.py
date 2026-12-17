"""Offline analysis. Raw profiles and manifests stay in private Evidence."""
import argparse
import csv
import json
from pathlib import Path

from .Capture import audit, builds
from .Compare import compare, template
from .Pair import check
from .Routes import cases

parser = argparse.ArgumentParser(description=__doc__)
commands = parser.add_subparsers(dest="command", required=True)
commands.add_parser("matrix")
commands.add_parser("template")
commands.add_parser("builds").add_argument("log", type=Path)
commands.add_parser("compare").add_argument("runs", type=Path, nargs="+")
single = commands.add_parser("audit")
single.add_argument("csv", type=Path)
single.add_argument("--pair-log", type=Path, help="Require matching completed Companion paired PIE evidence")
single.add_argument("--target", type=float, default=60)
single.add_argument("--trim", type=int, default=5)
single.add_argument("--edges", type=float, nargs="*", default=[])
single.add_argument("--soak", action="store_true", help="Long-run pacing only, no pass attribution")
args = parser.parse_args()
try:
    if args.command == "matrix":
        result = list(cases())
    elif args.command == "builds":
        result = builds(args.log)
    elif args.command == "template":
        result = template()
    elif args.command == "compare":
        result = compare(args.runs)
    else:
        options = dict(trim=args.trim, target=args.target, boundaries=args.edges, long_run=args.soak)
        result = check(args.pair_log, args.csv, **options) if args.pair_log else audit(args.csv, **options)
    print(json.dumps(result, indent=2, allow_nan=False))
except (ValueError, OSError, TypeError, KeyError, IndexError, AttributeError, csv.Error) as exc:
    parser.error(str(exc) if type(exc) is ValueError else "Invalid or inaccessible local evidence")
