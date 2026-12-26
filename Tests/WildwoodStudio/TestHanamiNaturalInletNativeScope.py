from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class NaturalInletNativeScope(unittest.TestCase):
 def test_exact_opt_in(self):
  s=(ROOT/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn('TEXT("StudioHanamiPreview02NaturalInletBanks")',s.split("FixtureOnly=")[1].split(";")[0])
  self.assertIn("NaturalInletBanks&&(!DisposableFailFast||!RichMapComposite||!HasRichVisual||!TerrainRaw||!HasLandscapeGeo||HasMappedWave||LandscapePhoto||MappedRichPhoto",s)
  self.assertIn('Contains(TEXT("-InletBanks-"),ESearchCase::CaseSensitive)',s)
  self.assertIn("NaturalInletBanks&&(!SameDLL||Landscape!=HanamiPreview02::LandscapeArm::Candidate",s)
  self.assertIn("((RichMapComposite||SharedSward||RichBrackenD||TerrainRaw)&&!NaturalInletBanks)",s)
  self.assertIn("same_physical_terrain=0 natural_inlet=1 meadow_relief=%d",s)
  self.assertIn("same_physical_terrain=1 independent_feature_receipts_required=1",s)
 def test_exact_physical_owner(self):
  s=(ROOT/"StudioWorld.cpp").read_text()
  for k in ("Spec.NaturalInletBanks=NaturalInletRequested","OldSpec.NaturalInletBanks=false","MappedWaterDryOwner||!WildwoodStudio::HanamiPreview02RichVisual()","InletHit.GetComponent()!=Surface.Get()","InletError>1.5","InletContacts!=66","STUDIO_HANAMI_NATURAL_INLET_CONTACT","STUDIO_HANAMI_NATURAL_INLET_BANKS","STUDIO_HANAMI_NATURAL_INLET_WATER","HydraulicMesh.Vertices.size()!=38028||HydraulicMesh.Faces!=66511"):self.assertIn(k,s)
  self.assertLess(s.index("Spec.NaturalInletBanks=NaturalInletRequested"),s.index("Run.Field.Build(Spec)"))
if __name__=="__main__":unittest.main()
