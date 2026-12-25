import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class ShadeUnderstory(unittest.TestCase):
    def test_opt_in_append_no_grass_or_collision_replacement(self):
        h=(R/'ForestArt.h').read_text(encoding="utf8")
        for x in ('ShadeUnderstory=false','ShadeUnderstoryCap=32','plan.Items.size()>=TileBudget','metrics->ShadeUnderstory&&!farOnly','ShadeEnvelopeOccupied','GroundLightAt(x,y,h,metrics,crowns,midstory)','Role::Fern,Role::ShrubMiddle,Role::ShrubFringe,Role::Nettle','Contact::Rooted','colony>=3'):
            self.assertIn(x,h)
        self.assertNotIn('Role::Grass,Role::ShrubMiddle,Role::ShrubFringe,Role::Nettle',h)
    def test_actual_native_scope_pose_and_wpo(self):
        s=(R/'ForestArtNative.cpp').read_text(encoding="utf8")
        for x in ('ShadeUnderstoryScope','WayfinderTest-Studio-Coverage-ShadeUnderstory-','STUDIO_SHADE_UNDERSTORY_INSTANCE','STUDIO_SHADE_UNDERSTORY_TILE','Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision','Batch->bEvaluateWorldPositionOffset','TerrainSurface->LineTraceComponent','ActualShadeRoles!=Plan.ShadeUnderstoryRoles'):
            self.assertIn(x,s)
        self.assertIn('TEXT("StudioShadeUnderstoryTrial")',(R/'StudioRoute.h').read_text(encoding="utf8"))
        self.assertIn('TEXT("StudioShadeUnderstoryTrial")',(R/'StudioHumidFloorScope.h').read_text(encoding="utf8"))
if __name__=='__main__':unittest.main()
