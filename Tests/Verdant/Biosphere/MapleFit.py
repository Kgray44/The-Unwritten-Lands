"""Check Arbor A2 dd30dcf5 against the existing private root manifest.

This is a rejection screen only. It neither authorizes a mesh swap nor
certifies contact, wind, terrain clearance or unobserved neighbouring tiles.
"""
import csv
from math import ceil, hypot
from pathlib import Path
import sys

from Assets import Flora, geometry


def preview(manifest, arbor):
    sys.path.insert(0, str(arbor))
    import Maple

    assert {name for name, h in Maple.HABITS.items() if h.intent == "decorative"} == {"Whip"}
    tiers, _ = geometry(Maple, "Whip", len(Maple.SIZES))
    stock, _ = geometry(Flora, "Sapling", len(Flora.lod_sizes("Sapling")))
    radius_cm = ceil(max(r for _, _, r in tiers))
    assert radius_cm == 88 and tiers[-1][0] < tiers[0][0]
    print("Whip near/far", tiers[0], tiers[-1], "Sapling", stock[0])

    data = list(csv.reader(manifest.read_text().splitlines()))
    roots = {p[3]: p for p in data if p[0] == "plant"}
    sites = {p[1]: tuple(map(float, p[2:])) for p in data if p[0] == "niche"}
    assert sites and sites.keys() == {k for k, p in roots.items() if p[4] == "Sapling"}
    suited, conflict = set(), set()
    for key, (sun, water, drainage, salt) in sites.items():
        # SugarMaple.h normalized artistic hints. Keep independent of LOD.
        if .09 <= sun <= .69 and .39 <= water <= .77 and drainage >= .42 and salt <= .12:
            suited.add(key)
        # Test one hypothetical larger rest disk against existing competition
        # spaces. A conflict is not proof of mesh intersection or collision.
        p = roots[key]
        radius = radius_cm * .01 * float(p[11])
        assert radius > float(p[14])
        for other, q in roots.items():
            if key == other:
                continue
            distance = hypot(float(p[5])-float(q[5]), float(p[6])-float(q[6]))
            if distance < radius + float(q[14]):
                conflict.add(key)
                break
    print("sites", len(sites), "in_niche", len(suited), "disk_conflict", len(conflict),
          "in_niche_without_known_conflict", len(suited - conflict))


if __name__ == "__main__":
    preview(Path(sys.argv[1]), Path(sys.argv[2]))
