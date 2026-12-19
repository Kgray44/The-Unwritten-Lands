"""Offline DuneBent controls. Run with python -B, NumPy, no Unreal process."""
import json
import math
from pathlib import Path
import sys
from types import ModuleType
from unittest.mock import patch

import numpy as np

TOOLS = Path(__file__).resolve().parents[3]/"Tools"
sys.path[:0] = [str(TOOLS/"Verdant/Biosphere"), str(TOOLS)]
import DuneBent as bent
from DuneBent import require
from DuneBentAuthor import check_profile, verify

# Exercise the real Marram and GroveArt data constructors, with no editor calls.
with patch.dict(sys.modules, unreal=ModuleType("unreal")):
    from Marram import _patch

HULL = ((-10, -75), (44, -75), (74, -45), (74, 30),
        (46, 58), (-32, 58), (-73, 17), (-73, -12))
# Projected area in the two recorded sight directions, across 12 patch yaws.
# These are geometry comparisons without world occlusion, shader, AA or post.
VIEWS = {"DuffC16": (-53.791, 45.507), "SaplingsB18": (-35.785, 18.)}


def indices(mesh, t):
    return np.flatnonzero(np.array(mesh.uv)[:, 1] == t)


def positions(mesh):
    return np.array(mesh.points, dtype=np.float32).astype(float)


def area(mesh, pitch, yaw):
    p, y = math.radians(pitch), np.radians(yaw+np.arange(12)*30.)
    sight = np.array([np.cos(y)*math.cos(p), np.sin(y)*math.cos(p), np.full_like(y, math.sin(p))])
    a, b, c = positions(mesh)[np.array(mesh.faces)].transpose(1, 0, 2)
    return .5*np.sum(abs(np.cross(b-a, c-a)@sight), axis=0)


def check_mounts(ref, alt, count):
    foot, tip = indices(alt, 0.), indices(alt, 1.)
    require(len(foot) == 2*count and len(tip) == count, "blade roster")
    a, b = positions(ref), positions(alt)
    require(np.array_equal(np.min(a, 0), np.min(b, 0)) and
            np.array_equal(np.max(a, 0), np.max(b, 0)), "blade box or fit changed")
    for t, rows in ((0., foot), (1., tip)):
        cols = indices(ref, t)
        require(np.array_equal(a[cols], b[rows]) and
                np.array_equal(np.array(ref.uv)[cols], np.array(alt.uv)[rows]) and
                np.array_equal(np.array(ref.colors)[cols, 3], np.array(alt.colors)[rows, 3]),
                "root or tip changed")
    for (x, y), (u, v) in zip(HULL, HULL[1:]+HULL[:1]):
        require(np.all((u-x)*(b[foot, 1]-y) >= (v-y)*(b[foot, 0]-x)), "MarramSeat")
    require(np.all(b[foot, 2] == -6.) and np.all(np.array(alt.colors)[foot, 3] == 0.), "seat")
    starts = foot[::2]
    for j, k in zip(starts, tip, strict=True):
        ts = np.array(alt.uv[j:k+1])[:, 1]
        require(np.all(np.diff(ts[::2]) > 0) and np.all(np.diff(b[j:k+1:2, 2]) > 0), "tip reversal")
        require(np.allclose(np.array(alt.colors[j:k+1])[:, 3], ts*ts*alt.colors[k][3],
                            rtol=0., atol=1.e-12), "flex mask")


def turn(mesh, points):
    # Largest adjacent change of centreline heading, per blade.
    tip = indices(mesh, 1.)
    stem = np.delete(points, tip, axis=0).reshape(-1, 2, 3).mean(axis=1)
    ends = (tip-np.arange(len(tip)))//2
    starts = np.r_[0, ends[:-1]]
    width = np.diff(np.r_[0, tip+1])//2
    turns = []
    for n in np.unique(width):
        i = width == n
        centres = np.concatenate((stem[starts[i, None]+np.arange(n)], points[tip[i], None]), axis=1)
        delta = np.diff(centres, axis=1)
        direction = delta/np.linalg.norm(delta, axis=2, keepdims=True)
        cosine = (direction[:, :-1]*direction[:, 1:]).sum(axis=2)
        turns.extend(np.degrees(np.arccos(np.clip(cosine.min(axis=1), -1., 1.))))
    return np.array(turns)


