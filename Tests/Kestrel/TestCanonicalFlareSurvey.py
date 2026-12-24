"""Source-side invariants. No native flight or package is implied."""
import pathlib
import unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]
PROBE=(ROOT/"Source/UnwrittenLands/Kestrel/KestrelPackageProbe.cpp").read_text()
SCREEN=(ROOT/"Source/UnwrittenLands/Kestrel/LandingCorridor.h").read_text()
class CanonicalFlareSurvey(unittest.TestCase):
    def test_calm_only_world_anchor(self):
        self.assertIn("const bool CalmLanding=FlareProbe&&CalmCruise;",PROBE)
        self.assertIn("CalmLanding?SurveyTransform.GetLocation():Spawn",PROBE)
        self.assertIn("CalmLanding?SurveyTransform.TransformPosition(Local):Spawn+Local",PROBE)
        self.assertIn("CalmLanding?Kestrel::CalmFlareLattices:1",PROBE)
        self.assertIn("Dist2D(Base,SurveyAnchor)",PROBE)
        self.assertIn("CalmFlareLattices=4",SCREEN)
    def test_completed_lattice_before_select(self):
        sample=PROBE[PROBE.index("for(int Lattice=0;"):PROBE.index("if(Best<=-1e9")]
        self.assertIn("QualifiedFlareRoutes.Add",sample)
        self.assertIn("canonical_lattice phase=",sample)
        self.assertIn("if(Qualified>0)break;",sample)
        self.assertLess(sample.index("if(Qualified>0)break;"),sample.index("QualifiedFlareRoutes.StableSort"))
        self.assertIn("no_distinct_route",sample)
        self.assertIn("return false;",sample)
    def test_strict_native_flight_and_calm_remain(self):
        self.assertIn("CalmCruise&&LandingObstacles>0",PROBE)
        self.assertIn("if(!Dry||Known!=7)",PROBE)
        self.assertIn("Kestrel::ScreenFlare(Screen)",PROBE)
        self.assertIn("GroundYawSamples<10||MaxGroundYawError>12.5",PROBE)
        self.assertIn("!Contact.Valid||!Contact.Gentle||FMath::Abs(TouchdownVz)>2.5",PROBE)
        self.assertIn("MaxFlareRise>150.||MinFlareSpeed<8.5",PROBE)
        self.assertIn("CalmSamples<20||CalmPeakVertical>.001",PROBE)
        self.assertIn("LandingCount!=30||a.GentleSites<15",SCREEN)
        self.assertIn("a.PeakSideSlope>.32",SCREEN)
if __name__=="__main__":unittest.main()
