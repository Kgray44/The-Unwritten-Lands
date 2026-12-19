"""Compare unrounded placement and stock fields from OpeningModes.cpp."""
import csv
import math
from collections import Counter
from pathlib import Path
import struct
import sys


def read(path):
    result = {}
    with path.open(encoding="ascii", newline="") as rows:
        for tag, key, code, *fields in csv.reader(rows):
            if tag == "W":
                assert (int(key), code) not in result
                result[int(key), code] = block = {}
                continue
            slot = (tag, key, code)
            assert slot not in block
            block[slot] = fields
    assert set(result) == {(205, "1d843395"), (207, "bf9257ba"), (222, "88e632a1")}
    return result


def numeric(fields):
    v = [struct.unpack(">d", bytes.fromhex(f))[0] for f in fields]
    assert all(map(math.isfinite, v))
    return v


def main(folder):
    left, right = [read(folder / (arm + ".csv")) for arm in ("precise", "fast")]
    assert list(left) == list(right)
    for world, ref in left.items():
        other = right[world]
        print(world)
        if list(ref) != list(other):
            print("changed records", Counter(x[0] for x in ref.keys() ^ other.keys()))
            raise ValueError("disagreement in membership or order")
        for tag, n in Counter(k[0] for k in ref).items():
            changed = Counter()
            raw = moved = signed = pose = 0
            peak = 0.
            forms = Counter()
            for k, bits in ref.items():
                if k[0] != tag or bits == other[k]:
                    continue
                raw += 1
                count = {"T": 9, "D": 9, "H": 10}.get(tag, len(bits))
                if bits[:count] != other[k][:count]:
                    pose += 1
                    forms[k[2]] += 1
                signed += bits[:9] != other[k][:9] if tag in ("T", "D") else 1
                a, b = numeric(bits), numeric(other[k])
                if tag == "F":
                    assert a[:2] == b[:2]
                    a, b = a[2:], b[2:]
                pos = 2 if tag in "BMOS" else 3
                delta = math.dist(a[:pos], b[:pos]) * (.01 if tag == "C" else 1.)
                moved += int(delta != 0.)
                peak = max(peak, delta)
                for i, (x, y) in enumerate(zip(a, b)):
                    changed[i] = max(changed[i], abs(x-y))
            print(tag, n, "raw", raw, "pose", pose, "proof", signed if tag in "TDH" else "-", "moved", moved,
                  "peak_m", f"{peak:.6g}", "dims", [f"{v:.4g}" for v in changed.values()],
                  dict(forms) if tag in "TD" else "")
    assert (folder / "precise.csv").read_bytes() == (folder / "fixed.csv").read_bytes()
    print("PASS corrected raw manifests identical")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
