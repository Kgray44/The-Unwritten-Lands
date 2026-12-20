"""Current minus previous motion in output pixels on fixed forest windows.

Subtract the previous view of the same world location, using the current
unjittered ray and linear camera-space Z. A residual is not a labelled
vertex, and neither a clear velocity pixel nor an uncovered ray is zero.
"""
import argparse
from collections import Counter
import math
from pathlib import Path

import numpy as np

import CrystalWalk as cw
from Motion import numbers


class Camera:
    def __init__(self, clock, view):
        if view["key"] != clock["key"] or view["cut"] != "0":
            raise ValueError("view break")
        self.eye = np.array(numbers(clock["eye"], 3))
        pitch, yaw, roll = map(math.radians, numbers(clock["aim"], 3))
        if roll != 0:
            raise ValueError("unsupported roll")
        cp, sp = math.cos(pitch), math.sin(pitch)
        cy, sy = math.cos(yaw), math.sin(yaw)
        self.axes = np.array([[cp*cy, cp*sy, sp], [-sy, cy, 0], [-sp*cy, -sp*sy, cp]])
        left, top, w, h = numbers(view["primary"], 4)
        self.origin = np.array([left, top])
        self.size = np.array([w, h])
        self.out = np.array(numbers(view["output"], 4)[2:])
        self.jitter = np.array(numbers(view["jitter"], 2))*[w/2, -h/2]
        fov, = numbers(view["fov"], 1)
        if not 0 < fov < 180 or min(w,h,*self.out) <= 0:
            raise ValueError("invalid projection")
        # UE keeps the output aspect even when the primary rectangle was rounded.
        self.focal = self.out[0]/(2*math.tan(math.radians(fov/2)))

    def pixel(self, index):
        return (np.asarray(index)+.5-self.origin-self.jitter)*self.out/self.size

    def world(self, xy, z):
        if not z > 0 or not math.isfinite(z):
            raise ValueError("nonpositive depth")
        x, y = (xy-self.out/2)/self.focal
        return self.eye + z*(np.array([1, x, -y]) @ self.axes)

    def project(self, world):
        z, x, y = self.axes @ (world-self.eye)
        if not z > 0:
            raise ValueError("behind eye")
        return self.out/2 + np.array([x, -y])*self.focal/z


def anchors(clip, cameras):
    """Check inferred matrices against actual unjittered renderer projections."""
    errors = []
    for (f, key, _), p in clip.points.items():
        if f-1 not in cameras or f not in cameras or "viewDelta" not in p:
            continue
        camera = cameras[f]
        if p["pair"] != "1" or str(key) != clip.view[f]["key"]:
            raise ValueError("unpaired reference")
        xy = np.array(numbers(p["xy"], 2))
        raster = np.array(numbers(p["raster"], 2))
        if np.linalg.norm(raster-xy-camera.jitter) > .001:
            raise ValueError("invalid primary jitter")
        ratio = camera.out/camera.size
        pos = (xy-camera.origin)*ratio
        predicted = pos-cameras[f-1].project(camera.world(pos,float(p["z"])))
        observed = np.array(numbers(p["viewDelta"],2))*ratio
        errors.append(np.linalg.norm(predicted-observed))
    if not errors or max(errors) > .02:
        raise ValueError("missing or inaccurate unjittered matrix check")
    return np.array(errors)


def samples(clip):
    expected = [f+1 for lo,hi in cw.WINDOWS[60] for f in range(lo,hi+1)]
    if clip.rate != 60 or list(clip.shots) != expected or not clip.clock:
        raise ValueError("need all three 60 Hz sequences")
    cameras = {f:Camera(clock, clip.view[f]) for f,clock in clip.clock.items()}
    check = anchors(clip,cameras)
    result = {}
    for f in expected[54:]:
        camera = cameras[f]
        phase = "walk" if f < 1608 else "stop"
        for tag,ref in cw.SITES[phase].items():
            at = f,int(clip.view[f]["key"]),tag
            site = clip.sites[at]
            index = numbers(site["pre"],2)
            if numbers(site["ref"],2) != ref or cw.projected(ref,clip.view[f])[0] != index:
                raise ValueError("different site")
            gpu = clip.gpu[at]
            z, x, y = cw.velocity(gpu, clip.view[f])
            if z is None:
                result[f,tag] = ("uncovered", None, None)
                continue
            pos = camera.pixel(index)
            drift = pos-cameras[f-1].project(camera.world(pos,z))
            if x is None:
                result[f,tag] = ("clear", drift, None)
                continue
            depths = [numbers(cell,3)[2] for cell in gpu["patch"].split("|")]
            # Report discontinuities separately. Never pick a neighbour by its velocity.
            coherent = all(abs(d-z) <= .02*z for d in depths)
            result[f,tag] = ("smooth" if coherent else "mixed",drift,np.array([x,y])-drift)
    return result,check


def bands(clip):
    if not (all(float(clip.host[f]["vx"])>0 for f in range(1608,1627)) and
            all(float(clip.host[f]["vx"])==0 for f in range(1627,1656))):
        raise ValueError("different braking or stop")
    return (("walk",1280,1339), ("approach",1608,1620), ("brake",1621,1626),
            ("settle",1627,1640), ("late",1641,1655))


def summary(values):
    if not values:
        return "-"
    return "/".join(f"{x:.4f}" for x in np.percentile(values,[50,95]))


def report(clip):
    rows,check = samples(clip)
    print(clip.key,"matrix checks",len(check),"max output px",round(max(check),6))
    print("window site counts camera50/95 residual50/95 smoothResidual50/95 (px)")
    for name,start,end in bands(clip):
        for tag in cw.SITES["walk"]:
            part = [rows[f,tag] for f in range(start,end+1)]
            print(name,tag,dict(Counter(s for s,_,_ in part)),
                  summary([np.linalg.norm(a) for _,a,b in part if b is not None]),
                  summary([np.linalg.norm(b) for _,_,b in part if b is not None]),
                  summary([np.linalg.norm(b) for s,_,b in part if s=="smooth"]))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key")
    parser.add_argument("--root",type=Path,default=Path("D:/UnwrittenLands"))
    args=parser.parse_args()
    report(cw.Sequence(args.root,args.key,60,False))