def motion(mesh, scale, slope, bearing, load, contact):
    # M_StoneGrass bend from prescribed wind load at the canopy output.
    # Vary shelter, phase and across-leg pressure spatially. These probes
    # exercise the downstream limits, not exact gusts from a recorded frame.
    p = positions(mesh)
    q = p*scale
    s, c = math.sin(slope), math.cos(slope)
    rot = np.array(((c, 0., -s), (0., 1., 0.), (s, 0., c)))
    up = rot[2]
    t = np.array(mesh.uv, dtype=np.float16).astype(float)[:, 1]
    alpha = np.rint(np.array(mesh.colors)[:, 3]*255.)/255.
    weight = t*(.65+.35*np.clip(alpha/np.maximum(t*t, .02), 0., 1.))
    along = np.array((math.cos(bearing), math.sin(bearing), 0.))
    side = np.array((-along[1], along[0], 0.))
    face = (q@rot@along)*.013
    shape = np.sin(p[:, 0]*.042-p[:, 1]*.056+1.7)
    shelter = np.clip(.52-.36*face+.23*shape, 0., 1.)
    lean = (1.12+.36*shape[:, None])*along+.55*np.sin(face[:, None])*side
    bend = lean*load*(.68+.59*shelter[:, None])
    if contact:
        d = (q*(1, 1, 0))@rot
        # One sole at patch centre, plus one shin 34 cm ahead.
        def decay(x, lo, hi):
            f = np.clip((x-lo)/(hi-lo), 0., 1.)
            return 1.-f*f*(3.-2.*f)
        dz = abs(d[:, 2])
        x, y = d[:, :2]@along[:2], d[:, :2]@side[:2]
        leg = decay((x-34.)**2+y*y, 64., 1600.)*decay(dz, 18., 48.)
        sole = decay(x*x/625.+y*y/196., .11, 1.)*decay(dz, 11., 28.)
        pressed = (1.26*leg+4.6*sole)[:, None]*along+(2.45*leg*y/np.sqrt(y*y+36.))[:, None]*side
        pressure = (leg+sole)[:, None]
        bend = bend*(1.-.94*np.minimum(1., pressure))+pressed/np.maximum(1., pressure)
    bend *= weight[:, None]
    bend -= (bend@up)[:, None]*up
    height = (p[:, 2]+6.)*scale[2]
    offset = ((up+bend)/np.linalg.norm(up+bend, axis=1, keepdims=True)-up)*height[:, None]
    rim = scale[1] >= 1.4*scale[0]
    cap = min(43., 30.*scale[0]) if rim else 43.
    travel = np.linalg.norm(offset, axis=1)
    offset *= (cap/(np.hypot(cap, travel) if rim else np.maximum(cap, travel)))[:, None]
    require(np.all(np.linalg.norm(offset, axis=1) <= np.minimum(1.415*height, cap)+1.e-8), "gust")
    require(np.all(offset[indices(mesh, 0.)] == 0.), "foot drift")
    return q@rot+offset


