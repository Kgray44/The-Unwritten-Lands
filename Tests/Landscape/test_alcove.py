from collections import Counter
import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
from Alcove import formation
from Flora import add, cross, mul


class RockStudy(unittest.TestCase):
    def test_shelf(self):
        for depth in (450,550):
            m,split=formation(depth)
            self.assertEqual(vars(m),vars(formation(depth)[0]))
            edges=Counter()
            for i,face in enumerate(m.faces):
                a,b,c=(m.points[v] for v in face)
                self.assertGreater(math.hypot(*cross(add(b,mul(a,-1)),add(c,mul(a,-1)))),.01)
                for j,v in enumerate(face):
                    edges[v,face[(j+1)%3]]+=1
                if i<split:
                    self.assertTrue(all(-depth<=x<=180 and abs(y)<=280 and 310<=z<=390 for x,y,z in (a,b,c)))
                else:
                    self.assertTrue(all(abs(x)<=80 and 180<=abs(y)<=280 for x,y,z in (a,b,c)))
                    self.assertTrue(a[1]*b[1]>0 and a[1]*c[1]>0)
            self.assertTrue(all(n==1 and edges[b,a]==1 for (a,b),n in edges.items()))
            pillars={v for f in m.faces[split:] for v in f}
            for side in (-1,1):
                heights=[m.points[v][2] for v in pillars if side*m.points[v][1]>0]
                self.assertLess(min(heights),-71)
                self.assertGreater(max(heights),350)
        with self.assertRaises(ValueError):
            formation(720)
