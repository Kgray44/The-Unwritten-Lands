"""Check the native portable profile reader against the actual eleven mesh families."""
from itertools import combinations
import math
import subprocess
import unittest

import numpy as np

from CheckNeedle import ROOT, Verify
from ShootProbe import screen_samples
import StandTable
import Birch
import GroveMaple
import StandMaple

HEADERS = ROOT/"Source/UnwrittenLands/Verdant/Arbor"


def cover(m,yaw,pitch):
    # Orthographic probe at 6.25 cm. The low-frequency birch mask is .42
    # from the centre in each lane. Keep the original unmasked leaf blades.
    dx,dy = math.cos(yaw),math.sin(yaw)
    sn,cs = math.sin(pitch),math.cos(pitch)
    mat = np.array([[-dy,dx,0.],[-dx*sn,-dy*sn,cs]])
    z = np.array(m.points)@mat.T*.16
    s = np.column_stack((z,np.full(len(z),10000.)))
    rect = (-160,-90,160,270)
    if not ((z>rect[:2]).all() and (z<rect[2:]).all()):
        raise ValueError("clipped projection")
    wood,card,st,*_ = screen_samples(m,s,rect)
    keep = abs(np.mod(2*st[:,0],1.)-.5)<=.42
    return set(wood)|set(card[keep])


def iou(a,b):
    return len(a&b)/len(a|b)


class StandTest(unittest.TestCase):
    def test_profile_reader(self):
        native = subprocess.check_output([ROOT/"Saved/ArborSeats/stand.exe"],text=True)
        rows = {int(row[0]):row[1:] for row in map(str.split,native.splitlines())}
        self.assertEqual(set(rows),set(StandTable.RECIPES))
        specs = (HEADERS/"StandMeshes.h").read_text()
        for code,(g,name) in StandTable.RECIPES.items():
            species,variant,stage,*fields = rows[code]
            crown,root,clearance,relief,lo,hi = map(float,fields)
            self.assertEqual(species,("picea_rubens","acer_saccharum","betula_papyrifera")[code//100-1])
            self.assertEqual((variant,stage),(name,g.HABITS[name].stage))
            ms = [g.model(name,lod) for lod in range(4)]
            self.assertIn(StandTable.row(code,ms),specs)
            counts = []
            for lod,m in enumerate(ms):
                self.assertEqual(vars(g.model(name,lod)),vars(m))
                xyz,uv,colors = map(np.asarray,(m.points,m.uv,m.colors))
                self.assertTrue(np.isfinite(np.column_stack((xyz,uv,colors))).all())
                self.assertTrue(np.allclose(np.linalg.norm(m.normals,axis=1),1.))
                self.assertTrue((colors[:,3]>=0.).all() and (colors[:,3]<=1.).all())
                ids = np.array(m.faces)
                self.assertTrue(np.array_equal(np.unique(ids),np.arange(len(xyz))))
                a,b,c = xyz[ids].transpose(1,0,2)
                self.assertGreater(np.linalg.norm(np.cross(b-a,c-a),axis=1).min(),.0001)
                self.assertLessEqual(len(ids),(26000,7400,2700,720)[lod])
                r = np.linalg.norm(xyz[:,:2],axis=1)
                live = uv[:,0]>=5.5
                fixed = code==205
                for scale in (lo,1.,hi):
                    pad = 0. if fixed else math.hypot(*g.PADDING[:2])
                    self.assertLessEqual((r.max()+pad)*scale,crown*100*scale)
                    if not fixed:
                        self.assertLessEqual(r[xyz[:,2]<0.].max()*scale,root*100*scale)
                        self.assertGreaterEqual((xyz[live,2].min()-g.PADDING[2])*scale,clearance*100*scale)
                        self.assertLess(xyz[:,2].min(),-100*relief)
                    else:
                        self.assertFalse(live.any() or colors[:,3].any())
                cap=name if g is Birch and lod==0 else None
                counts.append(Verify.render_vertices(m,cap))
            print(code,name,"triangles",[len(m.faces) for m in ms],"render vertices",counts)

    def test_existing_maples(self):
        for name in GroveMaple.HABITS:
            self.assertEqual(StandMaple.lock(name),435.)
            for level in range(4):
                self.assertEqual(vars(StandMaple.model(name,level)),vars(GroveMaple.model(name,level)))
        with self.assertRaises(ValueError):
            StandMaple.model("Crown",0)

    def test_birch(self):
        for name,h in Birch.HABITS.items():
            for index in range(len(h.stems)):
                knots = list(Birch.stem(h,index))
                arms = list(Birch.branches(h,index,knots))
                self.assertEqual(len(arms),h.stems[index][-1])
                for b in arms:
                    p = b.path[0]
                    self.assertTrue(np.allclose(Birch.at_height(knots,p[2])[0],p))
            with self.assertRaises(ValueError):
                Birch.model(name,4)
            m = Birch.model(name,0)
            blades = sum(u>9.5 for u,v in m.uv)
            self.assertEqual(blades%53,0)
            self.assertGreaterEqual(blades//53,40)
            # Verify side retention using actual alternate twig directions.
            if h.stage!="sapling":
                live = next(b for b in arms if not b.broken)
                test = Birch.Mesh()
                Birch.twigs(test,h,live,2)
                starts = np.array([i for i,uv in enumerate(test.uv) if uv==(8.5,0.)])
                self.assertGreater(len(starts),0)
                for i,j,k in starts.reshape(-1,3):
                    v = np.array(test.points)
                    # Six ribbon vertices immediately precede three sprays.
                    d = v[i-2:i].mean(axis=0)-v[i-6:i-4].mean(axis=0)
                    signs = [np.cross(d,v[q+3]-v[q])[2] for q in (i,j,k)]
                    self.assertGreater(max(signs),0.)
                    self.assertLess(min(signs),0.)

    def test_silhouettes(self):
        models = {k:[Birch.model(k,i) for i in range(4)] for k in Birch.HABITS}
        metrics = {k:[] for k in models}
        similarity = []
        for yaw in np.arange(6)*math.pi/6:
            for pitch in (0.,.26):
                near = []
                for name,tiers in models.items():
                    silhouettes = [cover(m,yaw,pitch) for m in tiers]
                    near.append(silhouettes[0])
                    metrics[name].append([(iou(a,b),len(b)/len(a))
                                          for a,b in zip(silhouettes,silhouettes[1:])])
                similarity.extend(iou(a,b) for a,b in combinations(near,2))
        for name,data in metrics.items():
            tests = np.array(data)
            print(name,"minimum adjacent IoU",np.round(tests[:,:,0].min(axis=0),3),
                  "mean area ratio",np.round(tests[:,:,1].mean(axis=0),3))
            self.assertGreater(tests[:,:,0].min(),.48)
            self.assertGreater(tests[:,:,1].min(),.67)
            self.assertLess(tests[:,:,1].max(),1.27)
        print("maximum cross-form near IoU",round(max(similarity),3))
        self.assertLess(max(similarity),.54)


if __name__=="__main__":
    unittest.main()
