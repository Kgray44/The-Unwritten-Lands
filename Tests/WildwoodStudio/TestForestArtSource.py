"""Static source contracts for the isolated Studio native renderer, not native proof."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
S=ROOT/'Source/UnwrittenLands/WildwoodStudio'
class StudioArtSource(unittest.TestCase):
    def test_actual_native_mesh_and_wind_owners(self):
        text=(S/'ForestArtNative.cpp').read_text()
        for token in ('LanternAssets.inl','Sources::Spruce','Sources::Aspen','Sources::Root','Sources::Log','Sources::Cliff','Sources::Fern','UInstancedSkinnedMeshComponent','DynamicWind.DynamicWindData','SetTransformProvider(Provider)','AddInstances(Poses,Anim,true,false)','MeasureNativeCrowns','GetCollisionTraceFlag()','STUDIO_CROWN_SOURCE','MPC_LivingGroundWind','MI_LivingFern','MI_LivingGrass','MI_LivingFlower','BindMaterial','GetInstanceTransform','FCrc::MemCrc32','HasValidNaniteData','NoCollision','GroundContactRooted','UCapsuleComponent','FallbackScanColliders','UBoxComponent','DestroyComponent'):
            self.assertIn(token,text)
        self.assertNotIn('SetActorRotation',text)
        self.assertNotIn('PlaceMeadow',text)
        self.assertNotIn('PlantWildwood',text)
        self.assertNotIn('BasicShapes',text)
        self.assertNotIn('LanternComparison=',text)
    def test_composition_inherits_parent_and_actual_physical_surface(self):
        h=(S/'ForestArt.h').read_text()
        for name in ('FernBed','Deadfall','Regrowth','RockRidge','EdgeMeadow','Canopy'):
            self.assertIn(name,h)
        for token in ('Region(x,y,32.','Region(x,y,18.','FromTerrain','h.HeightM-p.EmbedM','p.AssemblyId==higher.AssemblyId','Owns(p,tx,ty)','TileBudget','DrainageDistanceM','WaterDepthM','NormalZ','root collar','CanopyStepM=6.2','std::max(4.4','CrownVariant','CanopyAdmission','const auto rank','std::atan2(s.NormalY,s.NormalX)'):
            self.assertIn(token,h)
        self.assertIn('Role::AspenYoung',h);self.assertIn('Role::SpruceYoung',h)
if __name__=='__main__':unittest.main()
