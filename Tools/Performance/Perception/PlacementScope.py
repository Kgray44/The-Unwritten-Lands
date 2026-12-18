"""How much of the ford placement work was actually timed?

Use 082/083, --waterline for 086 Rim/Edge or 087 Wade, or --boundary for 089 Flow.
No interpolation or timing attribution to untimed keys. Capacity lower bounds
assume the stock 144-element reserve and Win64 96-byte transforms.
"""
import argparse
from decimal import Decimal
import json
from pathlib import Path

from . import ColumnLog, ColumnReplay
from .FordReturn import FIT, LIMIT, require


def summarize(poses, timed):
    keys = [k for pose in poses for k in pose.added]
    require(len(set(keys)) == len(keys) and timed.keys() <= set(keys), "arrival identity")
    rows = []
    for pose in poses:
        additions = set(pose.added)
        known = additions.intersection(timed)
        require(all(timed[k][0] == pose.population[k] for k in known), "population")
        values = [timed[k][1] for k in known]
        # Num can fall after a rejected fringe plant. Never infer Max.
        floor = sum(max(144, n)*96 for n in pose.population.values())
        rows.append(dict(site=pose.name, additions=len(additions), timed=len(known),
                         arrivals_without_time=len(additions-known),
                         plants_timed=sum(timed[k][0] for k in known),
                         plants_untimed=sum(pose.population[k] for k in additions-known),
                         reported_ns=sum(values), slowest_reported_ns=max(values,default=None),
                         reported_over_1500us=sum(t > 1500000 for t in values),
                         retained_input_capacity_floor_bytes=floor))
    return dict(sites=rows, timed=sum(r["timed"] for r in rows),
                reported_ns=sum(r["reported_ns"] for r in rows),
                reported_over_1500us=sum(r["reported_over_1500us"] for r in rows),
                additions=len(keys), total_placement_ns=None, saved_ns=None)


def analyze(text, waterline=False, *, boundary=False):
    groups = ColumnLog.parse(text, waterline, boundary=boundary)
    poses = ColumnReplay.reconstruct(groups)
    # ColumnLog already validated each fit's frame, actor generation, producer,
    # signature and immediately preceding ROOTS entry. Exclude editor preview.
    play = text.split("PIE: Play in editor total start time ",1)[1].split("LogWorld: BeginTearingDown for ",1)[0]
    timed = {}
    for line in play.splitlines():
        if "GENESIS_GRASS_FIT " not in line:
            continue
        match = FIT.fullmatch(line.split("GENESIS_",1)[1])
        require(match, "fit")
        key = int(match[1]),int(match[2])
        require(key not in timed, "duplicate fit")
        timed[key] = int(match[3]), int(Decimal(match[7])*1000)
    result = summarize(poses, timed)
    require(tuple(s["timed"] for s in result["sites"]) == tuple(t[2] for t in ColumnLog.CHECKPOINTS),
            "timed cohorts")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    arm = parser.add_mutually_exclusive_group()
    arm.add_argument("--waterline", action="store_true")
    arm.add_argument("--boundary", action="store_true")
    args = parser.parse_args()
    with args.log.open("rb") as stream:
        raw = stream.read(LIMIT+1)
    require(len(raw) <= LIMIT, "size")
    print(json.dumps(analyze(raw.decode("utf-8-sig"), args.waterline or args.boundary,
                             boundary=args.boundary), indent=2))
