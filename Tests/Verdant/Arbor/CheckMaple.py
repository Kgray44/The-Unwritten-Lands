"""Geometry and native descriptor checks. Requires NumPy, no editor."""
from pathlib import Path
import math
import re
import sys
import unittest

import numpy as np

ROOT=Path(__file__).resolve().parents[3]
sys.path[:0]=[str(ROOT/"Tools/Verdant/Arbor"),str(ROOT/"Tools")]
import Maple as maple
import MapleTissue
import Tissue
from Crown import coverage

HEADER=(ROOT/"Source/UnwrittenLands/Verdant/Arbor/SugarMaple.h").read_text()


class MapleTest(unittest.TestCase):
    def test_opposite_and_damaged_growth(self):
        for k in range(5):
            a,b=maple.pair_angles(.81,k)
            self.assertAlmostEqual(b-a,math.pi)
            self.assertAlmostEqual(maple.pair_angles(.81,k+1)[0]-a,math.pi/2)
        for key,habit in maple.HABITS.items():
            branches=list(maple.limbs(habit))
            self.assertEqual(len(branches),2*habit.nodes)
            if key=="Elder":
                self.assertTrue(any(b.dead for b in branches))
            if key=="Windfall":
                self.assertEqual(habit.compliance,0.)
            for one,two in zip(branches[::2],branches[1::2]):
                self.assertEqual(one.path[0],two.path[0])
                self.assertLess(math.cos(one.azimuth-two.azimuth),-.79)

    def test_surfaces(self):
        self.assertIn(Tissue.COAST,MapleTissue.SWAY)
        self.assertTrue(MapleTissue.SWAY.startswith("if (Compliance<=0.)"))
        self.assertTrue(MapleTissue.SWAY.endswith(Tissue.LIMIT))
        self.assertIn("PlateDepth",MapleTissue.SURFACE)
        self.assertIn("float juvenile",MapleTissue.SWAY)
        # Distinguish lobes from the shorter serrations. Require deep
        # indentations on both sides of each lateral tip.
        lobes=[b for a,b,c in zip(maple.HALF,maple.HALF[1:],maple.HALF[2:])
               if b[0]>.46 and b[0]-max(a[0],c[0])>.08]
        self.assertEqual(2,len(lobes))
        self.assertLess(lobes[0][1],.25)
        self.assertGreater(lobes[1][1],.45)
        self.assertEqual((0.,1.),maple.HALF[-1])

    def test_forms(self):
        sizes = re.search(r'ScreenSizes\[\]=\{([^}]+)', HEADER)[1]
        self.assertEqual(list(map(float,sizes.split(","))),maple.SIZES)
        for name,h in maple.HABITS.items():
            meshes = [maple.model(name,i) for i in range(4)]
            row, = [line for line in HEADER.splitlines() if f'TEXT("{name}")' in line]
            self.assertIn(f'TEXT("{h.stage}")',row)
            self.assertIn("Decorative" if h.intent=="decorative" else "RequiresAuthority",row)
            points=np.concatenate([m.points for m in meshes])
            lo=np.floor(points.min(axis=0)-maple.PADDING).astype(int)
            hi=np.ceil(points.max(axis=0)+maple.PADDING).astype(int)
            radius=math.ceil(np.linalg.norm(points[:,:2],axis=1).max())
            self.assertEqual([int(v) for v in re.findall(r'-?\d+',row.split("FBox(")[1])[:7]],
                             [*lo,*hi,radius])
            self.assertTrue(np.isfinite(points).all())
            counts = [len(m.faces) for m in meshes]
            self.assertTrue(all(a>b for a,b in zip(counts,counts[1:])))
            for i,m in enumerate(meshes):
                self.assertEqual(vars(m),vars(maple.model(name,i)))
                self.assertLess(len(m.faces),(32000,8000,3000,800)[i])
                self.assertTrue(np.allclose(np.linalg.norm(m.normals,axis=1),1.))
                colors=np.asarray(m.colors)
                self.assertTrue(((colors>=0)&(colors<=1)).all())
                if name=="Windfall":
                    self.assertFalse(colors[:,3].any())
                idx=np.asarray(m.faces)
                self.assertEqual(set(idx.flatten()),set(range(len(m.points))))
                tags=(np.array(m.uv)[:,0]/2).astype(int)
                self.assertTrue(np.all(np.ptp(tags[idx],axis=1)==0))
                a,b,c=np.asarray(m.points)[idx].transpose(1,0,2)
                area=np.cross(b-a,c-a)
                self.assertGreater(np.linalg.norm(area,axis=1).min(),.001)
                physical=tags[idx[:,0]]==5
                if name=="Whip":
                    self.assertEqual(physical.sum(),336*(38,8,2,1)[i])
                elif name!="Windfall" and i==0:
                    self.assertGreaterEqual(physical.sum(),38*50)
                # UE clockwise. Compare to the authored central normal.
                normal=np.asarray(m.normals)[idx[:,0]]
                self.assertTrue(((normal*area).sum(axis=1)[physical]<0.).all())
                m.uv=[(0.,0.)]*len(m.points)  # unmasked rest-shape probe
                if name=="Whip":
                    m.points=[maple.mul(p,5.) for p in m.points]  # 2.5 cm per sample
            ratios,ious=[],[]
            for i in range(6):
                sets=[coverage(m,i*math.pi/6,0.) for m in meshes]
                for a,b in zip(sets,sets[1:]):
                    ratios.append(len(b)/len(a))
                    ious.append(len(a&b)/len(a|b))
            print(name,counts,"area ratio",round(min(ratios),3),round(max(ratios),3),
                  "min IoU",round(min(ious),3))
            self.assertGreater(min(ious),.50)
            self.assertGreater(min(ratios),.73)
            self.assertLess(max(ratios),1.25)


if __name__=="__main__":
    unittest.main(verbosity=2)
