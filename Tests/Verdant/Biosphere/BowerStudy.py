"""Offline test of all Copse display alternatives and current joint mounts.

Usage: python -B Tests/Verdant/Biosphere/BowerStudy.py [Live133B]
Compare isolated silhouettes. No world render, load, GPU or frame claims.
"""
from collections import Counter
import csv
from math import cos, hypot, sin, tau
from pathlib import Path
import sys

import numpy as np
from ValeVisibility import coverage, project
import Bower
import Copse
from ValeAudit import inspect_mesh, require
from ValeGeometry import LEAF


def tissues(mesh):
    # Exact non-leaf vertices, including each hinge and the rooted rings.
    return [(p,n,c,u,v) for p,n,c,u,v in zip(mesh.points,mesh.normals,mesh.colors,mesh.uv,mesh.uv1)
            if int(v[0])!=LEAF]


def measure(mesh, distance, angle, height):
    # Horizontal view into the lower third, 1280x720, 90 degrees horizontal.
    # Depth-tested leaf area, with wood and fruit able to occlude a blade.
    pose = dict(X=distance,Y=0.,Z=0.,Nx=0.,Ny=0.,Nz=1.,Hx=cos(angle),Hy=sin(angle),Size=1.,Tall=1.)
    eye = (0.,0.,.34*height)
    lower = []
    def zone(depth, lo, sub, camera):
        y = (np.arange(len(depth))+.5)/sub+lo[1]
        # Z reconstructed from screen Y and the winning reciprocal depth
        # without a second crop or a separate pass through the geometry.
        plane = (360.-y[:,None])/640.
        mask = (depth>0.) & (plane>=(.035-camera[2])*depth) & (plane<=(.5*height-camera[2])*depth)
        lower.append(mask)
        return depth>0.
    # Capture the same leaf mask at the first surface to separate low growth.
    def leaf(amount):
        return coverage(pose,mesh,eye,projection=project,tissue=(LEAF,),sub=3,surface=amount)[0]
    total = leaf(zone)
    low = leaf(lambda *_:lower[0])
    return total,low


def mounts(folder):
    # The additive woody pass writes only accepted sites, including scale,
    # tangent and the original (unpadded) reservation. Earlier single shrubs
    # keep those same profiles. No approvals inferred for other layers.
    for world in ("Wildwood","Corrie","Ridge"):
        tally = Counter()
        with (folder/(world+"MixedWood.csv")).open(newline="",encoding="ascii") as stream:
            for r in csv.DictReader(stream):
                code = int(r["Code"])
                if code not in Bower.BY_CODE:
                    continue
                scale = float(r["Scale"])
                expected = Bower.BY_CODE[code]["tiltedRadiusCm"]*.01*scale
                require(.8<=scale<=1.08 and abs(expected-float(r["Radius"]))<1.e-12,"site clearance")
                require(hypot(float(r["EdgeSlopeX"]),float(r["EdgeSlopeY"]))<=.32,"tilt")
                tally[code] += 1
        print(world,"accepted woody mounts",dict(sorted(tally.items())))


def study():
    for name,h in Bower.HABITS.items():
        limits = Bower.LIMITS[name]
        for tier,distance in enumerate((3.,6.,13.,25.)):
            original = Copse.model(name,tier)
            alternative = Bower.model(name,tier)
            require(len(alternative.faces)<=len(original.faces),"triangle growth")
            require(original.anchors==alternative.anchors[:len(original.anchors)],"changed fork or fruit")
            require(tissues(original)==tissues(alternative)[:len(tissues(original))],"changed original wood")
            require(inspect_mesh(original,12500)==limits["sha256"][tier],"control drift")
            height = .01*limits["maxCm"][2]
            observed = np.array([[measure(mesh,distance,tau*i/8,height) for mesh in (original,alternative)]
                                 for i in range(8)])
            totals = observed.sum(axis=0)
            area,low = totals[1]/totals[0]
            print(f"{h.code} L{tier} tris={len(alternative.faces)} "
                  f"area={area:.3f} lower={low:.3f} minimum={min(observed[:,1,0]/observed[:,0,0]):.3f}")


if __name__=="__main__":
    if len(sys.argv)==2:
        mounts(Path(sys.argv[1]))
    study()
