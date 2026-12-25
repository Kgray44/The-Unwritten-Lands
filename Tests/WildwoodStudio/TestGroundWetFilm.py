import sys, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Verdant/Studio'))
from StudioGroundWetFilm import HLSL, V1, OLD, NEW, PARAMS, V1_PARAMS, optical_response
from StudioGroundMaterial import wetting
class GroundWetFilm(unittest.TestCase):
    def test_exact_only_surface_film(self):
        self.assertEqual(HLSL.replace(NEW,OLD),V1)
        self.assertEqual(PARAMS,{**V1_PARAMS,'GroundWetness':0.})
        self.assertEqual(HLSL.count('GroundWetness'),1)
    def test_dry_damp_soil_and_wet_film_independent(self):
        moist,exposure,rock=.993,.028,0.
        out=[optical_response(moist,exposure,rock,.70,x) for x in (0.,.5,1.)]
        self.assertTrue(all(x[0]==wetting(moist,exposure,rock)[0] for x in out))
        self.assertAlmostEqual(out[0][0],.78551,places=4)
        self.assertAlmostEqual(out[0][1],.70)
        self.assertAlmostEqual(out[1][1],.62)
        self.assertAlmostEqual(out[2][1],.54)
        self.assertGreater(optical_response(0,0,0,.70,1.)[0],out[2][0])
        self.assertEqual(optical_response(0,0,0,.70,1.)[1],out[2][1])
    def test_bounds_and_rock(self):
        self.assertAlmostEqual(optical_response(1,0,1,.7,1)[1],.62)
        self.assertEqual(optical_response(1,0,0,.1,1)[1],.22)
        self.assertEqual(optical_response(1,0,0,2,-1)[1],.98)
        with self.assertRaises(ValueError):optical_response(float('nan'),0,0,.7,0)
    def test_actual_owner_witness_and_no_second_writer(self):
        s=ROOT/'Source/UnwrittenLands'; studio=s/'WildwoodStudio'
        native=(studio/'StudioGroundNative.cpp').read_text(); world=(studio/'StudioWorld.cpp').read_text(); route=(studio/'StudioRoute.h').read_text(); island=(s/'Island.cpp').read_text()
        self.assertIn('Soil->SetScalarParameterValue(TEXT("GroundWetness"),LastWetness)',island)
        self.assertNotIn('SetScalarParameterValue(TEXT("GroundWetness")',world)
        self.assertIn('Surface->GetMaterial(0)==Soil',world)
        self.assertIn('FMath::IsNearlyEqual(ReadFilm,LastWetness,.0001f)',world)
        self.assertIn('bWetTrial&&!bWetWitness',native)
        for flag in ('StudioGroundWetFilmTrial','StudioGroundWetFilmWitness'):
            self.assertIn('TEXT("'+flag+'")',route)
        self.assertIn('WayfinderTest-Studio-Coverage-GroundWetFilm-',native)
if __name__=='__main__':unittest.main()
