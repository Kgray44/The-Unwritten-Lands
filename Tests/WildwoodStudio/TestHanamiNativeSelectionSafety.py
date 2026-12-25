from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class NativeSelectionSafety(unittest.TestCase):
    def test_hanami_camera_eye_proven(self):
        s=(R/"StudioWorld.cpp").read_text(encoding="utf8").split("const FVector Target=Envelope.GetCenter();TOptional<FVector> Eye;",1)[1].split("bool AIsland::StudioCoverageSeat",1)[0]
        self.assertLess(s.index("StudioMacroClearView(Candidate,Target,0)"),s.index("Eye=Candidate;break;"))
        self.assertLess(s.index("if(!Eye.IsSet()){++CameraReject;continue;}"),s.index("Out.Eye=Eye.GetValue()"))
        self.assertIn("actual_surface=1 halo_complete=1",s)
    def test_plant_tile_first_candidate_and_tie_safe(self):
        s=(R/"StudioHanamiPetalGroundNative.h").read_text(encoding="utf8").split("FIntPoint Choice;double Best",1)[1]
        self.assertLess(s.index("if(!FMath::IsFinite(D))continue;"),s.index("if(!Found||D<Best"))
        self.assertIn("D==Best&&(Key.Y<Choice.Y||(Key.Y==Choice.Y&&Key.X<Choice.X))",s)
        self.assertLess(s.index("if(!Found)return;"),s.index("Choice+FIntPoint"))
    def test_explicit_float_unchanged_tolerance(self):
        s=(R/"StudioSurfaceWindTextureNative.h").read_text(encoding="utf8")
        self.assertEqual(s.count("float(Field::Side)),.001f)"),2)
if __name__=="__main__":unittest.main()
