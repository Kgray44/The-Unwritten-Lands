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
 def test_compact_only_complete_typed_candidate(self):
  s=(ROOT/"StudioHanamiPreview02Native.cpp").read_text()
  a=s.split("const bool CompactInletProfile=",1)[1].split("if(bFixtureProfile)",1)[0]
  self.assertIn("CompactInletNamed&&DisposableFailFast",a)
  for v in ("richmapcomposite","richvisual","mappedwoodland","terrainraw","landscapegeotriage","dryvalleywitness","continuousdryvalley","naturalinletbanks","meadowrelief","sharedsward","sharedswardfollow","brackend","meadowstripreadback","eyepair"):
   self.assertIn('Seen.Contains(TEXT("studiohanamipreview02'+v+'"))',a)
  for v in ("Grouped","Landscape","WoodlandMap","AntiRepeat","AntiRepeat3m","RockMossFinish"):
   self.assertIn('ExactCompactValue(TEXT("StudioHanamiPreview02'+v+'=")',a)
  self.assertIn('if(CompactInletNamed&&!CompactInletProfile)return Reject(TEXT("compact_inlet_exact_scope"));',a)
  self.assertIn("GroundGuildCandidate",s)
  self.assertIn("SameDLL",s)
  self.assertIn('Contains(TEXT("-SwardFollow-"),ESearchCase::CaseSensitive)',s)
  profile=Path(r"D:\UnwrittenLands\Tests\WayfinderTest-Studio-Review-Preview02-ffff-Grouped-InletMeadowRich-EyePair-SwardFollow-r01")
  for leaf in ("Saved/Screenshots/StudioCoverageForestReturnGroundShifted.png","Saved/Screenshots/Preview02Forest/HanamiWalk04View7Auto.png","Intermediate/PipInstall/Lib/site-packages/plugin_site_package.pth"):
   self.assertLessEqual(len(str(profile/leaf)),210)
 def test_exact_physical_owner(self):
  s=(ROOT/"StudioWorld.cpp").read_text()
  for k in ("Spec.NaturalInletBanks=NaturalInletRequested","OldSpec.NaturalInletBanks=false","MappedWaterDryOwner||!WildwoodStudio::HanamiPreview02RichVisual()","InletHit.GetComponent()!=Surface.Get()","InletError>1.5","InletContacts!=66","STUDIO_HANAMI_NATURAL_INLET_CONTACT","STUDIO_HANAMI_NATURAL_INLET_BANKS","STUDIO_HANAMI_NATURAL_INLET_WATER","HydraulicMesh.Vertices.size()!=38028||HydraulicMesh.Faces!=66511"):self.assertIn(k,s)
  self.assertLess(s.index("Spec.NaturalInletBanks=NaturalInletRequested"),s.index("Run.Field.Build(Spec)"))
if __name__=="__main__":unittest.main()
