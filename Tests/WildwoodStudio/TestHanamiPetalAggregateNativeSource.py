"""Exact source-only native aggregate contract; no native or visual acceptance."""
from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class AggregateNative(unittest.TestCase):
 def test_typed_profile_is_exact_and_old_s02_remains(self):
  s=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn('AggregateNamed=bFixtureProfile&&FPaths::GetCleanFilename(Dir).Equals',s)
  self.assertIn('Seen.Contains(TEXT("studiohanamipetalaggregatesurface"))!=AggregateNamed',s)
  self.assertIn('AggregateNamed&&Lower==TEXT("studiohanamipetalaggregatesurface")',s)
  self.assertIn('AggregateNamed&&K==TEXT("studiohanamipetalaggregatesurface")',s)
  self.assertIn('ART_CARPET_BANK_APRON_AGGREGATE_V1',s)
  self.assertIn('ART_CARPET_BANK_APRON_V1',s)
  self.assertIn('SurfaceRiparianBits!=31||Requested!=GroundGuildCandidate',s)
  for k in ('FixtureOnly','Required','Optional','Valued','SurfaceRiparianOptional','ExactBase'):
   a=s.split('const TArray<FString> '+k+'={',1)[1].split('};',1)[0]
   self.assertNotIn('petalaggregatesurface',a.lower())
 def test_exact_private_material_lattice_and_final_terrain(self):
  s=(R/"StudioHanamiPetalAggregateNative.h").read_text()
  for k in ('StudioHanamiPetalAggregatePrivate.h','LatticeSHA1','ReceiptSHA1','ContentSHA1','AtlasSHA256','SourceSHA256','Mat->GetMaterial()!=Base','Mat->GetShadingModels()','BLEND_Masked','ExpectedOpacityClip','ExpectedShadingMask','ContentFiles)!=4','T_PetalDepositColorAlpha.uasset','T_PetalDepositNormal.uasset','T_PetalDepositRoughness.uasset','CellFaceOffsets()','CellExtraFaceOffsets()','M.Indices()','M.Vertices()','A::Build(P,Data,P.TerrainDigest,1','M.FineCells<Side*Side/3','MaxTrace>.15'):
   self.assertIn(k,s)
  self.assertIn('Side=56,MaximumPatches=3',s)
  self.assertIn('MaximumTriangles=Side*Side*2',s)
  self.assertIn('return false;\n#endif',s)
 def test_native_lifecycle_and_same_stock_no_overlay(self):
  g=(R/"StudioHanamiPetalGroundNative.h").read_text()
  s=(R/"StudioHanamiPetalAggregateNative.h").read_text()
  w=(R/"StudioWorld.cpp").read_text()
  self.assertIn('BeginAggregate(Run.Mesh,Run.SpawnM,Run.SpawnYaw',w)
  self.assertIn('PhysicalMantle&&DepositEnabled&&CrownFallEnabled',g)
  self.assertIn('AggregateNative::FOwner::CaptureOverlay(CarpetTile->Groups',g)
  self.assertIn('AggregateNative::FOwner::CaptureOverlay(Pending->Groups',g)
  self.assertIn('Aggregate.Blocks(Local.X*.01,Local.Y*.01)',g)
  self.assertLess(g.index('const auto Step=Aggregate.Advance'),g.index('Resident.Add(Key,MoveTemp(Pending->Groups))'))
  self.assertIn('Aggregate.End()',g)
  self.assertIn('Aggregate.Retire(Key)',g)
  self.assertIn('FMemory::Memcpy(Atlas.HeightM.data()',s)
  self.assertIn('SetCollisionEnabled(ECollisionEnabled::NoCollision)',s)
  self.assertIn('GetProcMeshSection(0)',s)
  self.assertIn('FrozenMask.Find(Key)',s)
  self.assertIn('FrozenTerrain.Find(Key)',s)
  self.assertIn('Async(EAsyncExecution::ThreadPool',s)
  self.assertNotIn('GetPlayerCameraManager',s)
  self.assertIn('MediumShrubRouteClear',s)
  self.assertIn('CF::CrownOpportunity',s)
  self.assertIn('Cover.Lee',s)
if __name__=='__main__':unittest.main()
