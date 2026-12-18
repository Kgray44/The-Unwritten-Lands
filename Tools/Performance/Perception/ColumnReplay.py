"""Replay dry lens samples against the reconstructed grass schedule.

Pass a locally compiled CheckColumn executable and a closed survey log.
Estimates concern candidate planting points. Never treat them as draw calls,
component bounds, permission to unload, or pixels actually shown.
"""
import argparse
from dataclasses import dataclass
import json
from math import cos, radians, sin
from pathlib import Path
import subprocess

from . import ColumnLog
from .FordReturn import LIMIT, require
from .MeadowForecast import Pose, desired

SITES = ("arrival", "rock", "high", "side", "high_return")


@dataclass(frozen=True)
class Snapshot:
    name: str
    population: dict
    added: tuple
    removed: frozenset
    lens: dict | None
    slots: tuple
    near: frozenset


def reconstruct(groups):
    """Match each logged set of new tiles and all settled counts and populations.

    This stock reconstruction assumes no unlogged viewpoint between poses.
    Resolve membership in centimetres and check observed post-spawn slots.
    """
    require(len(groups) == 5, "route")
    live = {}
    seen = set()
    snapshots = []
    for name, group in zip(SITES, groups, strict=True):
        spawn = name == "arrival"
        views = group["views"]
        require(bool(views) != spawn, "missing lens")
        lens = None if spawn else views[0]
        if spawn:
            pose = Pose(0, -325., 0., 0.)
        else:
            require(all(all(v[k] == lens[k] for k in ColumnLog.FIELDS) for v in views), "moving lens")
            pose = Pose(group["frame"], lens["x"], lens["y"], radians(lens["yaw"]))
        require((round(pose.x), round(pose.y)) == tuple(group["eye"]), "different settled eye")
        kept = {}
        for key, count in live.items():
            d, along = pose.relative(key)
            if d <= 6700. and (d < 3700. or along > -.58*d):
                kept[key] = count
        added = group["added"]
        require(not seen.intersection(added) and
                set(desired(pose, 4800)) - kept.keys() == added.keys(), "inconsistent key arrivals")
        current = kept | added
        require((len(current), len(current), sum(current.values())) == tuple(group["totals"]),
                "inconsistent settlement")
        new = [k for k in desired(pose, 4800) if k not in kept]
        slots = group["slots"]
        require(not slots if spawn else new == list(added) and len(new) == len(slots) and
                all(a <= b for a,b in zip(slots,slots[1:])), "stock order or clock")
        near = frozenset(k for k in new if pose.relative(k)[0] <= 2750.)
        snapshots.append(Snapshot(name, current, tuple(added), frozenset(live.keys()-kept.keys()),
                                  lens, slots, near))
        seen.update(added)
        live = current
    return snapshots


def matrix(v, guard=1.):
    """UE row vectors in metres. Use the measured pixel basis, not nominal FOV."""
    p, a = radians(v["pitch"]), radians(v["yaw"])
    c, s, x, y = cos(p), sin(p), cos(a), sin(a)
    f, r, u = (c*x,c*y,s), (-y,x,0.), (-s*x,-s*y,c)
    w, h = v["width"]*.5, v["height"]*.5
    m = [((v["rx"]*right+v["ux"]*up+(v["cx"]-w)*front)/(w+guard),
          (-v["ry"]*right-v["uy"]*up+(h-v["cy"])*front)/(h+guard),
          0., front) for front,right,up in zip(f,r,u, strict=True)]
    eye = (v["x"]*.01, v["y"]*.01, v["z"]*.01)
    offset = [-sum(row[j]*pos for row,pos in zip(m, eye, strict=True)) for j in range(4)]
    offset[2] = 1.e-8  # effectively W >= 0 within the 1e-6 m tolerance, no assumed UE near distance
    return (*m, tuple(offset))


def encode(poses):
    rows = [str(len(poses))]
    for pose in poses:
        rows.append(" ".join(str(value) for row in matrix(pose.lens) for value in row))
        rows.append(str(len(pose.population)))
        rows.extend(f"{x} {y}" for x, y in sorted(pose.population))
    return "\n".join(rows)+"\n"


def order(pose, relevant):
    """Hindsight only. Preserve all slots, near priority and order inside each class."""
    stock = dict(zip(pose.added, pose.slots, strict=True))
    if not stock:
        return dict(promoted=0, delayed=0, last_possible_advance=None, worst_delay=None,
                    promotion_ticks=[])
    priority = relevant | pose.near
    alternative = sorted(pose.added, key=lambda key: key not in priority)
    candidate = dict(zip(alternative, pose.slots, strict=True))
    require(candidate.keys() == stock.keys() and
            all(candidate[k] <= stock[k] for k in stock if k in priority), "unsafe rank")
    gains = [t-candidate[k] for k,t in stock.items()]
    targets = relevant & stock.keys()
    advance = max(map(stock.get, targets))-max(map(candidate.get, targets)) if targets else None
    return dict(promoted=sum(g>0 for g in gains), delayed=sum(g<0 for g in gains),
                last_possible_advance=advance, worst_delay=-min(gains),
                promotion_ticks=sorted(g for g in gains if g > 0))


def summarize(poses, output):
    flags = output.splitlines()
    require(len(flags) == len(poses) == 4, "missing native report")
    for pose, row in zip(poses, flags, strict=True):
        require(len(row) == len(pose.population) and not set(row)-set("0467"), "damaged masks")
    result = []
    for bit, pad in enumerate((0, 2, 4)):
        rows = []
        previous_outside = set()
        for pose, row in zip(poses, flags, strict=True):
            counts = pose.population
            relevant = {k for k, f in zip(sorted(counts), row, strict=True) if int(f) & (1<<bit)}
            outside = counts.keys()-relevant
            back = relevant & previous_outside
            rows.append(dict(site=pose.name, present=len(counts), arrivals=len(pose.added),
                             outside=len(outside), plants_in_outside_tiles=sum(counts[k] for k in outside),
                             new_outside=len(outside.intersection(pose.added)), possibly_needed_again=len(back),
                             order_replay_ticks=order(pose, relevant),
                             plants_in_returning_tiles=sum(counts[k] for k in back)))
            previous_outside = outside
        result.append(dict(pad_m=pad, snapshots=rows))
    return result


def run(path, executable, waterline=False, *, boundary=False):
    with path.open("rb") as source:
        data = source.read(LIMIT+1)
    require(len(data) <= LIMIT, "oversized")
    groups = ColumnLog.parse(data.decode("utf-8-sig", errors="strict"), waterline, boundary=boundary)
    snapshots = reconstruct(groups)
    poses = snapshots[1:]  # spawn has no measured projection
    native = subprocess.run([str(executable.resolve(strict=True)), "--columns"], input=encode(poses),
                            text=True, capture_output=True, timeout=5, check=True)
    return dict(waterline=waterline, boundary=boundary, settlement_frames=[g["frame"] for g in groups],
                poses=len(poses), calibrated_requests=sum(len(g["views"]) for g in groups),
                populated_arrivals=sum(len(s.added) for s in snapshots),
                placements=sum(sum(s.population[k] for k in s.added) for s in snapshots),
                inferred_removals=sum(len(s.removed) for s in snapshots),
                estimates=summarize(poses, native.stdout))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--waterline", action="store_true", help="086 Rim / Edge or 087 Wade only")
    parser.add_argument("--boundary", action="store_true", help="089 Flow only, includes the waterline checks")
    args = parser.parse_args()
    print(json.dumps(run(args.log, args.executable, args.waterline or args.boundary, boundary=args.boundary), indent=2))
