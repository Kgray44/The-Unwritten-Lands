"""Source contracts only; native admission, UV and actual content remain independently gated."""
from pathlib import Path
import hashlib
import unittest

ROOT=Path(__file__).resolve().parents[2]
W=ROOT/'Source/UnwrittenLands/WildwoodStudio'
def read(name):return (W/name).read_text(encoding='utf8')
class SedimentNative(unittest.TestCase):
 def test_exact_pure_source(self):
  self.assertEqual(hashlib.sha256((W/'StudioRiverSedimentFragments.h').read_bytes()).hexdigest(),'c4f38b82a1dbeab614f497d8dc32f249204cbdcad8b770718e2d176074e21a52')
 def test_exact_final_face_closure(self):
  # The exact reviewed appended-face witness is production geometry, not a
  # relaxed rim limit or a source identity inferred from a prior run.
  c=read('StudioRiverSedimentFragments.h')
  for token in ('Mesh.CellExtraFaceOffsets()','Off.back()>Ind.size()','Extra.front()!=Off.back()','Extra.back()!=Ind.size()','Pass<(Extra.empty()?1u:2u)','const auto& Ranges=Pass?Extra:Off','Begin>End||(!Pass&&Begin==End)','End>Ind.size()'):
   self.assertIn(token,c)
  self.assertIn('if(!At(T[I]))return false',c)
 def test_private_opt_in_scope(self):
  h=read('StudioRiverDryNative.h'); c=read('StudioRiverDryNative.cpp'); a=read('StudioHanamiPreview02Native.cpp')
  self.assertIn('SedimentActive=false',h)
  self.assertIn('SedimentApproval {inline constexpr bool Approved=false',c)
  self.assertIn('!SedimentApproval::Approved||!MatchFile',c)
  self.assertIn('Seen.Contains(TEXT("studiohanamipreview02sedimentcontour"))!=SedimentNamed',a)
  self.assertIn('Active=SedimentActive=true;return true;',c)
  self.assertNotIn('/Game/Foundry/StudioShoreSedimentContour',c)
  self.assertNotIn('SM_RubbleNativeFragment_',c)
  for n in ('StudioHanamiArtOpenSubstrateScope.h','StudioHanamiArtWater.h','StudioHanamiPreview02Native.h','StudioHanamiPreview02Native.cpp'):
   self.assertIn('Outer-HAS-r01',read(n))
 def test_exact_source_admission(self):
  c=read('StudioRiverDryNative.cpp')
  for token in ('Models.Num()!=6','Packages.Num()>100','!MatchFile(FPaths::ProjectDir()/Entry.Key','!MatchFile(Dir/Row[K]','!F.Valid()','Desc->Triangles().Num()!=Triangles','Mesh->GetNumTriangles(0)!=Triangles','Body->AggGeom.GetElementCount()!=0','HasValidNaniteData()','native_source_bounds','strict_geometry_sha1','SedimentExpectedSeed','SedimentExpectedGeometry','Equals(ExpectedGeometry','TerrainManifestSHA1','private_terrain_receipt'):
   self.assertIn(token,c)
 def test_bounded_worker_immutable_and_tear_down(self):
  c=read('StudioRiverDryNative.cpp')
  self.assertIn('SedimentFuture.Wait();SedimentPlanning=false',c)
  self.assertIn('SedimentLastFrame==GFrameCounter',c)
  self.assertIn('SedimentCheckIndex+32',c)
  self.assertIn('SedimentChecks.Num()>4096',c)
  self.assertIn('SedimentFragments::TileCap',c)
  self.assertIn('Residents.Num()>=25',c)
  self.assertIn('deterministic_plan_identity',c)
  worker=c[c.index('SedimentFuture=Async('):]
  self.assertIn('SedimentFragments::Build(Seed,K.X,K.Y,Models,*Mesh,Sample,Clear)',worker)
  self.assertNotIn('NewObject',worker)
  self.assertNotIn('LiveClearance',worker)
 def test_actual_register_only_after_full_physical(self):
  c=read('StudioRiverDryNative.cpp').split('bool FStudioRiverDryOwner::AdvanceSediment(',1)[1]
  self.assertIn('SedimentFragments::VisitTerrainEdge(Terrain',c)
  self.assertIn('ExactShoreTerrainContact(Surface',c)
  self.assertIn('Gap>1.e-8',c)
  self.assertIn('Gap>.10||(C.Kind!=3&&Gap<-.03)',c)
  self.assertIn('SedimentVisible*2u<P.Fit.Interior',c)
  self.assertIn('!ClearLive(SedimentCrest)',c)
  self.assertIn('SedimentCheckIndex<SedimentChecks.Num()',c)
  self.assertLess(c.index('!ClearLive(SedimentCrest)'),c.index('NewObject<UStaticMeshComponent>'))
  self.assertIn('SetCollisionEnabled(ECollisionEnabled::NoCollision)',c)
  self.assertIn('SetCanEverAffectNavigation(false)',c)
  self.assertIn('STUDIO_SEDIMENT_REGISTER',c)
  self.assertIn('Src.SourceToLocal*DesiredPose',c)
  self.assertIn('SourcePose.TransformPosition(NativePoint)',c)
  self.assertIn('source_frame_world_mapping',c)
  self.assertIn('SetWorldTransform(SourcePose)',c)
  self.assertIn('SOURCE_FRAME_V2',read('StudioRiverDryNative.cpp'))
  self.assertIn('STUDIO_SEDIMENT_SEAT_HOLD',c)
  self.assertIn('STUDIO_SEDIMENT_PLAN_DROPPED',c)
 def test_frozen_field_recipe_is_exactly_reviewed(self):
  c=read('StudioRiverDryNative.cpp')
  self.assertIn('R[1]!=TEXT("HUMAN_FROZEN_FIELD_POST_MACRO_PRE_CUTBANK_MICRO")',c)
  self.assertIn('MatchFile(TerrainManifest,SedimentApproval::TerrainManifestSHA1)',c)
  self.assertIn('SedimentExpectedGeometry=R[2]',c)
if __name__=='__main__':unittest.main()
