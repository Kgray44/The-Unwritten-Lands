"""Separate opt-in visual variants at existing Vale anchors. No new roots."""
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Vale
import ValeAudit as audit
import ValeAuthor

MATERIAL, SIZES = Vale.MATERIAL, Vale.SIZES
HABITS = {name: Vale.HABITS[name] for name in ("HollowVase", "AmberRay", "VioletSpire")}
RECEIPT = Path(__file__).with_name("ValeEdge.json")


def path(name):
    if name not in HABITS:
        raise KeyError(name)
    return Vale.ROOT+"/SM_ValeEdge_"+name


def model(name, tier):
    if type(tier) is not int or not 0 <= tier < 4:
        raise ValueError("tier")
    h = HABITS[name]
    mesh = Vale.Mesh(tier)
    Vale.FAMILIES[h.stem_class](mesh, h, edge=True)
    return mesh


def profile(name, levels):
    row = audit.describe(name, levels, sys.modules[__name__])
    old = next(r for r in json.loads(audit.RECEIPT.read_text(encoding="utf-8"))["forms"] if r["name"] == name)
    for key in old.keys()-{"triangles", "vertices", "asset", "sha256"}:
        audit.require(row[key] == old[key], "different Vale profile "+key)
    audit.require(old["sha256"][0] == row["sha256"][0], "near form changed")
    for tier, mesh in enumerate(levels):
        original = Vale.model(name, tier)
        audit.require(mesh.anchors == original.anchors, "displaced axis")
        audit.require([mesh.points[k] for k in mesh.buried] == [original.points[k] for k in original.buried],
                      "displaced terminal")
        audit.require(row["triangles"][tier] <= old["triangles"][tier]+(54 if tier == 3 else 0),
                      "extra geometry")
    return row


def measure():
    record = json.loads(audit.RECEIPT.read_text(encoding="utf-8"))
    record["forms"] = [profile(name, [model(name, tier) for tier in range(4)]) for name in HABITS]
    return record


def selection(line):
    return ValeAuthor.request(line, sys.modules[__name__], "-valeedge", "-edgeforms=")


if __name__ == "__main__":
    if sys.argv[1:] == ["--emit"]:
        print(audit.encoded(measure()), end="")
    elif sys.argv[1:] == ["--test"]:
        audit.require(json.loads(RECEIPT.read_text(encoding="utf-8")) == measure(), "variant drift")
        print("PASS 3 variants, 12 levels, all 3 signed near meshes, tiers and Vale profiles")
    else:
        raise SystemExit("ValeEdge.py [--test | --emit]")
