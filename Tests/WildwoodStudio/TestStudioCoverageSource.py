import pathlib,unittest,ast
R=pathlib.Path(__file__).resolve().parents[2]
class Coverage(unittest.TestCase):
    def test_distinct_actual_geography_diagnostics(self):
        u=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        w=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        for name in ('Forest','Bank','Raised','Slope','Offtrail','ForestReturn'):
            self.assertIn('TEXT("'+name+'")',u)
        self.assertIn('Walker->TeleportTo',u)
        self.assertIn('GameKey(EKeys::W,true)',u)
        self.assertIn('Tap(EKeys::C)',u)
        self.assertIn('GameKey(SideKey,true)',u)
        self.assertIn('StudioCoverageSeat',w)
        self.assertIn('LineTraceSingleByChannel',w); self.assertIn('Hit.GetComponent()!=Surface',w)
        self.assertIn('STUDIO_ART_RETIRE',w)
    def test_real_timing_and_independent_wind_scope(self):
        u=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        t=(R/'Tools/StudioNative.py').read_text();ast.parse(t)
        for token in ('GFrameCounter','FApp::GetDeltaTime','RHIGetGPUFrameCycles','Wall.Num()<180','STUDIO_COVERAGE_WIND'):
            self.assertIn(token,u)
        self.assertIn('Exact first forest detail tile not actually retired',t)
        self.assertIn('"continuous_world_walk_claim":False',t)
        self.assertIn('"branch_motion_acceptance":False',t)
        self.assertIn('STUDIO_WORLD_TIMING',t)
if __name__=='__main__':unittest.main()

