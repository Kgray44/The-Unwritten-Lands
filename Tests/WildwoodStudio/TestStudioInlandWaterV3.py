import hashlib,math,os,sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools'))
from StudioInlandWaterV3 import *
import StudioInlandWaterV2 as V2
from StudioInlandWaterV3Review import held_reference,rejection_gate
class Water(unittest.TestCase):
    def test_exact_actual_patch_and_calm(self):
        path=os.environ.get('STUDIO_WATER_V2_ORIGINAL')
        if not path:self.skipTest('actual private original unavailable')
        c=extract_surface(path);new=patch(c);old=V2.patch(c)
        self.assertEqual(hashlib.sha256(c.encode()).hexdigest(),ORIGINAL_CODE_SHA)
        self.assertEqual(hashlib.sha256(new.encode()).hexdigest(),'e8c8a344a2d9c8d62f2b578daf9eb86871e5e08cd58532cd0322c79980f63cdd')
        self.assertEqual(new.replace(BLOCK,V2_BLOCK),old)
        for wind in ((0,0),(.1,.1),(.24,0)):
            x=witness(wind,100,(12,-43),.1)
            self.assertEqual(x['slope'],(0.,0.));self.assertEqual(x['roughness'],.115)
            self.assertEqual(x['transport'],0.);self.assertEqual(x['foam'],0.)
    def test_spectral_energy(self):
        self.assertEqual(len(WAVELENGTHS),12)
        self.assertAlmostEqual(sum(a*a for a in SLOPES),sum(a*a for a in V2_SLOPES),places=13)
        self.assertTrue(max(ANGLES)>1 and min(ANGLES)<-1)
        for footprint in (.001,.10,.20,.5):
            rows=[witness((3,1),i*.19,(i*.83,math.sin(i*.3)*9.3),footprint) for i in range(240)]
            var=sum(x['resolved_rms']**2+x['unresolved_variance'] for x in rows)/len(rows)
            old=V2.witness((3,1),0,footprint=footprint);ref=old['resolved_rms']**2+old['unresolved_variance']
            self.assertTrue(.9<=var/ref<=1.12)
            self.assertTrue(all(abs(x['optical_height_m'])<=x['maximum_wave_amplitude_m']<.03 for x in rows))
            self.assertLess(abs(sum(x['roughness'] for x in rows)/len(rows)-old['roughness']),.005)
    def test_packets_continuity_and_gradient(self):
        for wave in range(12):
            for x,y in ((-2.,.5),(0.,0.),(1.,-3.)):
                a=packet(wave,x-1e-7,y,.9,.5);b=packet(wave,x+1e-7,y,.9,.5)
                for k in ('C','S','CX','CY','SX','SY'):self.assertLess(abs(a[k]-b[k]),1e-5)
                self.assertAlmostEqual(a['weight_energy'],1)
        for p in ((1.2,-5.1),(-24,31),(100,105)):
            q=witness((3,1),2.3,p,0)
            for j in range(2):
                e=1e-6;plus=list(p);minus=list(p);plus[j]+=e;minus[j]-=e
                num=(witness((3,1),2.3,plus,0)['optical_height_m']-witness((3,1),2.3,minus,0)['optical_height_m'])/(2*e)
                self.assertAlmostEqual(num,q['slope'][j],places=6)
    def test_no_hash_seam_or_flow(self):
        self.assertIn('studioGroup=(9.80665+3.*.000072*studioK*studioK)',BLOCK)
        self.assertIn('studioGradC',BLOCK);self.assertIn('studioGradS',BLOCK)
        self.assertNotIn('WorldPositionOffset',BLOCK)
        self.assertNotIn('foam+=',BLOCK)
        r=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('WildwoodStudioWaterOpticsV3Trial',r)
        w=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        self.assertIn('int(WaterOpticsV1Trial)+int(WaterOpticsV2Trial)+int(WaterOpticsV3Trial)+int(WaterLocalAirTrial)>1',w)
    def test_held_actual_rejection(self):
        path=os.environ.get('STUDIO_WATER_V2_ROI')
        if not path:self.skipTest('actual held V2 ROI unavailable')
        held=held_reference(path)
        # Negative self-test with actual measured V2 as candidate: must reject
        # ruler straight banding; no fabricated V3 result or positive claim.
        c={'close_metrics':{'BankGround_upperleft_reflections':{'V3':held['close_metrics']['BankGround_upperleft_reflections']['V2']}},
           'wide_metrics':{'all_water':{'V3':held['wide_metrics']['all_water']['V2']}}}
        out=rejection_gate(held,c);self.assertTrue(out['rejected']);self.assertFalse(out['visual_acceptance']);self.assertFalse(out['temporal_acceptance'])
        self.assertIn('close periodic bands still excessive',out['reasons'])
if __name__=='__main__':unittest.main()
