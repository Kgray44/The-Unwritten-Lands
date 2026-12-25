import ast,hashlib,itertools,math,os,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'Tools'))
from StudioInlandWaterV2 import *
from StudioInlandWater import witness as v1_witness
class WaterOpticsV2(unittest.TestCase):
    def test_unorm_neutral_and_real_other_component(self):
        for rg in itertools.product((127/255,128/255),repeat=2):
            self.assertEqual(decoded_flow(rg),(0.,0.))
        self.assertEqual(decoded_flow((.5,.5)),(0.,0.))
        for x in (126/255,129/255):
            self.assertNotEqual(decoded_flow((x,128/255))[0],0.)
            self.assertEqual(decoded_flow((x,128/255))[1],0.)
        self.assertEqual(decoded_flow((.75,.25)),(1.,-1.))
    def test_calm_zero_and_breeze_resolved_larger_with_filter(self):
        for f in (.001,.02,.05,.1,.2,.5,2.):
            a=witness((0,0),37.9,footprint=f)
            self.assertEqual(a['slope'],(0.,0.));self.assertEqual(a['maximum_wave_amplitude_m'],0.)
            self.assertAlmostEqual(a['roughness'],.115);self.assertEqual(a['unresolved_variance'],0.)
        w=(3,1);b=witness(w,37.9,footprint=.1)
        self.assertGreater(b['maximum_wave_amplitude_m'],.006);self.assertLess(b['maximum_wave_amplitude_m'],.012)
        self.assertGreater(b['resolved_rms'],.025);self.assertGreater(b['roughness'],.18)
        self.assertGreater(b['roughness'],v1_witness(w,37.9,footprint=.1)['roughness'])
        prev=None
        for f in (.001,.02,.05,.1,.2,.5,2.):
            q=witness(w,37.9,footprint=f)
            if prev:
                self.assertGreaterEqual(q['roughness'],prev['roughness']);self.assertLessEqual(q['resolved_rms'],prev['resolved_rms']+1e-12)
            total=q['unresolved_variance']+q['resolved_rms']**2
            self.assertAlmostEqual(total,.5*smoothstep(.25,4.5,math.hypot(*w))**2*sum(x*x for x in SLOPES))
            prev=q
        self.assertEqual(prev['slope'],(0.,0.));self.assertEqual(prev['transport'],0.);self.assertEqual(prev['foam'],0.)
    def test_finite_bounded_time_wind_and_direction(self):
        for wind in ((0,0),(3,1),(-3,-1),(6,2),(30,0)):
            for t in (0.,.25,37.9,1000.):
                q=witness(wind,t,p=(12.5,-7.),footprint=.075)
                self.assertTrue(all(math.isfinite(x) for x in q['slope']))
                self.assertLessEqual(q['maximum_wave_amplitude_m'],.012)
                self.assertLessEqual(q['roughness'],.27)
                self.assertEqual(q['transport'],0.)
        self.assertNotEqual(witness((3,1),1.)['slope'],witness((3,1),1.25)['slope'])
    def test_actual_original_binary_exact_three_shader_edits(self):
        source=os.environ.get('STUDIO_WATER_V2_ORIGINAL')
        if not source:self.skipTest('Actual hydrated original binary not explicitly supplied')
        p=Path(source);before=hashlib.sha256(p.read_bytes()).hexdigest();old=extract_surface(p);new=patch(old)
        self.assertEqual(hashlib.sha256(new.encode()).hexdigest(),'1a411bceff53642b71b906184fb787b6d9089ba1f6ced81acbf6cb10d9fae953')
        self.assertEqual(before,ORIGINAL_ASSET_SHA);self.assertEqual(hashlib.sha256(p.read_bytes()).hexdigest(),before)
        self.assertLess(new.index('float studioNeutral'),new.index('flow+=wadeDelta'))
        self.assertIn('slope+=wadeSlope*Relief;',new);self.assertIn('foam=saturate(foam+wadeFoam*WakeGain);',new)
        self.assertIn('float rain = saturate(RainIntensity);',new);self.assertIn('studioAlpha*studioAlpha+studioUnresolvedVariance',new)
        # Exact reconstruction of all unchanged original code around the
        # three intended changes, including real contacts, volume interface.
        flow_start=new.index('// Native UNorm8');flow_end=new.index('float2 wadeDelta',flow_start)
        reverted=new[:flow_start]+'float2 flow = (VertexData.rg-.5)*4.*wetScale;\n'+new[flow_end:]
        start=reverted.index('\n// No transport foam');end=start+len('\n// No transport foam in the unsolved neutral film; later actual rain/contact disturbances remain.\nfoam *= smoothstep(.025,.25,speed);\n'+CAPILLARY_GRAVITY)
        reverted=reverted[:start]+reverted[end:]
        start=reverted.index('// UE perceptual roughness');end=reverted.index('SurfaceOpacity',start)
        reverted=reverted[:start]+'SurfaceRough=saturate(baseRough+.34*foam+.061*rain-.093*sparkle);\n'+reverted[end:]
        self.assertEqual(reverted,old)
        with self.assertRaises(ValueError):patch(old+'x')
    def test_new_package_and_private_selector_preserve_v1(self):
        self.assertNotEqual(DERIVATIVE_PACKAGE,ORIGINAL_PACKAGE)
        r=ROOT/'Source/UnwrittenLands';world=(r/'WildwoodStudio/StudioWorld.cpp').read_text();island=(r/'Island.cpp').read_text();route=(r/'WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('int(WaterOpticsV1Trial)+int(WaterOpticsV2Trial)+int(WaterOpticsV3Trial)+int(WaterLocalAirTrial)>1',world)
        self.assertIn('WaterWeatherWitness::FixedWind(GetWorld(),HasAuthority()).IsSet()',world)
        self.assertIn('M_WildwoodStudioInlandWaterV2.M_WildwoodStudioInlandWaterV2',world)
        self.assertIn('M_WildwoodStudioInlandWater.M_WildwoodStudioInlandWater',world)
        self.assertIn('WildwoodStudioWaterOpticsV2Trial',island);self.assertIn('WildwoodStudioWaterOpticsV2Trial',route)
        native=(ROOT/'Content/Python/StudioInlandWaterV2Native.py').read_text();ast.parse(native)
        self.assertIn('from StudioInlandWaterV2 import',native);self.assertIn('StudioInlandWaterOpticsV2',native)
        self.assertIn('graph_differences',native);self.assertIn('assert not file(DERIVATIVE_PACKAGE).exists()',native)
if __name__=='__main__':unittest.main()
