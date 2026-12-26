"""BC requires its own exact low-wood source profile and the existing corridor, never A/Indy substitution."""
from pathlib import Path
import unittest
W=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class BCSource(unittest.TestCase):
 def test_exact_profiles(self):
  s=(W/"StudioWorld.cpp").read_text()
  self.assertIn('__has_include("StudioHanamiYoshinoBCPassagePrivate.h")',s)
  self.assertIn('!WildwoodStudio::HanamiPassage::Private::BProfile.Valid()||!WildwoodStudio::HanamiPassage::Private::CProfile.Valid()',s)
  self.assertIn('if(!Run.Crowns.YoshinoBC||!WildwoodStudio::HanamiBCScope())return false;',s)
  self.assertIn('SourceProfile=P.Variant==YoshinoBC::B?&Passage::Private::BProfile:&Passage::Private::CProfile;',s)
  self.assertIn('if(!First.Valid||!Second.Valid||First.KnownWoodIntersects||Second.KnownWoodIntersects)return false;',s)
  self.assertIn('if(P.Variant!=IndyAdultYoshinoVariant)return false;',s)
  self.assertIn('if(P.Scale!=1.)return false;',s)
  self.assertIn('constexpr double Radius=.65',(W/"HanamiNaturalPassage.h").read_text())
  self.assertFalse((W/"StudioHanamiYoshinoBCPassagePrivate.h").exists())
if __name__=="__main__":unittest.main()
