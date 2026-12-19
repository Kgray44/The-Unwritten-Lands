"""Explain Survey133B radius deltas from the completed portable capture.

Run with -B from the repository root and the private output directory as
the only argument. No terrain generation or calls into the game.
"""
import csv
import math
from pathlib import Path
import struct
import subprocess
import sys
import types

PIN = "440bc3b23dda7c4dfdfd915d2dd930873acc2c50"


def recipe(name):
    module = types.ModuleType(name)
    module.__file__ = "Tools/Landscape/" + name + ".py"
    sys.modules[name] = module
    source = subprocess.check_output(["git", "show", PIN + ":" + module.__file__])
    exec(compile(source, module.__file__, "exec"), vars(module))
    return module


def single(value):
    return struct.unpack("<f", struct.pack("<f", value))[0]


def bounds(model, name, levels):
    # StaticMeshBuilder combines SourceMeshBounds over all authored
    # levels. Each input center and extent has already rounded to float.
    lo, hi = [math.inf]*3, [-math.inf]*3
    for lod in range(levels):
        for i, axis in enumerate(zip(*model(name, lod).points)):
            lower, upper = single(min(axis)), single(max(axis))
            center = .5*single(upper + lower)
            extent = .5*single(upper - lower)
            lo[i] = min(lo[i], center - extent)
            hi[i] = max(hi[i], center + extent)
    center = [(a+b)*.5 for a,b in zip(lo, hi)]
    extent = [(b-a)*.5+pad for a,b,pad in zip(lo, hi, (11.,11.,3.))]
    return center, extent


def radius(row, center, extent):
    def component(dim, values, absolute):
        axes = (float(row[k+dim]) for k in "UVN")
        return sum((abs(axis) if absolute else axis)*v for axis,v in zip(axes,values))

    offset = math.hypot(*(component(k, center, False) for k in "xy"))
    reach = math.hypot(*(component(k, extent, True) for k in "xy"))
    return min(3., .01*(offset+reach)+float(row["Wind"]))


def rows(path):
    with path.open(encoding="ascii", newline="") as f:
        yield from csv.DictReader(f)


def analyze(folder):
    flora = recipe("Flora")
    beach = recipe("BeachArt")
    names = flora.FLOOR[:15]+("Shale","Arch","Stack","Wrack","Scarp")+beach.NAMES
    assert len(names)==26
    boxes = {}
    for slot,name in enumerate(names,5):
        if slot in (21,22):
            continue
        fn = beach.model if slot>=25 else flora.model
        levels = 2 if slot>=25 else len(flora.lod_sizes(name))
        boxes[slot] = bounds(fn,name,levels)
        if slot in (20,24):
            print(name,"center and extent cm",boxes[slot])
    for world in ("Wildwood","Corrie","Ridge"):
        tops,cached,changed = {},{},{}
        data = list(rows(folder/(world+"MixedBoxes.csv")))
        for row in data:
            slot = int(row["Slot"])
            native = float(row["NativeR"])
            old = float(row["OldR"])
            reconstructed = radius(row,*boxes[slot])
            tops[slot] = max(tops.get(slot,0.),abs(native-reconstructed))
            # The editor may use CachedMeshDescriptionBounds (LOD0)
            # instead. Compare a complete mesh at a time, never pick a
            # different radius at individual seats.
            cached[slot] = max(cached.get(slot,0.),abs(native-old))
            if abs(native-old)>1.e-6:
                changed[slot] = changed.get(slot,0)+1
        residual = max(min(tops[k],cached[k]) for k in tops)
        assert tops[20]<1.e-9 and tops[24]<1.e-9
        print(world,len(data),"original >1 micron",changed,"stone residual m",tops[20],tops[24],
              "max residual with per-mesh editor path",residual)
        # Independent comparison with the signed original late and early
        # controls when those are provided alongside the recovered discs.
        for previous,current in (("OldLate","Late"), ("OldPreview","Preview")):
            path = folder/(world+"Mixed"+previous+".csv")
            if not path.exists():
                continue
            old = {r["Id"]:r for r in rows(path)}
            new = {r["Id"]:r for r in rows(folder/(world+"Mixed"+current+".csv"))}
            assert all(old[k]==new[k] for k in old.keys() & new.keys())
            print(world,current,"lost",sorted(old.keys()-new.keys()),"gained",sorted(new.keys()-old.keys()))
            for key in old.keys()-new.keys():
                a = old[key]
                edge = float(a["Crown"])+.075
                for row in data:
                    d = math.hypot(float(a["X"])-float(row["X"]),float(a["Y"])-float(row["Y"]))
                    if d<=edge+float(row["NativeR"]):
                        print("contact",key,row["Slot"],row["Ordinal"],row["X"],row["Y"],
                              d-edge-float(row["OldR"]),d-edge-float(row["NativeR"]))
        assert set(changed)=={20,24} and residual<1.e-9


if __name__=="__main__":
    assert __debug__ and len(sys.argv)==2
    analyze(Path(sys.argv[1]))
