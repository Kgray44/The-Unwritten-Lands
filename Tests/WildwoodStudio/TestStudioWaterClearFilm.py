import math,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools"))
import StudioWaterClearFilmStudy as S
class ClearFilm(unittest.TestCase):
    def test_single_physical_axis(self):
        for depth in (.001,.05,.11,.5,7.54):
            self.assertEqual(S.surface_weight(depth,0.,0.,True),0.)
            self.assertGreater(S.surface_weight(depth,0.,0.,False),0.)
            self.assertAlmostEqual(S.surface_weight(depth,.2,.1,True),.173)
        self.assertEqual(S.surface_weight(7.54,1.,1.,True),1.)
    def test_volume_separate(self):
        shallow=S.direct_extinction(.1)
        deep=S.direct_extinction(7.537687)
        self.assertTrue(all(.95<v<1 for v in shallow))
        self.assertTrue(all(d<s for d,s in zip(deep,shallow)))
        self.assertGreater(deep[2],deep[0])
        self.assertTrue(all(x<y for x,y in zip(S.direct_extinction(.5,.6),S.direct_extinction(.5))))
    def test_fail_closed(self):
        with self.assertRaises(ValueError):S.patch(S.BEFORE)
        for depth in (-1,math.nan):
            with self.assertRaises(ValueError):S.surface_weight(depth,0,0,True)
    def test_source_scope(self):
        a=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioWaterClearFilmWitness.h").read_text()
        for s in ("WaterWeatherWitness::FixedWind","StudioHydraulicCloseWitness","StudioFixedEV=","HydraulicFilmReadback","AbsorbPerCm","ScatterPerCm","SeabedLight"):
            self.assertIn(s,a)
        self.assertNotIn("SetScalarParameterValue",a)
        self.assertNotIn("SetVectorParameterValue",a)
        b=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp").read_text()
        self.assertIn("ClearFilmArm!=WildwoodStudio::WaterClearFilm::Arm::Ordinary&&(WaterOpticsTrial||WildwoodStudio::LocalPreviewRequested())",b)
        self.assertIn('WildwoodStudio::WaterClearFilm::Read(*Sea,ClearFilmArm,Stage,Log)',b)
if __name__=="__main__":unittest.main()
