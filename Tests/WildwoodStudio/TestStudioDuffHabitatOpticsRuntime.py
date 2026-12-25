from pathlib import Path
import unittest
W=Path(__file__).resolve().parents[2]
class Test(unittest.TestCase):
    def test_exact_scope(self):
        p=(W/'Source/UnwrittenLands/WildwoodStudio/StudioDuffBedsScope.h').read_text()
        self.assertIn('DuffHabitatOpticsScope',p);self.assertIn('StudioFixedEV=',p);self.assertIn('StudioPhotographicReliefTrial',p)
        r=(W/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('TEXT("StudioDuffHabitatOpticsWitness")',r);self.assertIn('TEXT("StudioDuffHabitatOpticsTrial")',r)
    def test_existing_owner_only(self):
        p=(W/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        self.assertIn('OwnerHabitatFilm=GroundWetness(HabitatTime)',p)
        self.assertIn('Surface->GetMaterial(0)==Soil',p);self.assertIn('ReadHabitatFilm,LastWetness',p)
        self.assertNotIn('SetScalarParameterValue(TEXT("GroundWetness")',p)
    def test_actual_capture(self):
        p=(W/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        self.assertIn('HabitatTerrain',p);self.assertIn('raster_occupancy_verified=0',p)
        self.assertIn('STUDIO_DUFF_HABITAT_FRAME_COMPLETE',p);self.assertEqual(p.count('case 262:'),1)
        q=(W/'Tools/Verdant/Studio/StudioDuffHabitatOpticsEvidence.py').read_text();compile(q,'evidence','exec')
        self.assertIn('Actual completed file bytes',q);self.assertIn('Actual physical owner matched',q)
if __name__=='__main__':unittest.main()
