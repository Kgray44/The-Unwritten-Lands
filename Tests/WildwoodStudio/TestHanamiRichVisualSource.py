from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class TestRich(unittest.TestCase):
 def test_exact_gate(self):
  n=(R/"StudioHanamiPreview02Native.cpp").read_text(encoding="utf8")
  block=n[n.index("if(HasRichVisual&&"):n.index('return Reject(TEXT("rich_visual_fixture_only"));')]
  for exact in ("!bFixtureProfile","!FApp::IsUnattended()","!SameDLL","!HasLandscapeGeo","LandscapeArm::Candidate","Requested!=GroundGuildCandidate","HasHorizon||HasLush||LandscapeSubstrate||HasPhotometric",'studiohanamipreview02coherentgeology',"HasComposite||HasCold||HasCoat||HasContinuity||HasFar||HasTriage","!DryValleyWitness||!ContinuousDryValley","-RichVisual-"):
   self.assertIn(exact,block)
  self.assertIn("visual_geo_only=1 full_group=0 attribution=0 owner=0 release=0",n)
 def test_derived_roles_not_raw_controls(self):
  h=(R/"StudioHanamiPreview02Native.h").read_text(encoding="utf8")
  w=(R/"StudioWorld.cpp").read_text(encoding="utf8")
  self.assertEqual(h.count("if(HanamiPreview02RichVisual())return true;"),2)
  self.assertIn("HanamiCoherentGeology=WildwoodStudio::HanamiPreview02RichVisual()||",w)
  self.assertIn("HanamiLushGuild=WildwoodStudio::HanamiPreview02LushGuildCandidate()",w)
  self.assertIn("if(!HanamiPreview02HorizonCandidate())return true;",w)
if __name__=="__main__":unittest.main()
