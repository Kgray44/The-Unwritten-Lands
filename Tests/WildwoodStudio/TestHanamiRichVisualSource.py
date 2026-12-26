from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class TestRich(unittest.TestCase):
 def test_exact_gate(self):
  n=(R/"StudioHanamiPreview02Native.cpp").read_text(encoding="utf8")
  block=n[n.index("if(HasRichVisual&&"):n.index('return Reject(TEXT("rich_visual_fixture_only"));')]
  for exact in ("!bFixtureProfile","!FApp::IsUnattended()","!SameDLL","!HasLandscapeGeo","LandscapeArm::Candidate","Requested!=GroundGuildCandidate","HasHorizon||HasLush||LandscapeSubstrate||(HasPhotometric&&!RichPhoto)",'studiohanamipreview02coherentgeology',"HasComposite||HasCold||HasCoat||HasContinuity||HasFar||(HasTriage&&!RichPhoto)","!DryValleyWitness||!ContinuousDryValley","-RichVisual-"):
   self.assertIn(exact,block)
  self.assertIn("visual_geo_only=1 full_group=0 attribution=0 owner=0 release=0",n)
  self.assertIn("(!HasLandscapeGeo&&!RichPhoto)",block)
  self.assertIn("TerrainRaw&&(!HasRichVisual||!HasLandscapeGeo||LandscapePhoto||!bFixtureProfile",n)
  self.assertIn("HasMappedWoodland&&(!bFixtureProfile",n)
  self.assertIn("HasPhotometric||HasHorizon||HasLush",n)
 def test_derived_roles_not_raw_controls(self):
  h=(R/"StudioHanamiPreview02Native.h").read_text(encoding="utf8")
  w=(R/"StudioWorld.cpp").read_text(encoding="utf8")
  self.assertEqual(h.count("if(HanamiPreview02RichVisual())return true;"),2)
  self.assertIn("HanamiCoherentGeology=WildwoodStudio::HanamiPreview02RichVisual()||",w)
  self.assertIn("HanamiLushGuild=WildwoodStudio::HanamiPreview02LushGuildCandidate()",w)
  self.assertIn("if(!HanamiPreview02HorizonCandidate())return true;",w)
  self.assertIn("RichSubstrate=WildwoodStudio::HanamiPreview02RichVisual()",w)
  self.assertIn("if(RichSubstrate&&RawSubstrateRequested)return false;",w)
  self.assertIn("SubstrateArm=RichSubstrate?1:",w)
  native=(R/"ForestArtNative.cpp").read_text(encoding="utf8")
  for exact in ("++ActualLushGuilds[Guild]","ActualRecoveryGuilds[GuildIndex]-ActualLushGuilds[GuildIndex]>BaseGuildCaps[GuildIndex]","actual_extra_grass=%u actual_extra_fern=%u actual_extra_shrub=%u"):
   self.assertIn(exact,native)
if __name__=="__main__":unittest.main()
