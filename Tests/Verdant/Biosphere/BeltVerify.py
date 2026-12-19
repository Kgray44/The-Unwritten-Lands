"""Check live 128 smoke, fresh 4 m signed receipts and immutable proxies.

python -B BeltVerify.py <BeltStudy precise> <BeltFloor precise> <BeltFloor fast> <Evidence>
No new world, regeneration, rendering or capture.
"""
import csv
import math
from pathlib import Path
import re
import sys


PLAN = {
    "Wildwood": ("845b1ddb", "6911f098e9386a2b", "31ed407bb990c6e7", "2f28620e5b94821d"),
    "Corrie": ("996ef6ce", "b87cdc07da1d1bcb", "152a9ba990d7c5c1", "bd81ec3a3c469280"),
    "Ridge": ("cdc194a5", "128116e085d8e493", "9df10d92daf25f0b", "0e1d287073a85e52"),
}
LAYERS = ("regrowth", "thicket", "juvenile", "shade", "brakes")


def load(path):
    return path.read_text(encoding="utf-8", errors="replace")


def summary(folder, name):
    text = load(folder/"BeltFloor.txt")
    lines = text.split(name+"\n", 1)[1].split("planBytes=", 1)[0]
    receipt = re.search(r"world=(\w+) trees=(\d+) id=(\w+).*prior=(\d+) outside=(\d+) spikes=(\d+)", lines)
    layer = dict(re.findall(r"^ (\w+) proposed=(\d+ accepted=\d+ ids=\w+ .+?) steps=", lines, re.M))
    assert tuple(layer) == LAYERS
    return receipt.groups(), layer, re.search(r"snapshot=(\w+)", lines)[1]


def smoke(folder, island, report):
    text = load(folder/("128-"+island+"Smoke.log"))
    (world, trees, ids, floor, outside, spikes), layer, snap = report
    assert re.search(rf"WILDWOOD_FOREST digest={world} trees={trees} .*?ids={ids}\b", text)
    assert re.search(rf"WILDWOOD_FLOOR roots={floor} outside={outside} trunks=\d+ lupines={spikes}\b", text)
    assert f"WILDWOOD_LITTER building=1 digest={world} snapshot={snap}" in text
    for key, token in zip(LAYERS, ("REGROWTH", "COPSE", "EXTRA layer=Juvenile")):
        fragment = layer[key].partition(" plants=")[0].replace("accepted=", "added=")
        assert f"WILDWOOD_{token} proposed={fragment}" in text
    assert "WILDWOOD_BRAKES" not in text and "WILDWOOD_DRIFTS" not in text


def rows(path):
    with path.open(encoding="ascii", newline="") as stream:
        yield from csv.DictReader(stream)


def compare(precise, fast, mixed):
    max_delta = dict.fromkeys(("X", "Y", "Z", "Scale", "Yaw"), 0.)
    changes = {}
    count = bodies = last = 0
    for a, b, c in zip(rows(precise), rows(fast), rows(mixed), strict=True):
        assert int(a["Id"]) > last
        last = int(a["Id"])
        count += 1
        bodies += int(b["Body"])
        for field in ("Id", "Slope", "Original", "Body"):
            assert a[field] == b[field] == c[field]
        assert a["Form"] == b["Form"]
        for field in max_delta:
            assert b[field] == c[field]
            delta = abs(float(a[field])-float(b[field]))
            assert math.isfinite(delta) and delta < 1.e-9
            max_delta[field] = max(max_delta[field], delta)
        if b["Form"] != c["Form"]:
            assert b["Original"] == "0" and b["Slope"] == b["Body"] == "1" and b["Form"] == "101"
            assert c["Form"] in ("102", "202", "203", "302")
            assert float(c["Root"]) <= float(b["Root"])
            changes[c["Form"]] = changes.get(c["Form"], 0)+1
    print(count, bodies, "max drift", max_delta, "slope mix", changes)
    return str(count)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    trees, precise, fast, evidence = map(Path, sys.argv[1:])
    for island, (digest, old, slope, mixed) in PLAN.items():
        print(island)
        prior = summary(fast, island+" control")
        assert prior[0][0] == digest and prior[0][2] == old
        smoke(evidence, island, prior)
        assert prior[:2] == summary(precise, island+" control")[:2]
        new = summary(fast, island+" slope")
        assert new[:2] == summary(precise, island+" slope")[:2]
        trial = summary(fast, island+"Mixed slope")
        same = summary(precise, island+"Mixed slope")
        assert same[:2] == trial[:2], island
        assert (precise/(island+"MixedCanopy.rgba")).read_bytes() == (fast/(island+"MixedCanopy.rgba")).read_bytes()
        compare(precise/(island+"Mixed.csv"), fast/(island+"Mixed.csv"), fast/(island+"Mixed.csv"))
        count = compare(trees/(island+"Slope.csv"), fast/(island+"Slope.csv"), fast/(island+"Mixed.csv"))
        assert new[0][:3] == (digest, count, slope) and trial[0][:3] == (digest, count, mixed)
        assert new[0][3:] == trial[0][3:]
        for suffix, size in (("Cm.bin", 257*257*4), ("Canopy.rgba", 513*513*4)):
            raw = (fast/(island+suffix)).read_bytes()
            assert len(raw) == size and raw == (precise/(island+suffix)).read_bytes()
            assert (raw == (fast/(island+"Mixed"+suffix)).read_bytes()) == (suffix == "Cm.bin")
    print("PASS 128 controls, original and slope receipts, cross-mode fields and mixed anchors")
