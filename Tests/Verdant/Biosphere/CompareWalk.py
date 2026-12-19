"""Compare two single-walk Development -GroveProof logs. Not for performance runs."""
import math
import re
import struct
import sys
from pathlib import Path

FIELDS = ("x_m", "y_m", "z_m", "east", "north", "yaw_deg", "scale", "height",
          "pad_m", "space_m", "suitability")
START = 14695981039346656037


def add(h, word):
    return ((h ^ word)*1099511628211) & ((1 << 64)-1)


def number(word):
    return struct.unpack(">d", word.to_bytes(8, "big"))[0]


def read(text):
    receipt, = re.findall(r"VERDANT_WALK phase=5 state=6 .*?offered=(\d+) ids=(\w+) full=(\w+)", text)
    rows = []
    ids = full = START
    for line in text.splitlines():
        if "VERDANT_ROOT " not in line:
            continue
        key, kind, *data = line.split("VERDANT_ROOT ", 1)[1].split()
        row = (int(key, 16), int(kind), *(int(value, 16) for value in data))
        if len(data) != len(FIELDS) or not all(math.isfinite(number(v)) for v in row[2:]):
            raise ValueError("Malformed or nonfinite placement")
        ids = add(ids, row[0])
        for word in row:
            full = add(full, word)
        rows.append(row)
    if not rows or len({r[0] for r in rows}) != len(rows) or (
            len(rows), ids, full) != tuple(int(w, b) for w, b in zip(receipt, (10, 16, 16))):
        raise ValueError("Missing, duplicated, or altered proof. Need one complete signed walk per file.")
    return rows


def compare(a, b):
    if [x[0] for x in a] != [x[0] for x in b]:
        raise ValueError("Different ordered IDs")
    species = sum(x[1] != y[1] for x, y in zip(a, b))
    print("ordered IDs", len(a), "species changes", species)
    for i, name in enumerate(FIELDS, start=2):
        delta = [(abs(number(x[i])-number(y[i])), x[0]) for x, y in zip(a, b) if x[i]!=y[i]]
        if delta:
            value, key = max(delta)
            print(name, "bit differences", len(delta), "max absolute", value, "at", f"{key:016x}")
    return a == b


if __name__ == "__main__":
    left, right = (read(Path(p).read_text(errors="replace")) for p in sys.argv[1:])
    sys.exit(0 if compare(left, right) else 1)
