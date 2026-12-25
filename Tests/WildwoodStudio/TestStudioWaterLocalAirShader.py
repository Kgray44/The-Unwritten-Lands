import unittest,sys,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools'))
from StudioInlandWaterLocalAir import energy_weights,patch,REQUIRED_CUSTOM_INPUTS
from StudioInlandWaterV3 import SLOPES, patch as v3
from StudioInlandWaterV2 import extract_surface
class LocalAirShader(unittest.TestCase):
    def test_response(self):
        d,a=energy_weights((3.,1.),(3.,1.));e,b=energy_weights((3.,1.),(1.,3.))
        self.assertEqual(d,e);self.assertAlmostEqual(sum(x*x for x in a),sum(x*x for x in b),places=14)
        self.assertNotEqual(a,b)
        self.assertEqual(energy_weights((3.,1.),(0.,0.))[1],[0.]*12)
        self.assertEqual(energy_weights((3.,1.),(0.,0.),False)[1],a)
        self.assertGreater(sum(x*x for x in energy_weights((3.,1.),(5.,1.))[1]),sum(x*x for x in a))
    def test_exact_source(self):
        actual=Path(r'D:\UnwrittenLands\WildwoodStudioRuntime\4c4c6c07dada\Project\Content\UnwrittenLands\Environment\M_RiverOutlet.uasset')
        code=extract_surface(actual);old=v3(code);new=patch(code)
        self.assertNotEqual(old,new)
        for x in REQUIRED_CUSTOM_INPUTS:self.assertIn(x,new)
        self.assertIn('studioLocalValid?exp(studioBias):1.',new)
        self.assertIn('studioA.a<.999||studioB.a<.999',new)
        self.assertIn('float studioPhase=studioK*dot(p,studioDir)-studioOmega*t;',new)
        self.assertIn('foam *= smoothstep(.025,.25,speed);',new)
if __name__=='__main__':unittest.main()
