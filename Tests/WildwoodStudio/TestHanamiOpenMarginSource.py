from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp"
class MarginSource(unittest.TestCase):
    def test_real_source_margin(self):
        s=S.read_text(encoding="utf-8")
        a=s.split("struct FMarginRoot",1)[1].split("FStudioMixedWalkRoute Route;for",1)[0]
        for token in ("Art.Kind==Role::Yoshino","Art.Kind==Role::Spruce||Art.Kind==Role::Aspen","14.25","FMath::Min(128,Roots.Num())","!MixedMargin(Start)&&!MixedMargin(Middle)","!Edge(Start,Middle)||!Edge(Middle,Open)","OpenSamples<5","BestScore<0."):
            self.assertIn(token,a)
    def test_distinct_field_only_and_wider_frontier(self):
        s=S.read_text(encoding="utf-8")
        field=s.split("if(FieldOnly){",1)[1].split("}else{",1)[0]
        self.assertIn("STUDIO_OPEN_FIELD_ONLY_PLAN",field)
        self.assertIn("cherry_margin_claim=0",field)
        self.assertIn("!Edge(Start,Middle)||!Edge(Middle,Open)",field)
        self.assertIn("BeginLight>.77||EndLight-BeginLight<.16",field)
        self.assertIn("OpenSamples<5",field)
        self.assertIn("FMath::Min(196,Frontier.Num())",s)
        self.assertIn("for(int32 TY=-16;TY<16;++TY)",s)
        route=S.with_name("StudioRoute.h").read_text()
        self.assertIn("StudioOpenFieldOnlyScope()",route)
        self.assertIn("-OpenFieldOnly-",route)
        self.assertIn("StudioOpenFieldOnly=",route)
    def test_cached_route_before_new_tiles(self):
        s=S.read_text(encoding="utf-8")
        self.assertLess(s.index("Run.PreplanningOpenMeadow=true"),s.index("if(!BuildArt(*this,*Surface,Run,Key+FIntPoint(DX,DY)"))
        self.assertIn("Run.Crowns.HanamiBroadFieldX=Run.OpenMeadowRoute[2].X",s)
        self.assertIn("RouteCrowns.HanamiBroadField=false",s)
        self.assertIn("!StudioRun->OpenMeadowRoute.IsEmpty()",s)
if __name__=="__main__":unittest.main()
