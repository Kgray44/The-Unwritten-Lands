"""Measure stages of -FieldLatency from the owning camera. All times in ms."""
import argparse
import math
from pathlib import Path
import re

STAGES = ("request", "processed", "queued", "worker", "read", "checked", "delivered", "done")
LABELS = ("to_request", "engine", "next_tick", "queue", "read", "verify", "to_game", "notify")


def measure(log):
    if any(s in log for s in ("LogPython: Error:", "Ensure condition failed", "Fatal error:", "FIELD_PRINT ok=0")):
        raise ValueError("Incomplete or failed run")
    results = []
    for line in log.splitlines():
        if "FIELD_LATENCY " not in line:
            continue
        fields = dict(item.split("=") for item in line.split("FIELD_LATENCY ")[1].split())
        if set(fields) != set(STAGES) | {"mode", "ticket", "frames", "viewing"}:
            raise ValueError("Unexpected stage format")
        values = [0.] + [float(fields[s]) for s in STAGES]
        if not all(math.isfinite(v) for v in values) or values != sorted(values):
            raise ValueError("Nonfinite, missing or reversed capture event")
        record = {k:int(fields[k]) for k in ("mode", "ticket", "frames", "viewing")}
        if record["frames"] < 0 or record["ticket"] <= 0 or record["viewing"] not in (0, 1):
            raise ValueError("Invalid capture identity")
        record.update(zip(LABELS, (round(b-a,3) for a,b in zip(values,values[1:]))))
        results.append({**record, "total":values[-1]})
    totals = [float(v) for v in re.findall(r"FIELD_PRINT ok=1 size=\d+x\d+ throughVerificationMs=([\d.]+)", log)]
    if not results or len(results)!=len(totals) or any(
            abs(t-r["total"])>5 for t,r in zip(totals,results)):
        raise ValueError("Incomplete or unpaired verification records")
    return results


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    for row in measure(parser.parse_args().log.read_text(errors="replace")):
        print(" ".join(f"{key}={value}" for key,value in row.items()))
