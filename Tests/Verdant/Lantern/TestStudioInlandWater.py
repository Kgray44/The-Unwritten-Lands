import math,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[3]/'Tools'))
from StudioInlandWater import witness,patch,CAPILLARY
class TestInlandWater(unittest.TestCase):
    def test_true_calm_and_low_wind(self):
        for speed in (0.,.1,.2):
            g=witness((speed,0.),25.)
            self.assertEqual(g['slope'],(0.,0.));self.assertEqual(g['roughness'],.115);self.assertEqual(g['foam'],0.);self.assertEqual(g['transport'],0.)
    def test_breeze_is_real_bounded_motion(self):
        a=witness((4.,0.),.2);b=witness((4.,0.),.8)
        self.assertNotEqual(a['slope'],b['slope']);self.assertLessEqual(math.hypot(*a['slope']),.105);self.assertLess(a['maximum_wave_amplitude_m'],.003)
    def test_rotation(self):
        a=witness((5.,0.),.45);b=witness((0.,5.),.45)
        self.assertAlmostEqual(a['slope'][0],b['slope'][1],12);self.assertAlmostEqual(a['slope'][1],-b['slope'][0],12)
    def test_distance_filter_preserves_unresolved_energy(self):
        near=witness((5.,0.),1.,footprint=.001);far=witness((5.,0.),1.,footprint=.2)
        self.assertEqual(far['slope'],(0.,0.));self.assertGreater(far['roughness'],near['roughness']);self.assertLess(far['roughness'],.14);self.assertGreater(far['unresolved_variance'],0.)
    def test_shader_source_bound(self):
        with self.assertRaises(ValueError):patch('fake')
        self.assertIn('sigma/rho',CAPILLARY);self.assertNotIn('flow=',CAPILLARY);self.assertNotIn('foam',CAPILLARY)
    def test_actual_binary_source_if_supplied(self):
        # Optional read-only real asset test, never reconstruct a missing asset.
        import os,hashlib
        inp=os.getenv('STUDIO_INLAND_WATER_ORIGINAL')
        if not inp:self.skipTest('private real original not supplied')
        from StudioInlandWater import ORIGINAL_ASSET_SHA
        raw=Path(inp).read_bytes();self.assertEqual(hashlib.sha256(raw).hexdigest(),ORIGINAL_ASSET_SHA)
        start=raw.index(b'float2 p =');end=raw.index(b'\x00',start);code=raw[start:end].decode('ascii');result=patch(code)
        for token in ('float2 flow = (VertexData.rg-.5)*4.*wetScale;', 'SurfaceOpacity = saturate(.10+.13*water+foam*.71+.31*sparkle);','StormSpecular = DrySpecular*(1.-saturate(RainScatter)*rain);','float tidalMix=step(.00001,RiverJet.b)'):
            self.assertIn(token,result)
        self.assertIn('foam *= smoothstep(.025,.25,speed)',result)
if __name__=='__main__':unittest.main()
