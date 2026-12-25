"""Exact integrated private-scope contract; no native or visual claims."""
from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"


class NextWaveAdmission(unittest.TestCase):
    def test_normal_preview_rejects_all_private_additions(self):
        route=(R/"WildwoodStudio/StudioRoute.h").read_text()
        scope=route.split("inline bool LocalPreviewCommandScope()",1)[1].split("FPaths::NormalizeDirectoryName(Dir);",1)[0]
        for flag in ("StudioCanopyTransect","StudioRockShelfSiteWitness","StudioRockShelfReliefTrial","StudioGroundWetFilmWitness","StudioGroundWetFilmTrial","StudioSteepSlopeMaterialV3","StudioSurfaceReadback","StudioWaterLocalAirWitness","WildwoodStudioWaterLocalAirTrial","WildwoodStudioWaterLocalAirSpectrumTrial"):
            self.assertEqual(scope.count('TEXT("'+flag+'")'),1)
        self.assertIn('TEXT("StudioMaterialBuffer=")',scope)
        self.assertIn('if(FParse::Param(Args,Flag))return false',scope)

    def test_independent_physical_optical_and_ground_owner_gates(self):
        world=(R/"WildwoodStudio/StudioWorld.cpp").read_text()
        ground=(R/"WildwoodStudio/StudioGroundNative.cpp").read_text()
        ui=(R/"UI/WayfinderStudioCoverageReview.cpp").read_text()
        self.assertIn("if(WaterLocalAirV4Trial&&WaterLocalAirSpectrumTrial)return false",world)
        self.assertIn("int(WaterOpticsV1Trial)+int(WaterOpticsV2Trial)+int(WaterOpticsV3Trial)+int(WaterLocalAirTrial)>1",world)
        self.assertIn("WaterLocalAirV4Trial||WaterLocalAirSpectrumTrial",world)
        self.assertIn("if(bWetTrial&&!bWetWitness)return nullptr",ground)
        self.assertIn("if(bShelfSite&&(!FParse::Param",ground)
        self.assertIn("StudioCanopyTransectPlans(CandidatePlans)",ui)
        self.assertIn("post_commit_relocations=0",ui)
        self.assertIn('FMath::Square(Region==3&&FParse::Param(Args,TEXT("StudioRockShelfSiteWitness"))?.10:3.3)',ui)
        self.assertIn('StudioMaterialBuffer=',ui)


if __name__=="__main__":
    unittest.main()
