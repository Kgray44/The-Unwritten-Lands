from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp"
class MarginSource(unittest.TestCase):
    def test_real_source_margin(self):
        s=S.read_text(encoding="utf-8")
        a=s.split("struct FMarginRoot",1)[1].split("FStudioMixedWalkRoute Route;for",1)[0]
        for token in ("Art.Kind==Role::Yoshino","Art.Kind==Role::Spruce||Art.Kind==Role::Aspen","14.25","FMath::Min(32,Roots.Num())","!MixedMargin(Start)&&!MixedMargin(Middle)","!Edge(Start,Middle)||!Edge(Middle,Open)","OpenSamples<5","BestScore<0."):
            self.assertIn(token,a)
    def test_cached_route_before_new_tiles(self):
        s=S.read_text(encoding="utf-8")
        self.assertLess(s.index("Run.PreplanningOpenMeadow=true"),s.index("if(!BuildArt(*this,*Surface,Run,Key+FIntPoint(DX,DY)"))
        self.assertIn("Run.Crowns.HanamiBroadFieldX=Run.OpenMeadowRoute[2].X",s)
        self.assertIn("RouteCrowns.HanamiBroadField=false",s)
        self.assertIn("!StudioRun->OpenMeadowRoute.IsEmpty()",s)
if __name__=="__main__":unittest.main()
