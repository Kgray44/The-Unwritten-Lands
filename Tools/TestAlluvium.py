import unittest
import math

from Alluvium import sorted_bed, CONTROLS
from Loam import loam
from Riverbed import riverbed
from StrandSand import transform
from WildFloor import FLOOR


class AlluvialLayer(unittest.TestCase):
    def test_loam_scope(self):
        original=sorted_bed(riverbed(transform(FLOOR)))
        candidate=loam(original)
        self.assertEqual(candidate.count("LoamRelief"),1)
        for token in ("for (","field[i] =","uint3 bits","damp =","float shingle ="):
            self.assertEqual(candidate.count(token),original.count(token))
        self.assertIn("lerp(slope,loamSlope,turf*saturate(LoamRelief))",candidate)
        for edited in ("",candidate,original+original,original.replace("turf *= 1.-gravel;","")):
            with self.assertRaises(ValueError):
                loam(edited)

    def test_tilted_normal(self):
        # Compare the incremental normal with a finite difference of the
        # complete height profile, including near triangle corners.
        corners=((0.,0.,.26,-.7,.4),(1.,0.,-.41,.5,.7),(.5,math.sqrt(.75),.1,.3,-.9))
        def sample(u,v):
            rows=[]
            for a,b,h,gx,gy in corners:
                x,y=u-a,v-b
                w=max(0.,.75-x*x-y*y)
                rows.append((x,y,h,gx,gy,w,x*gx+y*gy))
            inv=1./sum(r[5]**3 for r in rows)
            z,t=(sum(r[5]**3*r[i] for r in rows)*inv for i in (2,6))
            g=[0.,0.]
            for x,y,h,gx,gy,w,tilt in rows:
                rise=-6.*inv*w*w*(h-z)
                delta=.86*(-6.*inv*w*w*(tilt-t))-.62*rise
                for k,(offset,grad) in enumerate(((x,gx),(y,gy))):
                    g[k]+=offset*(rise+delta)+.86*grad*w**3*inv
            return .38*z+.86*t,g
        for u,v in ((0.,0.),(.37,.15),(.5,.29),(.01,.005),(.85,.2)):
            _,gradient=sample(u,v)
            for i,(dx,dy) in enumerate(((1.e-6,0.),(0.,1.e-6))):
                expected=(sample(u+dx,v+dy)[0]-sample(u-dx,v-dy)[0])/2.e-6
                self.assertAlmostEqual(expected,gradient[i],places=7)

    def test_sediment_only(self):
        original=riverbed(transform(FLOOR))
        candidate=sorted_bed(original)
        self.assertEqual(candidate.count("for ("),original.count("for ("))
        self.assertEqual(candidate.count("float mask = loose"),1)
        self.assertIn("shingle,gravel",candidate)
        for name in CONTROLS:
            self.assertEqual(candidate.count(name),1)
        for edited in ("",candidate,original+original):
            with self.assertRaises(ValueError):
                sorted_bed(edited)
