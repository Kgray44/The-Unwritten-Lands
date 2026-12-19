"""Compare editor-only WoodlandRefuges observations with the independent
placement replay. No habitat grants, save changes or position tolerances."""
import csv
from pathlib import Path
import re
import struct
import sys


def stamp(words):
    result = 14695981039346656037
    for word in words:
        result = ((result ^ word) * 1099511628211) & ((1 << 64) - 1)
    return f"{result:016x}"


def numbers(row, names):
    return [struct.unpack("<Q", struct.pack("<d", float(row[k])))[0] for k in names]


def expected(folder, survey, name):
    with (folder / (name + "MixedPreviewBounds.csv")).open(newline="") as f:
        discs = [numbers(row, ("X", "Y", "RadiusM")) for row in csv.DictReader(f)
                 if row["Kind"] == "initial"]
    with (folder / (name + "-Claims.txt")).open() as f:
        version, _, _, digest, canopy, _, _, _ = map(int, f.readline().split())
    with survey.open(newline="") as f:
        offers = [row for row in csv.DictReader(f) if row["Name"] == name]
    assert version == 3 and discs and offers
    flat = (v for disc in discs for v in disc)
    prior = (f"{digest:08x}", f"{canopy:016x}", str(len(discs)), stamp([len(discs), *flat]))
    lips = []
    for row in offers:
        ident = [int(row[k]) for k in ("Id", "TreeId", "Key")]
        lips.append((row["Id"], row["Key"], stamp(ident + numbers(row, ("X", "Y", "Z", "OutX", "OutY")))))
    assert len(set(m[0] for m in lips)) == len(lips)
    return prior, sorted(lips)


def verify(data, reference):
    prior, lips = reference
    first = re.findall(r"WOODLAND_PRIOR digest=(\w+) canopy=(\w+) count=(\d+) stamp=(\w+)", data)
    got = sorted(re.findall(r"WOODLAND_LIP id=(\d+) key=(\d+) stamp=(\w+)", data))
    assert first == [prior], (first, prior)
    assert got == lips, ("changed or missing", sorted(set(lips)-set(got)), len(got), len(lips))


if __name__ == "__main__":
    root, survey, evidence, label = sys.argv[1:]
    for place in ("Wildwood", "Corrie", "Ridge"):
        ref = expected(Path(root), Path(survey), place)
        data = (Path(evidence) / f"118-{place}Walk{label}.log").read_text(errors="replace")
        assert "LogExit: Exiting." in data and not re.search(r"Fatal error|: Error:|Ensure condition", data)
        visits = data.split("VALLEY_GENESIS recipe=8")[1:]
        assert len(visits) == 2
        for visit in visits:
            assert "WOODLAND_REFUGES current=1" in visit and "admitted=0" in visit
            verify(visit, ref)
        print(place, "both full-precision input comparisons PASS")
