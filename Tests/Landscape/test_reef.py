import math
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/"Tools"/"Landscape"))
import Flora


def prisms(name):
    text = (ROOT/"Source"/"UnwrittenLands"/"Landscape"/"ReefClearance.h").read_text()
    rows = text.split(name+"Prisms{{")[1].split("}};")[0]
    return [list(map(int, row.split(","))) for row in re.findall(r"\{([0-9,-]+)\}", rows)]


class Aperture(unittest.TestCase):
    def test_bedding_winding(self):
        for name,lod in (("Arch",0),("Stack",0),("Shale",0),("Shale",1),("Scarp",0),("Scarp",1)):
            mesh=Flora.model(name,lod)
            for face in mesh.faces:
                a,b,c=(mesh.points[i] for i in face)
                cross=Flora.cross(Flora.add(b,Flora.mul(a,-1)),Flora.add(c,Flora.mul(a,-1)))
                normal=[sum(mesh.normals[i][j] for i in face) for j in range(3)]
                self.assertLess(sum(x*y for x,y in zip(cross,normal)),0.,(name,lod,face))

    def test_scarp_footprint(self):
        for lod in (0,1):
            m=Flora.model("Scarp",lod)
            self.assertTrue(all(abs(x)<161. and abs(y)<96. and -26.<z<15. for x,y,z in m.points))
            self.assertTrue(all(c[3]==0. for c in m.colors))
            self.assertGreater(max(z for x,y,z in m.points),7.)

    def test_swept_prisms(self):
        for name in ("Arch", "Stack"):
            m = Flora.model(name, 0)
            proxies = prisms(name)
            self.assertEqual(len(proxies), 7 if name=="Arch" else 2)
            # Each primary pier consists of 34 independently fractured beds
            # with 4 rings of 11 vertices and two caps. All triangles in every
            # crossed Z band must fit one convex horizontal clipping polygon.
            for face in m.faces:
                part = face[0]//(34*46)
                self.assertTrue(all(i//(34*46)==part for i in face))
                pts = [tuple(v/10 for v in m.points[i]) for i in face]
                lo, hi = min(p[2] for p in pts), max(p[2] for p in pts)
                hulls = proxies[3*part:3*part+3] if name=="Arch" else [proxies[part]]
                self.assertGreaterEqual(lo, hulls[0][-2])
                self.assertLessEqual(hi, hulls[-1][-1])
                for h in hulls:
                    if lo>h[-1] or hi<h[-2]:
                        continue
                    for x,y,z in pts:
                        for i,v in enumerate([x,y,x+y,x-y]):
                            self.assertTrue(h[2*i]<=v<=h[2*i+1], (name, part, v, h))

    def test_opening(self):
        for p in prisms("Arch"):
            if p[-2]<64:
                self.assertTrue(p[3]<=-22 or p[2]>=22)


if __name__=="__main__":
    unittest.main()
