import unittest
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from TrunkSection import inspect

def box(x,y,r):
    verts=[(x-r,y-r,0),(x+r,y-r,0),(x+r,y+r,0),(x-r,y+r,0),(x-r,y-r,200),(x+r,y-r,200),(x+r,y+r,200),(x-r,y+r,200)]
    tris=[]
    for i in range(4):
        j=(i+1)%4;tris += [(i,j,j+4),(i,j+4,i+4)]
    return verts,tris

class SectionTests(unittest.TestCase):
    def test_closed_cross_section(self):
        v,t=box(0,0,15);r=inspect(v,t,[50,100,150]);self.assertEqual([p['state'] for p in r],['CLOSED_ROOT_CONTOUR']*3)
        self.assertGreaterEqual(r[0]['radius_min_cm'],15)
        self.assertLess(r[0]['radius_max_cm'],22)
    def test_unrelated_geometry_does_not_expand_trunk(self):
        v,t=box(0,0,15);other,tri=box(100,100,30);t += [tuple(i+8 for i in row) for row in tri];v+=other
        r=inspect(v,t,[100])[0];self.assertEqual(r['closed_components'],2);self.assertLess(r['radius_max_cm'],22)
    def test_reject_overlapping_rings(self):
        v,t=box(0,0,15);other,tri=box(0,0,7);t += [tuple(i+8 for i in row) for row in tri];v+=other
        self.assertEqual(inspect(v,t,[100])[0]['state'],'UNVERIFIED')
    def test_reject_open_trunk(self):
        v,t=box(0,0,15);self.assertEqual(inspect(v,t[:-1],[100])[0]['state'],'UNVERIFIED')
    def test_reject_missed_origin(self):
        v,t=box(50,50,15);self.assertEqual(inspect(v,t,[100])[0]['state'],'UNVERIFIED')

if __name__=='__main__':unittest.main()
