"""Export two identical editor surveys for an independent placement replay.

Run the ordinary menu and return with -WoodlandRefuges -WoodlandInventory.
These are exact inputs for tests only. They do not authorize geometry.
"""
import base64
import csv
import math
from pathlib import Path
import re
import struct
import sys

from SurveyInputs import stamp, verify


def decode(visit):
    prior, = re.findall(r"WOODLAND_PRIOR digest=(\w+) canopy=(\w+) count=(\d+) stamp=(\w+)", visit)
    count = int(prior[2])
    assert 0 < count <= 65536
    chunks = bytearray()
    for start, raw in re.findall(r"WOODLAND_DISCS start=(\d+) raw=(\S+)", visit):
        block = base64.b64decode(raw, validate=True)
        assert int(start)*24 == len(chunks)
        assert len(block) == 24*min(16, count-int(start))
        chunks.extend(block)
    assert len(chunks) == 24*count
    assert stamp([count, *struct.unpack(f"<{count*3}Q", chunks)]) == prior[3]
    for x, y, r in struct.iter_unpack("<ddd", chunks):
        assert math.isfinite(x+y) and 0 < r <= 3
    offers = {}
    labels = []
    for ident, tree, key, raw in re.findall(r"WOODLAND_OFFER id=(\d+) tree=(\d+) key=(\d+) raw=(\S+)", visit):
        record = base64.b64decode(raw, validate=True)
        assert ident not in offers and all(map(math.isfinite, struct.unpack("<5d",record)))
        offers[ident] = (tree, key, record)
        bits = [int(ident), int(tree), int(key), *struct.unpack("<5Q", record)]
        labels.append((ident, key, stamp(bits)))
    assert re.findall(r"WOODLAND_REFUGES current=1 offers=(\d+) seated=\d+ clear=\d+ admitted=0", visit) == [str(len(offers))]
    assert offers and len({o[1] for o in offers.values()}) == len(offers)
    verify(visit, (prior, sorted(labels)))
    return prior, chunks, offers


def capture(root, label, out):
    batches = {}
    for name in ("Wildwood", "Corrie", "Ridge"):
        data = (root / f"118-{name}Walk{label}.log").read_text(errors="replace")
        assert "LogExit: Exiting." in data and not re.search(r"Fatal error|: Error:|Ensure condition|REGION_REJECT", data)
        first, second = map(decode, data.split("VALLEY_GENESIS recipe=8")[1:])
        assert first == second, name
        print(name, first[0], len(first[2]), "offers, exact return")
        batches[name] = first

    out.mkdir(exist_ok=False)
    with (out/"Offers.csv").open("x", newline="") as f:
        writer = csv.writer(f)
        writer.writerow("Name Id TreeId Key X Y Z OutX OutY".split())
        for name, (_, chunks, offers) in batches.items():
            for ident, (tree, key, record) in sorted(offers.items()):
                writer.writerow([name, ident, tree, key, *struct.unpack("<5d", record)])
            with (out/(name+"MixedPreviewBounds.csv")).open("x", newline="") as b:
                bounds = csv.writer(b)
                bounds.writerow("Kind Id Form Ordinal X Y RadiusM Realized".split())
                for i, (x, y, r) in enumerate(struct.iter_unpack("<ddd", chunks)):
                    bounds.writerow(["initial", 0, 0, i, x, y, r, 1])


if __name__=="__main__":
    capture(Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3]))
