import math
import unittest
from FieldInstrument import build


class FieldInstrumentTests(unittest.TestCase):
    def test_mesh_buffers(self):
        self.check_instrument(False)
        self.check_instrument(True)

    def check_instrument(self, observation):
        counts = []
        for lod in (0,1):
            points,colors,normals,faces,uv = build(lod,observation)
            counts.append(len(faces))
            self.assertEqual(len(points),len(normals))
            self.assertEqual(len(points),len(colors))
            self.assertEqual(len(points),len(uv))
            self.assertTrue(all(0<=v<=1 for color in colors for v in color))
            self.assertTrue(all(math.isclose(sum(k*k for k in n),1.) for n in normals))
            for axis,limit in enumerate((12.,16.,10.)):
                coords = [p[axis] for p in points]
                self.assertLess(max(coords)-min(coords),limit)
            occupied = set()
            for i,j,k in faces:
                self.assertTrue(0<=min(i,j,k)<=max(i,j,k)<len(points))
                a,b,c = (points[n] for n in (i,j,k))
                triangle = tuple(sorted((a,b,c)))
                self.assertNotIn(triangle,occupied)
                occupied.add(triangle)
                x,y,z = (v-w for v,w in zip(b,a))
                u,v,w = (q-r for q,r in zip(c,a))
                cross = (y*w-z*v,z*u-x*w,x*v-y*u)
                # Unreal's clockwise winding faces away from the RH cross.
                self.assertLess(sum(cross[axis]*normals[n][axis] for n in (i,j,k)
                                    for axis in range(3)),0.)
        self.assertLess(counts[0],20000)
        self.assertLess(counts[1],counts[0]/2)


if __name__=="__main__":
    unittest.main()
