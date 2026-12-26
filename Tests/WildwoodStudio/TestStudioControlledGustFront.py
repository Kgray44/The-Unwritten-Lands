from pathlib import Path
import unittest,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
import StudioControlledGustFrontReview as F
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class Contract(unittest.TestCase):
    def test_only_exact_private_owner(self):
        n=(R/"WildwoodStudio/StudioControlledGustFrontNative.h").read_text()
        self.assertIn("WaterWeatherWitness::FixedWind",n)
        for token in ("StudioControlledGustFront","StudioWaterGustSeries","StudioGustStreamlineWitness","WayfinderTest-Studio-Coverage-WaterAB-GustSeries-","NM_Standalone","IsUnattended","TWeakObjectPtr"):
            self.assertIn(token,n)
        owner=(R/"CoastSound.cpp").read_text()
        self.assertIn("GustFrontWitness::OwnerEnvelope(GetWorld(),HasAuthority()",owner)
        self.assertIn("Coast::Air(float(P|Dir)",owner)
    def test_actual_arm_only_after_first_quiet(self):
        s=(R/"UI/WayfinderStudioCoverageReview.cpp").read_text()
        self.assertLess(s.index("STUDIO_GUST_QUIET_FIRST"),s.index("GustFrontWitness::Arm(",s.index("STUDIO_GUST_QUIET_FIRST")))
        legacy=s.index("GustFrontWitness::Arm(",s.index("STUDIO_GUST_QUIET_FIRST"))
        self.assertLess(legacy,s.index("WaterGustSeriesBegin",legacy))
        mapped=s.index("WaveBaseline>=8&&Spin>=60.")
        self.assertLess(mapped,s.index("GustFrontWitness::Arm(",mapped))
        route=(R/"WildwoodStudio/StudioRoute.h").read_text()
        self.assertIn('TEXT("StudioControlledGustFront")',route)
    def test_seeded_profile_and_strict_replay(self):
        t=[100.+.1*i for i in range(240)]
        log=f"STUDIO_CONTROLLED_GUST_FRONT_ARM seed={F.SEED} clock=100.000000 origin_m=0,0 direction=3,1 advection_ms={F.SPEED:.6f} length_m=12 width_m=48 active=1 owner_input=1 flow_solved=0"
        proof={"corridor":{"start_m":[14.,6.]},"times_s":t,"gust":[[F.envelope(14+8*i*F.UX,6+8*i*F.UY,a-100) for a in t] for i in range(3)]}
        first=[next(a for a,v in zip(t,g) if v>=.35) for g in proof["gust"]]
        self.assertTrue(2.4<first[1]-first[0]<2.7 and 2.4<first[2]-first[1]<2.7)
        self.assertEqual(F.verify(log,proof,True)["max_input_error"],0.)
        proof["gust"][2][0]=.7
        with self.assertRaises(AssertionError):F.verify(log,proof,True)
if __name__=="__main__":unittest.main()
