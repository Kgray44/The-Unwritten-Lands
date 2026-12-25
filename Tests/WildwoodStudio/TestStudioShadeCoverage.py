import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class ShadeArea(unittest.TestCase):
    def test_area_budget_and_independent_canonical(self):
        h=(R/'ForestArt.h').read_text(encoding="utf8");n=h[h.index('inline constexpr unsigned ShadeCoverageCap'):h.index('template<class Sampler,class Clear=NoExtraClearance> TilePlan PlanTile')]
        for x in ('ShadeCoverageCap=96','ShadeRasterN=64','ShadeResidentTileCap=9','goal+=.20+.15','ShadeCoverageBeforeMask=covered','ShadeCoverageFootprints.push_back','plan.ShadePresentation.push_back','pass<2','cluster>=6','ShadeUnderstoryWeights','GroundLightAt'):
            self.assertIn(x,n)
        self.assertNotIn('plan.Items.push_back',n);self.assertNotIn('%Variants(role)',n);self.assertIn('key%4u',h);self.assertIn('key%6u',h);self.assertIn('TileBudget=320',h)
    def test_real_native_owner_and_no_default(self):
        s=(R/'StudioWorld.cpp').read_text(encoding="utf8");n=(R/'ForestArtNative.cpp').read_text(encoding="utf8")
        for x in ('ShadeAreaTiles','Run.Crowns.ShadeCoverage','Run.NearTiles.Contains(H)&&Run.CanopyTiles.Contains(H)','ShadeCoverageFootprints','OverlapBlockingTestByChannel','Hit.GetComponent()!=Surface','ShadeAreaFrozenIds','STUDIO_SHADE_AREA_TILE','canonical_unchanged=1','ShadeResidentTileCap','&StudioRun->ShadeAreaTiles'):
            self.assertIn(x,s)
        for x in ('AreaCount!=Plan.Items.size()','AreaCount>ShadeCoverageCap','AreaLayer?1400','AreaLayer?900','STUDIO_SHADE_AREA_BATCH','STUDIO_SHADE_AREA_ROOTED_BATCH','ShadeCoverageScope','if(!AreaCount){UE_LOG(LogTemp,Display,TEXT("STUDIO_ART_TILE'):
            self.assertIn(x,n)
        self.assertIn('StudioShadeCoverageTrial',(R/'StudioRoute.h').read_text(encoding="utf8"));self.assertIn('StudioShadeCoverageTrial',(R/'StudioHumidFloorScope.h').read_text(encoding="utf8"))
if __name__=='__main__':unittest.main()
