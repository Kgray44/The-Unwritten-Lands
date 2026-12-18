import math
import re
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
import Flora as art
import Crown


class OriginalArt(unittest.TestCase):
    def test_geometry(self):
        for name in art.NAMES:
            for level in range(len(art.lod_sizes(name))):
                m = art.model(name, level)
                self.assertLess(len(m.faces), 14000)
                self.assertEqual(len(m.points), len(m.colors))
                self.assertTrue(all(0<=v<=1 for rgba in m.colors for v in rgba), name)
                self.assertTrue(all(abs(math.hypot(*n)-1)<1e-7 for n in m.normals))
                self.assertLess(min(p[2] for p in m.points), 0)
                for face in m.faces:
                    a, b, c = [m.points[i] for i in face]
                    n = art.cross(art.add(b, art.mul(a, -1)), art.add(c, art.mul(a, -1)))
                    self.assertGreater(math.hypot(*n), 1e-6, name)

    def test_far_boughs(self):
        for name in art.TREES:
            if len(art.lod_sizes(name))<4:
                continue
            a,b=(art.model(name,k) for k in (2,3))
            self.assertLess(len(b.faces),.45*len(a.faces))
            # Same leaf endpoints, in the same order, with identical bend.
            def tips(m):
                return [(p,c[3]) for p,c,(u,v) in zip(m.points,m.colors,m.uv) if u>5.5 and v==1.]
            self.assertTrue(tips(a))
            self.assertEqual(tips(a),tips(b))
            for ratio, overlap in Crown.compare(name):
                self.assertLess(abs(ratio-1.),.05,name)
                self.assertGreater(overlap,.86,name)

    def test_leaf_winding(self):
        for coarse in (False,True):
            for roll in (-1.15,0.,1.15):
                m=art.Mesh()
                m.leaf(art.ZERO,(50.,0.,20.),0.,18.,12.,art.LEAF,.8,8,coarse,roll=roll)
                for face in m.faces:
                    a,b,c=(m.points[i] for i in face)
                    n=art.cross(art.add(b,art.mul(a,-1)),art.add(c,art.mul(a,-1)))
                    normal=[sum(m.normals[i][j] for i in face) for j in range(3)]
                    self.assertLess(sum(x*y for x,y in zip(n,normal)),0.)

    def test_native_slot_names(self):
        source = Path(__file__).resolve().parents[2]/"Source"/"UnwrittenLands"/"Landscape"
        table = (source/"LivingLandscape.cpp").read_text().split("Names[]={")[1].split("};")[0]
        names = re.findall(r'TEXT\("([A-Za-z]+)"\)', table)
        self.assertEqual(len(names),len(set(names)))
        self.assertEqual(set(names[1:]),set(art.NAMES))
        self.assertEqual(set(art.NAMES),set(art.SEED))
        self.assertEqual(len(set(art.SEED.values())),len(art.NAMES))
        self.assertEqual(names[1:5],list(art.TREES))
        enum = (source/"Mosaic.h").read_text().split("enum class Herb {")[1].split("Count")[0]
        herbs = [h.strip() for h in enum.split(",") if h.strip()]
        self.assertEqual(herbs,names[5:5+len(herbs)])

    def test_repeatable(self):
        for name in art.NAMES:
            a, b = art.model(name, 0), art.model(name, 0)
            self.assertEqual(vars(a), vars(b))

    def test_contact_and_opening(self):
        for name in art.TREES:
            m = art.model(name, 0)
            self.assertGreater(max(z for x,y,z in m.points), 640)
            for z in (24,93,209,362):
                ring = [(x,y) for x,y,h in m.points if abs(h-z)<2 and math.hypot(x-4,y+2)<24]
                self.assertGreaterEqual(len(ring), 8)
        m = art.model("Arch", 0)
        for face in m.faces:
            p = [m.points[i] for i in face]
            if min(v[1] for v in p)<150 and max(v[1] for v in p)>-150:
                self.assertGreater(min(v[2] for v in p), 500)


if __name__=="__main__":
    unittest.main()
