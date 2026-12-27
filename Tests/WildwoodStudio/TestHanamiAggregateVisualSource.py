from pathlib import Path
import ast,unittest
root=Path(__file__).resolve().parents[2]
base=root/'Source/UnwrittenLands'
def source(p):return (base/p).read_text(encoding='utf-8-sig')
class ScopeAndOwnership(unittest.TestCase):
 def test_exact_isolated_scope(self):
  s=source('WildwoodStudio/StudioHanamiPreview02Native.cpp')
  for k in ('ART_CARPET_BANK_APRON_AGGREGATE_OPTICAL_V1','ART_CARPET_BANK_APRON_COMPOUND_WATER_PACKET_OPTICAL_V1','CompoundAggregateVisualNamed&&CompoundBits!=383u','ArtCarpetBankApronCompoundWaterPacketOptical-r01'):self.assertIn(k,s)
  self.assertIn('if(!CompoundBits||',s)
 def test_real_geometry_and_bound(self):
  s=source('WildwoodStudio/StudioHanamiPetalAggregateNative.h')
  for k in ('Sec->ProcVertexBuffer','Sec->ProcIndexBuffer','P.Mesh.CanonicalCells','Source.GroundM','FSHA1::HashBuffer','Old!=Bytes','HanamiAggregateVisual::Scope()'):self.assertIn(k,s)
 def test_exclusive_custom_role_and_restore(self):
  s=source('WildwoodStudio/StudioHanamiAggregateVisualNative.cpp')
  for k in ('C!=Current.Selected.Get()','Count==1','Crown.Num()!=3','Serial>=9','Attempted.Contains','StudioHanamiDetachedPetalsStudy','SetRenderCustomDepth(false)','SetRenderCustomDepth(true)','Restore();','FlushRenderingCommands()'):self.assertIn(k,s)
  for k in ('SetVisibility(','SetHiddenInGame(','SetActorHiddenInGame(','SetCollisionEnabled(','SetActorLocation('):self.assertNotIn(k,s)
 def test_actual_same_family_and_lit_pose(self):
  s=source('Radiance/HanamiAggregateVisualRender.h');r=source('Radiance/Raster.cpp');u=source('UI/WayfinderStudioCoverageReview.cpp')
  for k in ('CustomDepthTexture','SceneDepthTexture','V.ViewMatrices.GetClipToWorld()','R.Eye,V.ViewLocation','NumSamples!=1','AddEnqueueCopyPass'):self.assertIn(k,s)
  self.assertIn('AggregateVisualFrame==V.Family->FrameCounter',r);self.assertIn('CrownAirRequests<24&&!WildwoodStudio::HanamiAggregateVisual::Active()',r)
  self.assertIn('GroupedWalk==2&&!AutoEye',u);self.assertIn('HanamiAggregateVisual::Poll(Pending,RequestFrame)',u);self.assertIn('HanamiAggregateVisual::Cancel()',u)
 def test_parser_refuses_fake_visibility(self):
  p=root/'Tests/WildwoodStudio/HanamiAggregateVisualEvidence.py';s=p.read_text(encoding='utf-8-sig');ast.parse(s)
  for k in ('source-above-support','strict_above_support_pixels','outside_role_pixels','coplanar_ambiguous_pixels','same_patch_all_three_bands','painted_underlay_classification=False','bare_ring_or_double_surface_visual_acceptance=False'):self.assertIn(k,s)
 def test_geometry_abi_and_refusal(self):
  # Synthetic one-cell ABI only. Not a native or optical PASS.
  import hashlib,struct,sys
  sys.path.insert(0,str(root/'Tests/WildwoodStudio'))
  from HanamiAggregateVisualEvidence import geometry
  coords=(0.,0.,.3,0.,0.,0.,0.,0.,1.,0.,.3,1.,0.,0.,1.,0.,1.,1.,.3,1.,1.,0.,1.,1.,0.,1.,.3,0.,1.,0.,0.,1.)
  b=struct.pack('<IQiiIII',0x31564150,7,0,0,4,2,3136)+struct.pack('<32d',*coords)+struct.pack('<6I',0,1,2,0,2,3)+bytes([1])+bytes(3135)
  row=dict(sha1=hashlib.sha1(b).hexdigest(),patch='0000000000000007',vertices='4',faces='2',cells='3136',bounds_min_cm='0,0,0.3',bounds_max_cm='1,1,0.3')
  class Memory:
   def __init__(self,b):self.b=b
   def read_bytes(self):return self.b
  v,i,m=geometry(Memory(b),row);self.assertEqual(len(v),4);self.assertEqual(int(m.sum()),1)
  with self.assertRaises(ValueError):geometry(Memory(b[:-1]+bytes([1])),row)
if __name__=='__main__':unittest.main()
