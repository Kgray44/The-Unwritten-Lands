"""Authoring tests for reusable forest-floor assets. No placement or Unreal."""
from pathlib import Path
import math
import re
import sys
import unittest

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT/"Tools/Verdant/Arbor"),str(ROOT/"Tools")]
import ForestFloor as art
import FloorTissue
import FootGrass
from WindField import FIELD
from Crown import coverage

HEADER = (ROOT/"Source/UnwrittenLands/Verdant/Arbor/ForestFloor.h").read_text()
# Limits at unit scale from the existing Biosphere v1 slots, centimetres.
SPACE = {"Fern":46, "Moss":30, "Fungi":22, "Bilberry":46, "Sorrel":30, "Oat":34, "Reed":38}
PAD = {name:22 if name=="Fungi" else 30 for name in SPACE}


def dimensions(m):
    return np.array(m.points)


class FloorTest(unittest.TestCase):
    def test_roots_meet_the_actual_domes(self):
        m = art.model("Cushion",0)
        p = dimensions(m)
        bands = (np.asarray(m.uv)[:,0]/2).astype(int)
        idx = np.asarray(m.faces)
        surface = p[idx[bands[idx[:,0]]==4]]
        starts = p[(bands==5)&(np.asarray(m.uv)[:,1]==0.)]
        a,b,c = surface.transpose(1,0,2)
        v,w = b-a,c-a
        uv = np.linalg.inv(np.stack((v[:,:2],w[:,:2]),axis=-1))
        roots = np.unique(starts,axis=0)
        self.assertEqual(len(roots)*5,len(starts))
        for root in roots:
            x,y = np.einsum('ijk,ik->ji',uv,root[:2]-a[:,:2])
            z = a[:,2]+x*v[:,2]+y*w[:,2]
            self.assertTrue(((x>=-1e-8)&(y>=-1e-8)&(x+y<=1.+1e-8)&
                             np.isclose(z-root[2],.035)).any())

    def test_tissue(self):
        self.assertFalse(hasattr(FloorTissue,"MASK"))
        self.assertIn(FIELD,FloorTissue.SWAY)
        self.assertIn(FootGrass.CONTACT,FloorTissue.SWAY)
        self.assertIn("speed<.001 && GrassLegCount<.5 && GrassPrintCount<.5",FloorTissue.SWAY)
        self.assertIn("float3 rel = axes[2]*LocalCm.z;",FloorTissue.SWAY)
        self.assertIn("motion = bend-up*dot(bend-motion,up);",FloorTissue.SWAY)
        FootGrass.check_pins(FloorTissue.SCALARS+FloorTissue.VECTORS,True)
        for name in FloorTissue.SCALARS+FloorTissue.VECTORS:
            self.assertIn(name,FloorTissue.SWAY)
        self.assertIn("950.,2200.",FloorTissue.SWAY)
        self.assertIn("Compliance<=0.",FloorTissue.SWAY)
        self.assertIn("float3(-4.,-4.,-1.5),float3(4.,4.,1.5)",FloorTissue.SWAY)
        self.assertIn("sori = step(5.5,UV.x)*back",FloorTissue.SURFACE)
        for attr,values in (("ScreenSizes",art.SIZES),("WindPaddingCm",art.PADDING)):
            text = re.search(attr+r"\[\]=\{([^}]+)",HEADER)[1]
            self.assertEqual(list(map(float,text.split(","))),list(values))

    def test_profiles_and_geometry(self):
        for name,h in art.HABITS.items():
            with self.subTest(variant=name):
                forms = [art.model(name,k) for k in range(len(art.SIZES))]
                row, = [s for s in HEADER.split("}") if f'TEXT("{name}")' in s]
                for label in (h.species,h.stage,h.stock,h.support):
                    self.assertIn(f'TEXT("{label}")',row)
                values = list(map(float,re.findall(r"-?\d*\.?\d+",row.split("FBox(")[1])))
                rest,root,compliance,lo,hi,dry,wet,drain,salt = values[6:]
                self.assertTrue(0<=lo<hi<=1 and 0<=dry<wet<=1 and 0<=drain<=1 and 0<=salt<=1)
                self.assertEqual(compliance,h.compliance)
                p = np.concatenate([dimensions(m) for m in forms])
                self.assertTrue(np.isfinite(p).all())
                self.assertEqual(values[:6],[*np.floor(p.min(axis=0)-art.padding(name)),
                                              *np.ceil(p.max(axis=0)+art.padding(name))])
                r = np.linalg.norm(p[:,:2],axis=1)
                self.assertEqual(math.ceil(r.max()),rest)
                self.assertLessEqual(r[p[:,2]<=0].max(),root)
                self.assertLessEqual(root,PAD[h.stock])
                self.assertLessEqual(rest+math.hypot(*art.padding(name)[:2]),SPACE[h.stock])
                counts = [len(m.faces) for m in forms]
                self.assertTrue(all(a>b for a,b in zip(counts,counts[1:])))
                for k,m in enumerate(forms):
                    self.assertEqual(vars(m),vars(art.model(name,k)))
                    far_cap = {"Lowbush":280,"Rye":325}.get(name,200)
                    self.assertLess(len(m.faces),(12000,3600,1000,far_cap)[k])
                    p = dimensions(m)
                    self.assertLess(p[:,2].min(),0.)
                    self.assertGreater(p[:,2].max(),0.)
                    idx = np.asarray(m.faces)
                    self.assertEqual(set(idx.flatten()),set(range(len(p))))
                    color = np.asarray(m.colors)
                    self.assertTrue(((color>=0)&(color<=1)).all())
                    self.assertEqual(bool(color[:,3].any()),compliance>0.)
                    self.assertTrue((color[p[:,2]<=0,3]==0.).all())
                    bands = (np.asarray(m.uv)[:,0]/2).astype(int)
                    self.assertTrue(np.all(np.ptp(bands[idx],axis=1)==0))
                    if name=="Christmas":
                        self.assertEqual(set(bands),{1,2,3} if k<3 else {2})
                    if name=="Orange":
                        self.assertEqual((bands[idx[:,0]]==9).sum(),0 if k else 6*28*4)
                    if name=="WakeRobin":
                        petals = p[(bands==12)&(np.array(m.uv)[:,1]==1.)]
                        self.assertEqual(len(petals),3*(3 if k==0 else 2))
                    if name=="Lowbush":
                        leaf = (bands==10)&(np.asarray(m.uv)[:,1]==0.)
                        self.assertEqual(leaf.sum(),90*(3,2,2,1)[k])
                        if k==0:
                            bases = p[leaf].reshape(90,3,3).mean(axis=1)
                        else:
                            self.assertTrue(np.allclose(bases,p[leaf].reshape(90,-1,3).mean(axis=1)))
                    if name in ("Rye","Plume"):
                        self.assertEqual(set(bands),{1,13,14})
                    a,b,c = p[idx].transpose(1,0,2)
                    area = np.cross(b-a,c-a)
                    self.assertGreater(np.linalg.norm(area,axis=1).min(),.0002)
                    n = np.asarray(m.normals)
                    self.assertTrue(np.allclose(np.linalg.norm(n,axis=1),1.))
                    self.assertTrue(((n[idx].mean(axis=1)*area).sum(axis=1)<0.).all())
                print(name,counts,"vertices",[len(m.points) for m in forms])

    def test_coverage(self):
        for name in art.HABITS:
            forms = [art.model(name,k) for k in range(len(art.SIZES))]
            for m in forms:
                # Disable Landscape's branch cutouts on opaque geometry.
                m.uv = [(0.,0.)]*len(m.points)
                scale = 75. if not art.HABITS[name].compliance else 37.5 if name=="WakeRobin" else 12.5
                m.points = [art.mul(p,scale) for p in m.points]
            ratios,ious = [],[]
            for pitch in (.26,.78,math.pi/2):
                for k in range(6):
                    sets = [coverage(m,k*math.pi/3,pitch) for m in forms]
                    for a,b in zip(sets,sets[1:]):
                        ratios.append(len(b)/len(a))
                        ious.append(len(a&b)/len(a|b))
            print(name,"projected area",round(min(ratios),3),round(max(ratios),3),
                  "lowest IoU",round(min(ious),3))
            self.assertGreater(min(ious),.55)
            self.assertGreater(min(ratios),.75)
            self.assertLess(max(ratios),1.2)


if __name__=="__main__":
    unittest.main(verbosity=2)
