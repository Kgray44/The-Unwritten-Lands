from pathlib import Path
import unittest
W=Path(__file__).resolve().parents[2]
class Test(unittest.TestCase):
    def test_exact_scope(self):
        p=(W/'Source/UnwrittenLands/WildwoodStudio/StudioDuffBedsScope.h').read_text()
        self.assertIn('DuffHabitatOpticsScope',p);self.assertIn('StudioFixedEV=',p);self.assertIn('StudioPhotographicReliefTrial',p)
        r=(W/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('TEXT("StudioDuffHabitatOpticsWitness")',r);self.assertIn('TEXT("StudioDuffHabitatOpticsTrial")',r)
    def test_independent_scope_union(self):
        src=W/'Source/UnwrittenLands/WildwoodStudio'
        scope=(src/'StudioDuffBedsScope.h').read_text()
        wave=(src/'StudioWaveActionPreviewNative.h').read_text()
        for switch in ('StudioWaveActionPreview','StudioWaveActionLinearSeed'):
            self.assertIn('TEXT("'+switch+'")',scope.split('inline bool DuffHabitatOpticsScope')[0])
        for switch in ('StudioDuffHabitatOpticsWitness','StudioDuffHabitatOpticsTrial'):
            self.assertIn('TEXT("'+switch+'")',wave.split('class FPreviewOwner')[0])
        self.assertIn('!LexTryParseString(EV,*EVText)',scope.split('inline bool DuffTileableRockComparisonScope')[0])
        self.assertIn('Name.EndsWith(Trial?TEXT("-DuffTileable"):TEXT("-DuffAtlas"))',scope)
        self.assertIn('if(FParse::Param(Line,TEXT("StudioDuffHabitatOpticsWitness")))return DuffHabitatOpticsScope(Line);',scope)
    def test_existing_owner_only(self):
        p=(W/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        self.assertIn('OwnerHabitatFilm=GroundWetness(HabitatTime)',p)
        self.assertIn('Surface->GetMaterial(0)==Soil',p);self.assertIn('ReadHabitatFilm,LastWetness',p)
        self.assertNotIn('SetScalarParameterValue(TEXT("GroundWetness")',p)
        self.assertIn('HabitatMaster->GetScalarParameterValue',p)
        self.assertIn('HasHabitatFilm==bHabitatTrial&&HasHabitatMID',p)
        self.assertIn('has_mid_scalar=%d',p)
        q=(W/'Tools/Verdant/Studio/StudioDuffHabitatOpticsEvidence.py').read_text()
        self.assertIn('owner["has_mid_scalar"]=="1"',q)
        self.assertNotIn('not trial or abs(float(owner["scalar"])',q)
    def test_actual_capture(self):
        p=(W/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        self.assertIn('HabitatTerrain',p);self.assertIn('raster_occupancy_verified=0',p)
        self.assertIn('STUDIO_DUFF_HABITAT_FRAME_COMPLETE',p);self.assertEqual(p.count('case 262:'),1)
        q=(W/'Tools/Verdant/Studio/StudioDuffHabitatOpticsEvidence.py').read_text();compile(q,'evidence','exec')
        self.assertIn('Actual completed file bytes',q);self.assertIn('Actual physical owner matched',q)
if __name__=='__main__':unittest.main()
