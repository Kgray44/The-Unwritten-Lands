from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def test_restrict_only_explicit_fixture(self):
  p=(R/"ForestArt.h").read_text(encoding="utf8")
  n=(R/"StudioHanamiPreview02Native.cpp").read_text(encoding="utf8")
  w=(R/"StudioWorld.cpp").read_text(encoding="utf8")
  for exact in ("HanamiCoherentGeology=false","coherent=geological&&metrics->HanamiCoherentGeology","!coherent&&group.Group==Assembly::RockRidge","else if(!coherent&&h.RockPotential","if(!coherent)for(int j=","MakeRock(p,sample,h,*metrics"):
   self.assertIn(exact,p)
  for exact in ("coherent_geology_fixture_only","!HasLandscapeGeo","-CoherentGeology-","HasHorizon||HasPhotometric"):
   self.assertIn(exact,n)
  self.assertIn("HanamiPreview02Scope()&&FParse::Param",w)
 def test_no_fake_geology_or_contact(self):
  p=(R/"ForestArt.h").read_text(encoding="utf8")
  for exact in ("Cell=24.,Radius=3.25","h.Slope<=.65","Q.RockPotential<.55","Q.Wet||Q.WaterDepthM>.001","PhysicalConflict(p,c)","PhysicalConflict(p,q)"):
   self.assertIn(exact,p)
if __name__=="__main__":unittest.main()
