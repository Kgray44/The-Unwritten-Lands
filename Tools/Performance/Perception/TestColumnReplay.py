"""Portable matrix, turnover, and receipt checks, without local survey evidence."""
from copy import deepcopy
from math import radians, sin, cos
import unittest

from . import ColumnReplay as C
from .ColumnLog import POSE, FIELDS


def fixture():
    groups = []
    last = set()
    for i, p in enumerate((None, POSE[0], POSE[1], POSE[2], POSE[1])):
        v = dict(zip(FIELDS, (*p, 90., 2048., 1280., 1024., 640., 1137.778, 0., 0., -1137.778))) if p else {}
        pose = C.Pose(i, p[0], p[1], radians(p[4])) if p else C.Pose(i,-325.,0.,0.)
        current = set(C.desired(pose,4800))
        for key in last:
            d, dot = pose.relative(key)
            if d <= 6700 and (d < 3700 or dot > -.58*d):
                current.add(key)
        n = len(current)
        groups.append(dict(frame=i, eye=(round(pose.x),round(pose.y)), totals=(n,n,30*n),
                           added={k:30 for k in C.desired(pose,4800) if k not in last},
                           slots=tuple(range(len(current-last))) if p else (), views=[v] if p else []))
        last = current
    return groups


class Columns(unittest.TestCase):
    def test_pose_and_retention(self):
        data = fixture()
        result = C.reconstruct(data)
        self.assertEqual([len(x.population) for x in result], [48,56,60,58,58])
        self.assertEqual([len(x.added) for x in result], [48,11,19,3,0])
        self.assertEqual([len(x.removed) for x in result], [0,3,15,5,0])
        self.assertEqual(result[3].population, result[4].population)
        self.assertNotEqual(result[2].population,result[4].population)
        self.assertNotIn("None", C.encode(result[1:]))
        for bad in (0,1,2,3,4,5):
            trial = deepcopy(data)
            group = trial[2]
            if bad == 0:
                group["added"].popitem()
            elif bad == 1:
                group["totals"] = (60,60,1799)
            elif bad == 2:
                group["views"] = []
            elif bad == 3:
                group["views"].append(dict(group["views"][0], pitch=1.))
            elif bad == 4:
                group["eye"] = (0,0)
            else:
                group["added"][(11,11)] = group["added"].popitem()[1]
            with self.assertRaises(ValueError):
                C.reconstruct(trial)

    def test_measured_focal_basis_and_offset(self):
        for group in fixture()[1:]:
            for skew in (0., .25):
                v = dict(group["views"][0], ux=skew, ry=-skew, cx=1024.+skew)
                pitch, yaw = radians(v["pitch"]),radians(v["yaw"])
                c,s,a,b = cos(pitch),sin(pitch),cos(yaw),sin(yaw)
                for d,r,u in ((2.,0.,0.),(2.,.2,0.),(2.,0.,.2),(4.,-.32,.24)):
                    x = v["x"]/100+d*c*a-r*b-u*s*a
                    y = v["y"]/100+d*c*b+r*a-u*s*b
                    z = v["z"]/100+d*s+u*c
                    m = C.matrix(v,0.)
                    px, py, _, w = [sum(i*j for i,j in zip((x,y,z,1),col)) for col in zip(*m)]
                    self.assertAlmostEqual(w,d)
                    self.assertAlmostEqual(1024*(1+px/w),v["cx"]+(r*v["rx"]+u*v["ux"])/d)
                    self.assertAlmostEqual(640*(1-py/w),v["cy"]+(r*v["ry"]+u*v["uy"])/d)

    def test_stable_near_first_order_and_missing_targets(self):
        pose = C.reconstruct(fixture())[1]
        early, late = pose.added[0], pose.added[-1]
        self.assertIn(early, pose.near)
        self.assertEqual(C.order(pose,{late}), dict(promoted=1, delayed=9,
                         last_possible_advance=9, worst_delay=1, promotion_ticks=[9]))
        self.assertIsNone(C.order(C.reconstruct(fixture())[-1], {early})["worst_delay"])
        self.assertEqual(C.order(pose,{early})["last_possible_advance"],0)
        self.assertIsNone(C.order(pose,set())["last_possible_advance"])
        data = fixture()
        data[1]["added"] = dict(reversed(list(data[1]["added"].items())))
        with self.assertRaises(ValueError):
            C.reconstruct(data)

    def test_mask_validation(self):
        poses = C.reconstruct(fixture())[1:]
        rows = [ch*len(p.population) for p,ch in zip(poses,"0746")]
        good = "\n".join(rows)
        result = C.summarize(poses,good)
        self.assertEqual(result[0]["snapshots"][1]["possibly_needed_again"],41)
        self.assertEqual(result[0]["snapshots"][1]["plants_in_returning_tiles"],1230)
        for bad in (good[:-1], good+"\n7", "5"+good[1:], "1"+good[1:]):
            with self.assertRaises(ValueError):
                C.summarize(poses,bad)
