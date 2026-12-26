"""Source binding guard; not native, physical or optical acceptance."""
from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
def read(n):return (R/n).read_text(encoding="utf-8")
class TestBinding(unittest.TestCase):
 def test_exact_fixture_only(self):
  s=read("StudioHanamiPreview02Native.cpp")
  self.assertIn("Outer-PBR-Human-AirFresh-r01",s)
  self.assertIn('Seen.Contains(TEXT("studiohanamipreview02humanlandforms"))!=HumanAirNamed',s)
  self.assertIn('Seen.Contains(TEXT("studiohanamipreview02crownairfresh"))!=HumanAirNamed',s)
  self.assertIn("ESearchCase::CaseSensitive)||HumanAirNamed;",s)
  self.assertIn("Outer-PBR-r01",s)
 def test_exact_physical_application_order(self):
  s=read("StudioWorld.cpp")
  names=["HanamiHumanLandformsNative::CaptureOriginal(","HanamiTerrainGeomorphology::Apply(","HanamiHumanLandformsNative::Prepare(","HanamiBankCutbanksNative::Prepare(","HanamiGroundMicroGeometry::Apply(","ValidateAdaptiveCollision(Run,Plan,*Surface)","HanamiHumanLandformsNative::Validate("]
  self.assertEqual(sorted(s.index(n) for n in names),[s.index(n) for n in names])
  self.assertIn("if(HumanLandforms&&!WildwoodStudio::",s)
  h=read("StudioHanamiHumanLandformsNative.cpp")
  self.assertIn("H::Apply(M,Seed,Design,S)",h)
  self.assertIn("W.ForestGain*5<W.Forest||W.OpenGain*5<W.Open",h)
  self.assertIn("Hit.GetComponent()!=&Surface",h)
  self.assertIn("Q.WaterM!=P.Water",h)
  self.assertIn("G::MaxRaise+.00002",h)
 def test_original_air_owner(self):
  s=read("StudioHanamiDetachedPetalsNative.cpp")
  self.assertIn("FreshRequested()",s)
  self.assertIn("P::FreshWork",s)
  self.assertIn("P::ReallocateFreshCurtain",s)
  self.assertIn("Owner.SampleAtmosphere(World,Here)",s)
  self.assertIn("STUDIO_HANAMI_CROWN_AIR_FRESH",s)
  self.assertIn("IndividualPetalScale",s)
if __name__=="__main__": unittest.main()
