"""Offline geometry checks. No Unreal render or authoring required."""
from pathlib import Path
import math
import sys
import unittest

sys.path.append(str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
import Bloom
import Flora
import Crown


class Meadow(unittest.TestCase):
    def test_petals(self):
        # Compare projected petal area at half-centimetre spacing. Assess
        # the small flower heads separately from the common stems.
        for name in Bloom.SLOTS:
            levels=[Bloom.model(name,k) for k in range(3)]
            for mesh in levels:
                mesh.points=[Flora.mul(p,25.) for p in mesh.points]
                mesh.faces=[f for f in mesh.faces if mesh.uv[f[0]]==Bloom.petal_uv(0.,0.)]
            for pitch in (-.45,0.,.45):
                for i in range(12):
                    a,b,c=[Crown.coverage(m,i*math.tau/12,pitch) for m in levels]
                    for other in (b,c):
                        self.assertLess(abs(len(other)/len(a)-1.),.1)
                        self.assertGreater(len(a&other)/len(a|other),.59)

    def test_levels(self):
        for flower,slot in Bloom.SLOTS.items():
            original=Flora.model(slot,0)
            roots=None
            counts=[]
            for level in range(len(Bloom.LEVELS)):
                shape=Bloom.model(flower,level)
                self.assertEqual(shape.points,Bloom.model(flower,level).points)
                self.assertTrue(all(0<=v<=1 for c in shape.colors for v in c))
                self.assertLess(min(p[2] for p in shape.points),-5.)
                self.assertLess(max(p[2] for p in shape.points),125.)
                self.assertLess(max(math.hypot(*p[:2]) for p in shape.points),53.)
                for i,j,k in shape.faces:
                    a,b,c=[shape.points[q] for q in (i,j,k)]
                    cross=Flora.cross(Flora.add(b,Flora.mul(a,-1)),Flora.add(c,Flora.mul(a,-1)))
                    self.assertGreater(math.hypot(*cross),1.e-5)
                    if shape.uv[i]==Bloom.petal_uv(0.,0.):
                        self.assertLess(sum(x*y for x,y in zip(shape.normals[i],cross)),0.)
                        for q in (i,j,k):
                            u,v=shape.uv[q]
                            self.assertGreater(.5-u,.06)
                            self.assertLess(abs(12*v-2.1*(.5-u)-5.),.34)
                        (u,v),(x,y),(r,s)=(shape.uv[q] for q in (i,j,k))
                        self.assertGreater(abs((x-u)*(s-v)-(y-v)*(r-u)),1.e-6)
                joints=[(p,c) for p,c,q in zip(shape.points,shape.colors,shape.uv) if q==Bloom.petal_uv(0.,0.)]
                self.assertEqual(len(joints),60 if flower=="Rosebay" else 42)
                if roots is not None:
                    self.assertEqual(roots,joints)
                roots=joints
                counts.append(len(shape.faces))
            self.assertLess(counts[0],2*len(original.faces))
            self.assertLess(counts[1],.8*counts[0])
            self.assertLess(counts[2],.74*len(original.faces))


if __name__=="__main__":
    unittest.main()