def compare(ref, alt, level):
    check_mounts(ref, alt, (228, 114, 57)[level])
    for name, view in VIEWS.items():
        ratio = area(alt, *view)/area(ref, *view)
        print(f"L{level} {name} summed projected area {ratio.min():.3f}..{ratio.max():.3f}x")
        require(np.all((ratio > .93) & (ratio < 1.07)), "lost silhouette")
    ta, tb = indices(ref, 1.), indices(alt, 1.)
    old = np.array(ref.colors)[ta, :3]
    new = np.array(alt.colors)[tb, :3]
    dry = old[:, 0] > old[:, 1]
    require(np.array_equal(dry, new[:, 0] > new[:, 1]), "lost dry/green mix")
    light = np.array((.2126, .7152, .0722))
    print(f"L{level} RGB linear tip Y95 {np.percentile(old@light,95):.4f} -> {np.percentile(new@light,95):.4f}")
    require(np.percentile(new@light, 95) < .75*np.percentile(old@light, 95), "tip glare")
    if level == 0:
        def widths(m, idx):
            p = positions(m)
            return np.linalg.norm(p[idx-1]-p[idx-2], axis=1)
        a, b = widths(ref, ta), widths(alt, tb)
        print(f"L0 final row mean width {a.mean():.3f} -> {b.mean():.3f} cm, {dry.sum()} fawn")
        require(np.all(b < .8*a), "blunt final row")
    if level < 2:
        a, b = [turn(m, positions(m)) for m in (ref, alt)]
        print(f"L{level} rest turn p95 {np.percentile(a,95):.2f} -> {np.percentile(b,95):.2f} deg, "
              f"max {a.max():.2f} -> {b.max():.2f}")
        require(np.percentile(b, 95) < .85*np.percentile(a, 95), "rest elbow")
    for load, contact, label in ((.58, False, "wind"), (1.35, True, "contact")):
        turns = [[], []]
        for scale, slope in (((1., 1., 1.), 0.), ((1.43, 1.16, 1.22), .43),
                             ((.11, .35, .52), .29), ((.46, .88, .60), -.38)):
            for k in range(8):
                a, b = [motion(m, scale, slope, k*math.pi/4., load, contact) for m in (ref, alt)]
                require(np.allclose(a[ta], b[tb], atol=1.e-9, rtol=0.), "terminal drift")
                if level == 0:
                    turns[0].extend(turn(ref, a))
                    turns[1].extend(turn(alt, b))
        if level == 0:
            a, b = np.percentile(turns, 95, axis=1)
            print(f"L0 {label} turn p95 {a:.2f} -> {b:.2f} deg")
            require(b < a, "motion elbow")


def run():
    old = [_patch(i) for i in range(3)]
    new = [bent.model(m, i) for i, m in enumerate(old)]
    receipt = json.loads(bent.RECEIPT.read_text(encoding="utf-8"))
    require(bent.describe(new) == receipt, "unreviewed buffers")
    require([len(m.faces) for m in old] == [1140, 342, 57] and
            receipt["triangles"][0] <= 1596 and receipt["triangles"][1:] == [342, 57], "tier budget")
    for i in reversed(range(3)):
        require(bent.inspect(bent.model(_patch(i), i)) == receipt["geometrySha256"][i], "reordered")
        compare(old[i], new[i], i)
    # Regression controls guard against an interior edge shift despite an
    # unchanged patch box, and against losing flex on a non-terminal row.
    for field, index, delta in (("points", 0, (.01, 0., 0.)), ("colors", 2, (0., 0., 0., .01))):
        damaged = bent.model(_patch(0), 0)
        values = getattr(damaged, field)
        values[index] = tuple(a+b for a, b in zip(values[index], delta))
        try:
            check_mounts(old[0], damaged, 228)
        except ValueError as exc:
            require(str(exc) == ("root or tip changed" if field == "points" else "flex mask"), str(exc))
        else:
            raise AssertionError("accepted invalid "+field)
    # Simulated reduction counts for the exact stock reduction settings.
    # The engine logs the actual render counts during the authoring pass.
    for i, example in enumerate((1140, 570, 285)):
        check_profile(i, len(old[i].faces), example, 0, 1./(2**i), len(new[i].faces))
    for row in ((1, 570, 570, 0, .50, 342), (1, 342, 341, 0, .50, 342),
                (2, 57, 285, 2, .25, 57), (2, 57, 285, 0, 1., 57)):
        try:
            check_profile(*row)
        except ValueError:
            continue
        raise AssertionError("accepted incompatible stock profile")
    if len(sys.argv) == 2:
        verify(Path(sys.argv[1]))
    print("PASS 19 crowns, 798 root vertices, 399 tips, 64 motion poses per tier", receipt["triangles"])


if __name__ == "__main__":
    run()
