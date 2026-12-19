"""A1C. Actual 106 V02 start pose, offline geometry and coverage probes only."""
import math
from pathlib import Path
import sys
import unittest

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT/"Tools/Verdant/Arbor"),str(ROOT/"Tools")]
import Branchlets
import Needle
import Spruce
import Verify


def poses():
    return np.loadtxt(ROOT/"Saved/ArborSeats/poses.txt")


def world(t,points):
    yaw,roll = np.radians(t[7:9])
    c,d = math.cos(yaw),math.sin(yaw)
    a,b = math.cos(roll),math.sin(roll)
    matrix = np.array([[c,d,0],[-d*a,c*a,-b],[-d*b,c*b,a]])*t[9:,None]
    return points@matrix+t[4:7]


def close_hits(t,m):
    # All 16:9, FOV83 rays through a 32x18 grid. Count opaque triangle
    # crossings within 120 cm, before any cutouts or depth rejection.
    eye = np.array([-600.,6000.,1637.])
    yaw,pitch = np.radians((50.194,22.593))
    right = np.array([-math.sin(yaw),math.cos(yaw),0.])
    front = np.array([math.cos(yaw)*math.cos(pitch),math.sin(yaw)*math.cos(pitch),math.sin(pitch)])
    up = np.cross(front,right)
    points = world(t,np.asarray(m.points))-eye
    xyz = points[np.asarray(m.faces)]
    verts = xyz[(xyz@front).min(axis=1)<120.]
    verts = verts[(verts@front).max(axis=1)>0.]
    # Vectorized intersect against all two-sided triangles in the slab.
    a,b,c = verts.transpose(1,0,2)
    e,f = b-a,c-a
    p = np.cross(-a,e)
    hits = []
    for x in np.arange(-15.5,16.):
        for y in np.arange(-8.5,9.):
            ray = front+(x*right+y*up)*math.tan(math.radians(41.5))/16.
            h = np.cross(ray,f)
            det = np.sum(e*h,axis=1)
            det[abs(det)<1e-9] = np.nan
            u = -np.sum(a*h,axis=1)/det
            v = np.sum(ray*p,axis=1)/det
            d = np.sum(f*p,axis=1)/det
            hits.append(((u>=0.)&(v>=0.)&(u+v<=1.)&(d>=1.)&(d<=120.)).sum())
    return np.linalg.norm(points,axis=1).min(),np.count_nonzero(hits),sum(hits)


class NeedleTest(unittest.TestCase):
    def test_shoot_margins(self):
        data = np.frombuffer(Branchlets.build(),dtype=np.uint8).reshape(1024,1024,4)
        a = data[:,:,3]/255.
        self.assertTrue((a[0,[256,768]]>.5).all())
        self.assertFalse(a[:,500:524].any())
        for lod in range(6):
            y,x = np.nonzero(a>=.48)
            t = (y+.5)/len(a)
            d = abs((x+.5)%(len(a)/2)*4/len(a)-1)
            coverage = np.mean(a>=.48)
            inside = np.mean((d<=t/.1)&(d<=(1.-t)/.16))
            print("box source",lod,"alpha",round(coverage,4),"close UV retention",round(inside,4))
            self.assertGreater(inside,.98)
            self.assertTrue(.24<coverage<.4)
            a = a.reshape(len(a)//2,2,-1,2).mean(axis=(1,3))

    def test_reference(self):
        rows = poses()
        self.assertEqual(list(np.bincount(rows[:,2].astype(int))),[17,18,11])
        row, = [t for t in rows if tuple(t[:2])==(-2,16)]
        self.assertEqual(row[2],1)
        base = close_hits(row,Spruce.model("Gale",0))
        trial = close_hits(row,Needle.model("Gale",0))
        print("Gale start nearest vertex cm / rays blocked / crossings",base,trial)
        self.assertLess(base[0],10.)
        self.assertGreater(trial[0],55.)
        self.assertLess(trial[2],base[2]*.5)

    def test_forms(self):
        for name in Needle.HABITS:
            tiers = [Needle.model(name,i) for i in range(4)]
            for lod,m in enumerate(tiers):
                self.assertEqual(vars(m),vars(Needle.model(name,lod)))
                self.assertLess(len(m.faces),(22000,7000,2900,500)[lod])
                self.assertTrue(np.isfinite(m.points).all())
                self.assertTrue(np.allclose(np.linalg.norm(m.normals,axis=1),1.))
                self.assertTrue(np.array_equal(np.unique(m.faces),np.arange(len(m.points))))
                idx = np.asarray(m.faces)
                tags = (np.array(m.uv)[:,0]/2).astype(int)[idx]
                self.assertTrue((np.ptp(tags,axis=1)==0).all())
                a,b,c = np.array(m.points)[idx].transpose(1,0,2)
                area = np.cross(b-a,c-a)
                self.assertTrue((np.linalg.norm(area,axis=1)>.0001).all())
                n = np.array(m.normals)[idx].mean(axis=1)
                leaf = tags[:,0]>=3
                self.assertTrue(((n[leaf]*area[leaf]).sum(axis=1)<0.).all())
                if not lod:
                    self.assertGreater((tags[:,0]==5).sum(),900)
                wood = tags[:,0]==0
                original = Spruce.Mesh()
                Spruce.bole(original,Spruce.HABITS[name],lod)
                self.assertEqual(m.points[:len(original.points)],original.points)
                self.assertTrue(wood.any())
            print(name,[len(m.faces) for m in tiers],[Verify.render_vertices(m) for m in tiers])


if __name__=="__main__":
    unittest.main(verbosity=2)
