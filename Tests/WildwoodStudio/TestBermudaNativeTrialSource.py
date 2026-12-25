"""Source-only contracts; actual engine/render/terrain still not executed."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class BermudaNativeTrial(unittest.TestCase):
 def setUp(self):
  self.native=(ROOT/'StudioBermudaTrialNative.cpp').read_text(encoding='utf-8-sig');self.world=(ROOT/'StudioWorld.cpp').read_text(encoding='utf-8-sig');self.scope=(ROOT/'StudioRoute.h').read_text(encoding='utf-8-sig');self.policy=(ROOT/'BermudaTrialSources.h').read_text(encoding='utf-8-sig');self.seat=(ROOT/'BermudaTerrainSeat.h').read_text(encoding='utf-8-sig')
 def test_private_default_and_native_scope(self):
  self.assertIn('SealCount=0',self.policy);self.assertIn('Roots(){return {};}',self.policy)
  self.assertIn('if(!FParse::Param(FCommandLine::Get(),TEXT("StudioBermudaNearTrial")))return true',self.native)
  self.assertIn('LocalPreviewRequested()',self.native);self.assertIn('WayfinderTest-Studio-Coverage-Bermuda-',self.native);self.assertIn('StudioBermudaNearTrial',self.scope)
  self.assertIn('StudioBermudaTrialReceipt.json',self.native);self.assertIn('SealCount!=UE_ARRAY_COUNT(ExactFiles)',self.native);self.assertIn('!ReadRootBuffer(*Art,RootData)',self.native)
 def test_native_mesh_and_root_readback(self):
  for token in ('SM_BermudaPatchRootUV.SM_BermudaPatchRootUV','M_grass_bermuda_01_RootWind.M_grass_bermuda_01_RootWind','GetUseFullPrecisionUVs()','GetAllowCPUAccess()','GetVertexUV(I,1)','GetVertexUV(I,2)','Root.BottomX','Root.BottomY','!Seen[I]||!Bottom[I]','actual_cpu_render_buffer=1'):
   self.assertIn(token,self.native)
 def test_actual_placement_isolated(self):
  self.assertLess(self.world.index('Tiles.Add(Key,MoveTemp(Tile))'),self.world.index('Run.BermudaTrial.Remember'))
  for token in ('Run.BermudaTrial.Begin','Run.BermudaTrial.Advance','Run.BermudaTrial.Forget','StudioRun->BermudaTrial.End','return ArtSite(Run,X,Y)'):
   self.assertIn(token,self.world)
  for token in ('NearCanonical.Find(K)','CanopyCanonical.Find(K)','if(!Complete)continue','GroundLightAt(X,Y,H,Metrics,Crowns,Midstory)','GrassParents','NoCollision','ECR_Ignore','CanEverAffectNavigation()','OverlapMultiByChannel','GetInstanceTransform','SourceMesh','far_replacement=0'):
   if token!='SourceMesh':self.assertIn(token,self.native)
  self.assertNotIn('Plan.Items.push_back',self.native);self.assertNotIn('GroundLife.BuildTile',self.native)
  self.assertIn('Probe(R.X,R.Y,true)',self.seat);self.assertIn('Probe(R.BottomX,R.BottomY,true)',self.seat)
if __name__=='__main__':unittest.main()
