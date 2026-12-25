"""Source-only contracts; actual engine/render/terrain still not executed."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class BermudaNativeTrial(unittest.TestCase):
 def setUp(self):
  self.native=(ROOT/'StudioBermudaTrialNative.cpp').read_text(encoding='utf-8-sig');self.world=(ROOT/'StudioWorld.cpp').read_text(encoding='utf-8-sig');self.scope=(ROOT/'StudioRoute.h').read_text(encoding='utf-8-sig');self.policy=(ROOT/'BermudaTrialSources.h').read_text(encoding='utf-8-sig');self.seat=(ROOT/'BermudaTerrainSeat.h').read_text(encoding='utf-8-sig')
 def test_private_default_and_native_scope(self):
  self.assertIn('SealCount=0',self.policy);self.assertIn('Roots(){return {};}',self.policy)
  self.assertIn('if(!FParse::Param(TrialArgs,TEXT("StudioBermudaNearTrial")))return !MeasuredPacking',self.native)
  self.assertIn('LocalPreviewRequested()',self.native);self.assertIn('WayfinderTest-Studio-Coverage-Bermuda-',self.native);self.assertIn('StudioBermudaNearTrial',self.scope)
  self.assertIn('StudioBermudaTrialReceipt.json',self.native);self.assertIn('SealCount!=UE_ARRAY_COUNT(ExactFiles)',self.native);self.assertIn('!ReadRootBuffer(*Art,RootData)',self.native)
 def test_native_mesh_and_root_readback(self):
  for token in ('SM_BermudaPatchRootUV_CPU.SM_BermudaPatchRootUV_CPU','M_grass_bermuda_01_RootWind.M_grass_bermuda_01_RootWind','!Art->bAllowCPUAccess','GetUseFullPrecisionUVs()','GetAllowCPUAccess()','GetVertexUV(I,1)','GetVertexUV(I,2)','Root.BottomX','Root.BottomY','!Seen[I]||!Bottom[I]','actual_cpu_render_buffer=1'):
   self.assertIn(token,self.native)
 def test_actual_placement_isolated(self):
  self.assertLess(self.world.index('Tiles.Add(Key,MoveTemp(Tile))'),self.world.index('Run.BermudaTrial.Remember'))
  for token in ('Run.BermudaTrial.Begin','Run.BermudaTrial.Advance','Run.BermudaTrial.Forget','StudioRun->BermudaTrial.End','return ArtSite(Run,X,Y)'):
   self.assertIn(token,self.world)
  for token in ('NearCanonical.Find(K)','CanopyCanonical.Find(K)','if(!Complete)continue','GroundLightAt(X,Y,H,Metrics,Crowns,Midstory)','GrassParents','NoCollision','ECR_Ignore','CanEverAffectNavigation()','OverlapMultiByChannel','GetInstanceTransform','far_replacement=0'):
   self.assertIn(token,self.native)
  self.assertNotIn('Plan.Items.push_back',self.native);self.assertNotIn('GroundLife.BuildTile',self.native)
  self.assertIn('Probe(R.X,R.Y,true)',self.seat);self.assertIn('Probe(R.BottomX,R.BottomY,true)',self.seat)
 def test_only_small_measured_nonphysical_grass_interleaves(self):
  for token in ('P.Kind!=Role::Grass','P.Interaction!=Contact::Rooted','Metrics.Scan(P.Kind,P.Variant)','P.TargetLengthM!=0.','P.HeelRadiusM+.025'):
   self.assertIn(token,self.seat)
  for token in ('if(Mature(P.Kind)||Young(P.Kind))','if(InterleaveGrass(P,Metrics,MeasuredPacking))','ClearsGrassHeel(X,Y,R,*P)','STUDIO_BERMUDA_CLEARANCE','no_owner_mutation=1','ClearPatch,ClearRoot'):
   self.assertIn(token,self.native)
  self.assertIn('Probe(R.X,R.Y,true)',self.seat);self.assertIn('Probe(R.BottomX,R.BottomY,true)',self.seat)
  self.assertIn('RootResidualM=.008',self.seat);self.assertIn('TileCap=16, NearCap=64',self.seat)
  art=(ROOT/'ForestArtNative.cpp').read_text(encoding='utf-8-sig')
  self.assertIn('Solid=Group.How==Contact::Obstacle',art);self.assertIn('AuthoredSolid?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision',art)
 def test_checked_native_tile_coords(self):
  self.assertIn('TOptional<FIntPoint> TileOf',self.native)
  self.assertIn('!FMath::IsFinite(X)||!FMath::IsFinite(Y)||FMath::Abs(X)>=HalfExtentM||FMath::Abs(Y)>=HalfExtentM',self.native)
  self.assertIn('FMath::FloorToInt32(X/ForestArt::TileM)',self.native)
  self.assertIn('TX< -Bound||TX>=Bound||TY< -Bound||TY>=Bound',self.native)
  self.assertIn('!FocusTile.IsSet()',self.native);self.assertIn('!Key.IsSet()',self.native)
 def test_ordinary_v1_scope_and_actual_optical_witness(self):
  self.assertIn('!FParse::Param(Args,TEXT("WildwoodStudioGroundTrial"))',self.native)
  self.assertIn('!FParse::Param(Args,TEXT("StudioReferenceVolume"))',self.native)
  excluded=self.native.split('for(const TCHAR* Flag:',1)[1].split('})',1)[0]
  self.assertNotIn('WildwoodStudioGroundTrial',excluded);self.assertNotIn('StudioReferenceVolume',excluded)
  self.assertIn('return Out.Bounds.IsValid!=0;',self.native)
  self.assertIn('ReadStudioBermudaOptical',self.native);self.assertIn('GetInstanceTransform(Instance,Out.Pose,true)',self.native);self.assertIn('GetVertexUV(I,2)',self.native)
  hud=(ROOT.parent/'UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf-8-sig')
  for text in ('StudioBermudaTargetId=', 'Grounded()', 'ReadStudioBermudaOptical', 'actual three independent root/tip projections', 'GetVectorParameterValue(FName(TEXT("WindVelocity")),Provider)', 'STUDIO_BERMUDA_OPTICAL_MARK','STUDIO_BERMUDA_OPTICAL_CAPTURE PASS','optical_motion=0 release=0','STUDIO_BERMUDA_OPTICAL_RESTORE'):
   self.assertIn(text,hud)
 def test_optical_lighting_admission_keeps_actual_owner(self):
  light=self.world.split('bool AIsland::StudioMacroLighting(',1)[1].split('bool AIsland::StudioHydraulicWaterWitness(',1)[0]
  for token in ('#if WITH_EDITOR && UE_BUILD_DEVELOPMENT','StudioBermudaOpticalWitness','StudioBermudaNearTrial','StudioLightingReadback','StudioRun->BermudaTrial.Active','!StudioRun->BermudaTrial.Failed','HasAuthority()','NM_Standalone','!WildwoodStudio::LocalPreviewRequested()','D:/UnwrittenLands/Tests','WayfinderTest-Studio-Coverage-Bermuda-','!Sun.IsValid()','!Fill.IsValid()','!Mist.IsValid()','!FMath::IsFinite(Value)','Sun->Intensity','Fill->Intensity','Mist->FogDensity','GroundWetness(Now)'):
   self.assertIn(token,light)
  self.assertIn('const bool ShrubOptical=WildwoodStudio::ShrubOptical::Scope(*const_cast<AIsland*>(this),ShrubDir);',light)
  self.assertIn('if(!BermudaOptical&&!ShrubOptical&&!FParse::Param(Args,TEXT("StudioGroundAccentMotion"))&&!FParse::Param(Args,TEXT("StudioCanopyTransect")))return false;',light)
  hud=(ROOT.parent/'UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf-8-sig')
  self.assertIn('!Site->StudioMacroLighting(Current)||Current.Num()!=11',hud)
  self.assertIn('actual sunlight/sky/fog/lens state changed',hud)
 def test_actual_capture_commits_before_owner_restore(self):
  hud=(ROOT.parent/'UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf-8-sig')
  optical=hud.split('if(FParse::Param(Args,TEXT("StudioBermudaOpticalWitness")))',1)[1].split('// Private one-session mode sequence',1)[0]
  pending=optical.split('if(!BPendingShot.IsEmpty()){',1)[1].split('if(BStage==0){',1)[0]
  request=optical.split('BPendingShot=FPaths::ProjectSavedDir()',1)[1].split('if(BStage==5)',1)[0]
  for token in ('!BRead(W)','!Grounded()','!ExplorerCrouch::Lowered(Walker)','!PC->FirstPersonWalk()','FMath::Abs(BFov-Camera->GetFOVAngle())>.01','actual committed capture wind owner changed','!BLightMatches(Current)','GetNumResidentMips()!=T->GetNumMips()','FScreenshotRequest::IsScreenshotRequested()','GFrameCounter<=BRequestFrame','ActualBytes<=8192','ActualBytes!=BPendingBytes','STUDIO_BERMUDA_OPTICAL_FRAME_COMMITTED','actual_owner_held=1','BCommitted!=12'):
   self.assertIn(token,pending)
  self.assertLess(pending.index('STUDIO_BERMUDA_OPTICAL_FRAME_COMMITTED'),pending.index('++BCommitted'))
  self.assertLess(pending.index('++BCommitted'),pending.index('BRestore()'))
  self.assertIn('BRequestFrame=GFrameCounter',request)
  self.assertIn('FScreenshotRequest::RequestScreenshot',request)
  self.assertNotIn('BRestore()',request);self.assertNotIn('++BSample',request);self.assertNotIn('++BArm',request)
  self.assertIn('BCommitted!=12||!BPendingShot.IsEmpty()||BOriginalWind.IsSet()||BOriginalFov.IsSet()',optical)
  self.assertIn('!PhysicallyExposed(B.Root)||!PhysicallyExposed(B.Tip)',optical)
  self.assertIn('source_projection=1',optical);self.assertIn('optical_motion=0 release=0',optical)
 def test_measured_occupancy_scope_and_first_blocker_evidence(self):
  for token in ('bool MeasuredVariants=false','P.Variant>=Variants(Role::Grass)','(!MeasuredVariants&&P.Variant>=3)','A->HeightM*P.Scale<=.45','std::max(A->WidthM,A->DepthM)*P.Scale<=.65','P.HeelRadiusM+.025'):
   self.assertIn(token,self.seat)
  for token in ('StudioBermudaMeasuredPacking','return !MeasuredPacking','MeasuredPacking&&(!FParse::Param(TrialArgs,TEXT("StudioCanopyTransect"))','FParse::Param(TrialArgs,TEXT("StudioBermudaOpticalWitness"))','InterleaveGrass(P,Metrics,true)&&!InterleaveGrass(P,Metrics)','InterleaveGrass(P,Metrics,MeasuredPacking)','++Stat(P).Physical','++Stat(P).Other','++Stat(*P).Heel','LegacyExtendedBlock','STUDIO_BERMUDA_BLOCK_ROLE','touch_is_candidate_total=0','no_owner_mutation=1'):
   self.assertIn(token,self.native)
  self.assertIn('TEXT("StudioBermudaMeasuredPacking")',self.scope)
  self.assertIn('!Lane(X,Y,R)',self.native)
  self.assertIn('std::hypot(X-P.X,Y-P.Y)<1.45',self.native)
  self.assertIn('Probe(R.BottomX,R.BottomY,true)',self.seat)
  self.assertIn('RootResidualM=.008',self.seat)
if __name__=='__main__':unittest.main()
