import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def test_opt_in_append_only(self):
    h=(ROOT/"ForestArt.h").read_text()
    self.assertIn("bool MossColonies=false",h);self.assertIn("MossColonyTileBudget=24",h)
    self.assertLess(h.index("plan.Items.push_back(p);++plan.GroundAccents"),h.index("AppendMossColonies(plan,seed"))
    self.assertIn("p.MossColony=c.Niche",h);self.assertIn("heel>.022",h);self.assertIn("MossMicroSupport",h)
    self.assertIn("plan.CC0Requested+=plan.MossColonyRequested",h)
    # UE expands check(...) as an assertion macro in native translation units.
    self.assertIn("const auto CheckMossShelter=",h)
    self.assertEqual(h.count("CheckMossShelter(p);"),2)
    self.assertNotRegex(h,r"\bcheck\s*\(")
 def test_exact_native_source_seating_and_no_collision(self):
    n=(ROOT/"ForestArtNative.cpp").read_text()
    self.assertIn('Measured.MossColonies=Measured.CC0Production&&(ReviewedV2Requested()?',n)
    self.assertIn('ReviewedV2CommandMask()&ReviewedPreview::Bit(ReviewedPreview::Feature::MossColonies)',n)
    self.assertIn('FParse::Param(FCommandLine::Get(),TEXT("StudioMossColonies"))',n)
    for x in ("Group.Kind!=Role::LivingMoss","Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision","MossHit.ImpactPoint.Z","CornerDelta>.9","STUDIO_MOSS_COLONY_INSTANCE"):
      self.assertIn(x,n)
    w=(ROOT/"StudioWorld.cpp").read_text()
    self.assertIn("Count+Plan.MossColonyRejected!=Plan.MossColonyRequested",w)
    self.assertIn("STUDIO_MOSS_COLONY_TILE",w)
if __name__=="__main__":unittest.main()
