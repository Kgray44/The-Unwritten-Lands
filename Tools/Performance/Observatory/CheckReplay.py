"""Compare native summary math with FrameAudit on a completed, private CSV.

This tests arithmetic only. It does not qualify a benchmark or infer an FPS.
"""
import argparse
import json
import math
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import FrameAudit


def replay(executable, capture):
    if capture.stat().st_size > 8 * 1024 * 1024:
        raise ValueError("Use a short profile up to 8 MiB")
    with capture.open(encoding="utf-8-sig", newline="") as stream:
        expected = FrameAudit.audit(stream, trim=5)
        stream.seek(0)
        header, rows, _ = FrameAudit.capture(stream)
    # Feed only FrameTime to native code. Scope availability and pass attribution
    # are evaluated separately by Qualification. No user metadata or raw events.
    index = header.index("FrameTime")
    times = [float(row[index]) for row in rows[5:-5]]
    if len(times) > 512:
        raise ValueError("Use at most 512 frames after trim for a full-window comparison")
    output = subprocess.run([executable.resolve(), "--replay"],
                            input="\n".join(map(str, times)), capture_output=True,
                            text=True, check=True, timeout=10)
    native = json.loads(output.stdout)
    if native["schema"] != 1 or not native["valid"] or native["photograph"] or \
            native["clock"] != "csv_frame_time" or native["window"]["rendered_hz"] is not None:
        raise ValueError("Invalid window or incorrect time source")
    stats = expected["times_ms"]["FrameTime"]
    checks = {
        "n": stats["n"], "mean_hz": expected["mean_hz"], "mean_ms": 1000 / expected["mean_hz"],
        "elapsed_ms": expected["elapsed_s"] * 1000, "max_ms": stats["maximum"],
        "median_ms": stats["median"], "p95_ms": stats["p95"], "p99_ms": stats["p99"],
        "low_1pct_hz": expected["low_1pct_hz"], "over_33_3_ms": expected["over_33_3_ms"],
        "over_50_ms": expected["over_50_ms"], "worst_interval": expected["peak_frame_index"] - 5 + 1,
        "over_budget": sum(ms > 1000 / 60 for ms in times),
    }
    for key, value in checks.items():
        if not math.isclose(native["window"][key], value, rel_tol=1e-12):
            raise ValueError(f"Disagreement on {key}")
    print(f"PASS {len(checks)} summary fields on {len(times)} intervals")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("profiles", type=Path, nargs="+")
    args = parser.parse_args()
    for profile in args.profiles:
        replay(args.executable, profile)
