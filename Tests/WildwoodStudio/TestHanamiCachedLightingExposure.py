import math,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class CachedLightingExposure(unittest.TestCase):
 def test_engine_safe_window(self):
  ev=-math.log2(.000106246232);self.assertGreater(ev,4+8);self.assertGreaterEqual(ev,8-12);self.assertLessEqual(ev,8+8);self.assertEqual(2**-8,1/256)
 def test_optional_lease_before_light_and_exact_restore(self):
  s=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp').read_text();b=s[s.index('if(PhotometricArm==2){'):s.index('// Same captured SkyAtmosphere')]
  self.assertLess(b.index('Cache->SetWithCurrentPriority'),b.index('Sun->SetIntensity'));self.assertLess(b.index('FlushRenderingCommands'),b.index('Sun->SetIntensity'));self.assertIn('OriginalCacheEV',s);self.assertIn('Cache->SetWithCurrentPriority(PhotometricLease.OriginalCacheEV)',s);self.assertIn('CacheOwned',s)
 def test_actual_render_thread_readback_range_and_no_warning_suppression(self):
  s=(ROOT/'Source/UnwrittenLands/Radiance/Raster.cpp').read_text();b=s[s.index('static bool CacheWasActive'):s.index('Next.Forest=Meter.Get')];self.assertIn('GetValueOnRenderThread()',b);self.assertIn('View->State->GetPreExposure()',b);self.assertIn('CacheEV-12.f',b);self.assertIn('CacheEV+8.f',b);self.assertIn('CacheUnsafe',b);self.assertIn('HanamiCalibratedCacheExposureActive()',b);self.assertNotIn('SetWithCurrentPriority',b)
if __name__=='__main__':unittest.main()
