from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
def source(n):return (R/n).read_text(encoding="utf8")
class TestForestSoilNative(unittest.TestCase):
 def test_exact_bound_order(self):
  s=source("StudioWorld.cpp")
  names=["HanamiHumanLandformsNative::Prepare(","HanamiForestSoilNative::Prepare(","HanamiBankCutbanksNative::Prepare(","HanamiGroundMicroGeometry::Apply(","ValidateAdaptiveCollision(Run,Plan,*Surface)","HanamiForestSoilNative::Validate("]
  self.assertEqual(sorted(s.index(n) for n in names),[s.index(n) for n in names])
  self.assertIn("if(ForestSoilTrial&&!WildwoodStudio::HanamiForestSoilNative::",s)
 def test_old_profile_and_new_manifest(self):
  s=source("StudioHanamiPreview02Native.cpp");self.assertIn("Outer-HST-r01",s);self.assertIn("Outer-HST-Soil-r01",s)
  self.assertIn('Seen.Contains(TEXT("studiohanamipreview02forestsoilmicrorelief"))!=ForestSoilNamed',s)
  self.assertIn("||ForestSoilNamed;",s)
  for p in ["StudioHanamiArtOpenSubstrateScope.h","StudioHanamiArtWater.h","StudioHanamiPreview02Native.h","StudioWildGrassNative.cpp"]:
   self.assertIn("Outer-HST-Soil-r01",source(p))
  q=source("StudioRiverDryNative.cpp")
  self.assertIn('HUMAN_FROZEN_FIELD_SOIL_POST_MACRO_PRE_CUTBANK_MICRO',q)
  self.assertIn('forest_soil_exact_terrain_receipt_mode',q)
  self.assertIn('strict_geometry_sha1',q)
 def test_physical_actual_authority(self):
  s=source("StudioHanamiForestSoilNative.cpp")
  self.assertIn("Above<1000",s);self.assertIn("Rms<.025",s)
  self.assertIn("A.HeightM!=B.HeightM",s);self.assertIn("A.NX!=B.NX",s)
  self.assertIn("Hit.GetComponent()!=&Surface",s);self.assertIn("Q.WaterM!=C.Water",s)
  self.assertIn("Positive>0&&Negative>0",s)
if __name__=="__main__":unittest.main()
