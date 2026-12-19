"""Read unedited Core controls and count observed changes near projected stems.

A root pivot can be buried, a mesh can be hidden and materials or lighting
can change. These measurements are a screening aid, not per-object masks.
Usage: python -B ValleyVisibility.py <Core checkout> <ValleyCoverage.txt>
       <Base log> <Live log> [--detail] [--diagnostic]
"""
import contextlib
import csv
import io
import math
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image


def pixels(log, label):
    saved = log.parents[1]/"Tests"/log.stem/"Saved"
    image, = (saved/"Screenshots").glob("*/Valley-"+label+".png")
    with Image.open(image) as frame:
        return np.asarray(frame, dtype=np.int16)[:, :, :3]


def project(pose, shape, coords):
    _, _, x, y, z, yaw, pitch, fov, *_ = pose
    height, width = shape
    u, v, w = (coords-np.array([x, y, z])*.01).T
    a, b = math.radians(yaw), math.radians(pitch)
    planar = u*math.cos(a)+v*math.sin(a)
    forward = planar*math.cos(b)+w*math.sin(b)
    right = v*math.cos(a)-u*math.sin(a)
    up = w*math.cos(b)-planar*math.sin(b)
    scale = .5*width / (np.maximum(forward, .001)*math.tan(math.radians(fov)*.5))
    return width*.5+right*scale, height*.5-up*scale, forward


def vertices(row, flora):
    points = np.array(flora.model(row[3], 0).points)*.01
    points = points[points[:, 2] > .025]
    x, y, z, east, north, yaw, scale, height, _ = map(float, row[4:])
    normal = np.array([-east, -north, 1.])
    normal /= np.linalg.norm(normal)
    axis = np.array([math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0.])
    side = np.cross(normal, axis)
    side /= np.linalg.norm(side)
    basis = np.array([np.cross(side, normal)*scale, side*scale, normal*height])
    return np.vstack(([x, y, z], points @ basis+[x, y, z]))


def check(core, manifest, before, after, detail, diagnostic):
    sys.path[:0] = [str(core/"Tests/Verdant"), str(core/"Tools/Landscape")]
    import Compare
    import Flora

    data = list(csv.reader(manifest.read_text().splitlines()))
    assert data[0] == ["accepted", "296", "8a792f54428d106e", "1dc77b6e7bd2fd0d"]
    assert len({r[2] for r in data if r[0]=="root"}) == 296
    reports = []
    with contextlib.redirect_stdout(io.StringIO()):
        size, base, river = Compare.audit(before, reports)
        other, live, trial = Compare.audit(after, reports)
    assert size==other and reports[0][:2]==reports[1][:2]
    if river!=trial:
        print("FAIL river identity",river[0],"vs",trial[0])
        assert diagnostic and river[1]==trial[1] and river[0].split()[1:]==trial[0].split()[1:]
        print("Diagnostic only. Ford sections match but wet sample counts differ.")
    assert list(base)==list(live)
    for k in live:
        assert all(abs(a-b)<.001 for a,b in zip(base[k],live[k])), k
    for log, count, ids, full in ((before,216,"d4249be093f4ba08","9df34a0a4d031e5c"),
                                   (after,296,data[0][2],data[0][3])):
        text = log.read_text(errors="replace")
        assert re.search(fr"VERDANT_WALK phase=5 state=6 retained=\d+ proposed={count} checked={count} "
                         fr"offered={count} ids={ids} full={full} ", text)
    print("matched", len(live), "poses", size, "river identity",river==trial)
    for station, layer in (("V03","bank"), ("V04","drift")):
        roots = [(r[2],r[3],vertices(r,Flora)) for r in data if r[:2]==["root",layer]]
        assert len(roots)==(21 if layer=="bank" else 59)
        probes = {key:[] for key,_,_ in roots}
        for tick in Compare.WINDOWS:
            label = f"{station}-{tick:03d}"
            delta = np.abs(pixels(before,label)-pixels(after,label)).max(axis=2)
            h,w = delta.shape
            pivots,above,changed = 0,0,0
            for key,kind,points in roots:
                x,y,depth = project(live[label],delta.shape,points)
                inside = (depth>.01)&(x>=0)&(x<w)&(y>=0)&(y<h)
                pivots += int(inside[0])
                inside[0] = False
                if not inside.any():
                    continue
                above += 1
                indices = np.unique(y[inside].astype(int)*w+x[inside].astype(int))
                # Count a finite patch of changed samples, not a single hot pixel.
                hits = int(np.sum(delta.flat[indices]>=24))
                if hits>=max(6,.10*len(indices)):
                    changed += 1
                    probes[key].append(tick)
                if detail:
                    print(label,key,kind,int(x[0]),int(y[0]),hits,len(indices))
            print(label,"pivots",pivots,"above",above,"changed_near",changed,
                  "frame_fraction",round(float((delta>=24).mean()),4))
        repeat = [key for key,ticks in probes.items() if any(t<48 and 96-t in ticks for t in ticks)]
        print(station,"any",sum(bool(t) for t in probes.values()),"mirrored",len(repeat),
              "of",len(roots),"no_signal",[(kind,key) for key,kind,_ in roots if not probes[key]])


if __name__ == "__main__":
    check(*(Path(p) for p in sys.argv[1:5]), "--detail" in sys.argv, "--diagnostic" in sys.argv)
