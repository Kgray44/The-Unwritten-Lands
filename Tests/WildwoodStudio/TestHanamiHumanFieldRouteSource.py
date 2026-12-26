from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp"
class TestHumanFieldRoute(unittest.TestCase):
 def test_existing_physical_predicate(self):
  s=R.read_text(); f=s[s.index("const auto SearchFieldOpen="):s.index("if(BestScore<0.){UE_LOG(LogTemp,Warning,TEXT(\"STUDIO_HANAMI_OPEN_MEADOW_ROUTE_HOLD")]
  for token in ("OpenSite.Exposure<.48","EndLight<.82","if(OpenSamples<5)return;","BeginLight>.77","EndLight-BeginLight<.16","!Edge(Start,Middle)||!Edge(Middle,Open)","Open.X-16.*VX","Open.X-8.*VX"):
   self.assertIn(token,f)
  edge=s[s.index("const auto Edge=[&](MW::Point A,MW::Point B)"):s.index("if(OpenMeadow){",s.index("const auto Edge=[&](MW::Point A,MW::Point B)"))]
  for token in ("if(!H.Dry)","FMath::Abs(H.Height-Previous)>.35","for(double Side:{-.65,.65})","PhysicalConflict(Probe,Art)","Probe.HeelRadiusM=.75"):
   self.assertIn(token,edge)
 def test_expansion_after_exact_legacy_search_only(self):
  s=R.read_text(); a=s.index("for(int32 Radius:{0,4,8})SearchFieldRing(Radius,0.,0.);");b=s.index("if(BestScore<0.&&WildwoodStudio::HanamiPreview02HumanLandforms())",a);c=s.index("for(int32 Radius:{0,4,8,12,16,20,24})",b);d=s.index("if(BestScore>=0.)break;",c)
  self.assertLess(a,b);self.assertLess(b,c);self.assertLess(c,d)
  self.assertIn("same_corridor=1 same_source_checks=1 release=0",s[c:d]);self.assertIn("FMath::Abs(Route.Length-32.)>.01",s[d:])
 def test_exact_prior_native_path(self):
  s=R.read_text();self.assertIn("Run.Field.GetRecipe().Seed==WildwoodStudio::HanamiHumanLandforms::FrozenFieldSeed",s);self.assertIn("SearchFieldOpen({H::FrozenFieldOpen.X,H::FrozenFieldOpen.Y},4,0.,9)",s)
  self.assertIn("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_ROUTE",s)
  h=(R.parent/"HanamiHumanLandforms.h").read_text();self.assertIn("Smooth(8.,12.,G::Distance",h);self.assertIn("Route(x,y)*(PreserveFrozenField?FrozenFieldFade(x,y):1.)",h)
if __name__=="__main__":unittest.main()
