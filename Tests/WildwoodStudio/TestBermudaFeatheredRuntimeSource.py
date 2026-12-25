import unittest
from pathlib import Path
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class FeatheredScope(unittest.TestCase):
 def test_off_by_default_and_distinct_native(self):
  q=(S/"StudioBermudaTrialNative.cpp").read_text()
  self.assertIn("if(FeatheredBeds&&!OrganicBeds)return false",q)
  self.assertIn("WayfinderTest-Studio-Coverage-Bermuda-Micro-Organic-Feathered-",q)
  self.assertIn("SM_BermudaFeatheredRootUV_CPU_%02u",q)
  self.assertIn("original_micro_proved=4",q)
  self.assertIn("ReadNativeAlternativeBuffer(*Art,Part,Vertices,MaxUV,MaxBottom)",q)
  self.assertIn("SealCount=0",(S/"BermudaFeatheredSources.h").read_text())
 def test_independent_scope_union(self):
  for path in ("StudioRoute.h","StudioGroundNative.cpp","StudioShrubOpticalNative.cpp","StudioSSSTrial.h"):
   self.assertIn('TEXT("StudioBermudaFeatheredBeds")',(S/path).read_text())
  self.assertIn('TEXT("WildwoodStudioWaterPixelFootprintTrial")',(S/"StudioSSSTrial.h").read_text())
  for flag in ("StudioBermudaFeatheredBeds","WildwoodStudioWaterPixelFootprintTrial"):
   self.assertNotIn('TEXT("'+flag+'")',(S/"StudioReviewedPreviewNative.cpp").read_text())
 def test_exact_root_runtime_and_budget(self):
  q=(S/"StudioBermudaTrialNative.cpp").read_text();s=(S/"BermudaFeatheredBeds.h").read_text()
  for t in ("ActualRoots.Clears(Points)","ActualRootPoints!=2*Used.Roots","actual_instance_transform=1","actual_bottom_rays=%u","ActivePart(V).Roots"):
   self.assertIn(t,q)
  for t in ("Parts=12","RootIndex Roots","BermudaFeatheredBeds::ValidPart","{M::TileUnits,M::TileTriangles,M::TileRoots}","M::FitAtChecked","8u+unsigned(Key%4u)"):
   self.assertIn(t,s)
if __name__=="__main__":unittest.main()
