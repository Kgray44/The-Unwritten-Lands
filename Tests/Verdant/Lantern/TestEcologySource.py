"""Portable native integration source contract (does not claim rendered proof)."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[3]
SRC=ROOT/'Source'/'UnwrittenLands'
class EcologySource(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source=(SRC/'Meadow.cpp').read_text()
        cls.cover=source.split('void AIsland::AddLanternCoverTile(',1)[1].split('void AIsland::AddMeadowTile(',1)[0]
        cls.owner=source.split('void AIsland::AddMeadowTile(',1)[1]
        cls.palette=(SRC/'Verdant/LanternPalette.cpp').read_text()
    def test_root_retry_owner_and_safe_bounds_preserved(self):
        for term in ('R::CoverTileBudget','E::SamplesPerCell','E::ResidentTileLimit','E::BatchLimit','BT::Lane','BT::RootFree',
                     'E::ClearanceM', 'StoneTiles.Find','Shape.EdgeGap','Surface->LineTraceComponent','ImpactNormal.Z<.89',
                     'Pose.TransformVector(FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z))'):
            self.assertIn(term,self.cover)
        self.assertIn('Placed=true;break;',self.cover)
        self.assertIn('Plant.TransformPosition(Heel)',self.cover)
        self.assertIn('GrassFitBox.Min.Z',self.cover)
        self.assertIn('CanonicalHeels.Find',self.cover)
        self.assertNotIn('CanonicalPlants.Add',self.cover)
        self.assertNotIn('PlaceMeadow(',self.cover)
        self.assertIn('AddLanternCoverTile(Key,Plants);\n    if (Plants.IsEmpty()) return;',self.owner)
    def test_actual_material_and_role_ownership(self):
        for term in ('CoverVariant(KindOf','BindStaticSourceMaterials','StaticSourceMaterialsMatch','LivingGroundWind(*Batch)==Alive',
                     'Batch->SetEvaluateWorldPositionOffset(Alive)','ECollisionEnabled::NoCollision','SetCanEverAffectNavigation(false)',
                     'if(Alive)Batch->ComponentTags.Add(TEXT("GroundContactRooted"));','else Batch->ComponentTags.Add(TEXT("LanternMossDetail"));'):
            self.assertIn(term,self.cover)
        self.assertNotIn('SetMaterial(',self.cover)
        self.assertNotIn('GroundContactLitter',self.cover)
        self.assertIn('Ecology::PaletteVariantIndex',self.palette)
        self.assertIn('Asset<UStaticMesh>(Options[int32(Index)])',self.palette)
        self.assertIn('Floor->Regrowth,Floor->Moss,Floor->Duff,Floor->Leaves,Floor->Needles,Floor->Disturbance',self.cover)
        self.assertIn('CoreAccepted,FringeAccepted',self.cover)
        assets=(SRC/'Verdant/LanternAssets.inl').read_text()
        grass=assets.split('const TCHAR* Grass[]={',1)[1].split('};',1)[0]
        self.assertEqual(grass.count('grass_medium_01_large_'),3)
        self.assertEqual(grass.count('grass_medium_01_tall_'),3)
        self.assertEqual(grass.count('grass_medium_01_tiny_'),6)
    def test_same_existing_trial_route_and_exact_receipts(self):
        for term in ('LanternComparison','AspenTrialRequested()','LanternLivingGroundTrial','LanternCoverageRefinement'):
            self.assertIn(term,self.cover)
        self.assertNotIn('TEXT("LanternEcologyTrial")',self.cover)
        for term in ('variant=%u source=', 'rooted=%d','attempts=%d retry_added=%d','GetInstanceTransform(I,Actual,false)','FCrc::MemCrc32'):
            self.assertIn(term,self.cover)
if __name__=='__main__':unittest.main()
