"""Run the portable CutWindow against one closed fixed-lens recording.

Exercise the same sequence with a fixed number of normal slots per scan.
This cannot predict future slots after an addition moves between updates.
No engine test, registration times or performance improvement inferred.
"""
import argparse
import json
from pathlib import Path
import subprocess

from . import FordReturn

SCENARIOS = ("stock", "all_fit", "placement_plus_500us_or_stop", "stop_after_one")


def encode(result):
    items = result["returns"]
    if (len(items) != 48 or len({e["key"] for e in items}) != 48 or
            sum(e["count"] for e in items) != 4295 or result["phase_keys"] != [81, 1, 48]):
        raise ValueError("Review changed ford return")
    return "".join(f"{e['frame']} {e['key'][0]} {e['key'][1]} {e['count']} "
                   f"{e['placement_us'] if e['placement_us'] is not None else -1}\n" for e in items)


def run(path, executable):
    baseline = FordReturn.read(path)
    text = subprocess.run([str(Path(executable).resolve(strict=True)), "--replay"],
                          input=encode(baseline), text=True, capture_output=True,
                          timeout=10, check=True).stdout
    report = {}
    for i, (name, line) in enumerate(zip(SCENARIOS, text.splitlines(), strict=True)):
        scenario, last, extras, plants = map(int, line.split())
        if (scenario != i or plants != 4295 or not 2 <= last <= baseline["last_frame"] or
                not 0 <= extras <= baseline["generation_ticks"] or
                (not i and (extras or last != baseline["last_frame"]))):
            raise ValueError("Invalid replay result")
        report[name] = dict(last_frame=last, extra_slots=extras, plants=plants,
                            model_advance_ticks=baseline["last_frame"]-last)
    return dict(observed_last_frame=baseline["last_frame"], simulated=report,
                actual_change_ms=None, first_visible=None)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("executable", type=Path, help="Local build of CheckCut.cpp")
    args = cli.parse_args()
    print(json.dumps(run(args.log, args.executable), indent=2))
