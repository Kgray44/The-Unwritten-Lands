import unittest
import math

from Alluvium import sorted_bed, CONTROLS
from Loam import loam
from Riverbed import riverbed
from StrandSand import transform
from StreamDeposits import deposits
from WildFloor import FLOOR


class AlluvialLayer(unittest.TestCase):
    def test_stream_deposits(self):
        original=loam(sorted_bed(riverbed(transform(FLOOR))))
        candidate=deposits(original)
        self.assertEqual(candidate.count("saturate(SedimentVariety)"),1)
        self.assertEqual(candidate.count("dot(tilt,normWeight)"),1)
        for token in ("for (","uint3 bits","ddx(","ddy(","texture","sincos("):
            self.assertEqual(original.count(token),candidate.count(token))
        self.assertEqual(original.split("float gravel = ")[1].split("{")[0],
                         candidate.split("float gravel = ")[1].split("{")[0])
        self.assertEqual(original[original.index("    turf *= 1.-gravel;"):original.index("        float2 halfSize")],
                         candidate[candidate.index("    turf *= 1.-gravel;"):candidate.index("        float2 halfSize")])
        self.assertEqual(original[original.index("        float shape ="):],
                         candidate[candidate.index("        float shape ="):].replace(".14+.23*variety*j",".14"))
        # Include the outer contact shade radius at maximum jitter.
        self.assertIn("float2(.087+.068*h.x,.052+.060*h.y)",candidate)
        self.assertLess(.27+math.sqrt(2.12)*max(.087+.068,.052+.060),.5)
        self.assertIn("slope = lerp(slope,bedNormal,gravel*variety);",candidate)
        self.assertIn("bedTilt.x = visible*weightedTilt",candidate)
        self.assertIn("bedTilt.y = visible*weightedTilt",candidate)
        for bad in (candidate,original+original,original.replace("float bar","float fan"),FLOOR):
            with self.assertRaises(ValueError):
                deposits(bad)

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
