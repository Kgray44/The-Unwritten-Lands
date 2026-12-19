"""Compare raw placement doubles from an isolated PlacementFP.cpp replay.

Pass editor.csv game.csv and optionally corrected.csv. The third manifest
must match the first byte for byte. Never normalize the authority hashes.
"""
import argparse
from collections import Counter
import csv
import math
from pathlib import Path
import struct


def read(path):
    rows = {}
    with path.open(encoding="ascii", newline="") as stream:
        for kind, key, form, *bits in csv.reader(stream):
            if kind not in ("T", "D", "H") or key in rows or len(bits) != 11:
                raise ValueError(f"Malformed or duplicate candidate {key}")
            data = [struct.unpack(">d", bytes.fromhex(word))[0] for word in bits]
            if not all(map(math.isfinite, data)):
                raise ValueError(f"Nonfinite candidate {key}")
            rows[key] = (kind, int(form), data)
    if Counter(row[0] for row in rows.values()) != {"T": 23, "D": 5, "H": 872}:
        raise ValueError("Incomplete 111 opening")
    return rows


def compare(left, right, kind):
    names = ("X Y Z East North Yaw Scale Height Pad Space Suitability" if kind == "H"
             else "X Y Z Yaw Scale Root Crown Radius Height Maturity Score").split()
    # PilotProof omits tree maturity and score. Plant suitability is
    # included in the full digest but does not define its transform.
    pose = 10 if kind == "H" else 9
    signed = 11 if kind == "H" else 9
    delta = {field: [] for field in names}
    moved = []
    changed = Counter()
    proof_count = cm_count = 0
    for key, (tag, form, a) in left.items():
        if tag != kind:
            continue
        other, code, b = right[key]
        if (tag, form) != (other, code):
            raise ValueError(f"Form changed on {key}")
        if a[:pose] != b[:pose]:
            changed[form] += 1
        proof_count += a[:signed] != b[:signed]
        moved.append(math.dist(a[:3], b[:3]))
        cm_count += any(u * 100 != v * 100 for u, v in zip(a[:3], b[:3]))
        for name, u, v in zip(names, a, b):
            if u != v:
                delta[name].append((abs(u - v), key))
    print(kind, "rows", len(moved), "pose/seat", sum(changed.values()), "proof", proof_count,
          "moved", sum(d > 0 for d in moved), "cm pivots changed", cm_count,
          "peak metres", format(max(moved), ".10g"))
    if kind != "H":
        print("  by form", dict(changed))
    for name, errors in delta.items():
        if errors:
            error, key = max(errors)
            print(" ", name, len(errors), "peak", format(error, ".10g"), "at", key)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("trial", type=Path)
    parser.add_argument("corrected", nargs="?", type=Path)
    args = parser.parse_args()
    left, right = read(args.reference), read(args.trial)
    if list(left) != list(right):
        raise ValueError("Ordered placement IDs differ")
    for kind in ("T", "D", "H"):
        compare(left, right, kind)
    if args.corrected:
        if args.reference.read_bytes() != args.corrected.read_bytes():
            raise ValueError("Corrected manifest differs from reference")
        print("PASS corrected manifest identical including all 900 rows")


if __name__ == "__main__":
    main()
