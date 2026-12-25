import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
def read(name): return (R/name).read_text(encoding='utf-8-sig')
class RiverRockLive(unittest.TestCase):
 def test_private_only(self):
  s=read('StudioRoute.h'); a=s[s.index('inline bool RiverRockDryRequested'):s.index('inline bool ProjectEnabled')]
  for x in ('WITH_EDITOR && UE_BUILD_DEVELOPMENT','!FApp::IsUnattended()','HanamiAttendedPreviewRequested()','ReviewedV2Requested()','StudioLocalPreviewV1','StudioRiverRockDryTrial=','WayfinderTest-Studio-Coverage-RiverRockDry-','D:/UnwrittenLands/Tests','StudioSeatWitness','StudioCC0Production','Token.StartsWith(TEXT("Studio"))'): self.assertIn(x,a)
  self.assertIn('!RiverRockDryCommandScope())return false',s)
  b=read('StudioRiverRockApproval.h'); self.assertIn('Enabled=false',b);self.assertIn('QualifiedModels=0',b)
 def test_no_unqualified_source(self):
  s=read('StudioRiverDryNative.cpp')
  for x in ('QualifiedModels>3','if(!Open)return false','Id>3','GetMeshDescription(0)','ExactOpenColumns(*Mesh','Actual.Columns.empty()','Actual.ThinColumns','1.e-8','MatchFile(Receipt','MatchFile(Columns','HasValidNaniteData','GetNumTriangles(0)!=RenderTriangles'):self.assertIn(x,s)
 def test_native_actual_halo_and_postregistration_terrain(self):
  s=read('StudioRiverDryNative.cpp');w=read('StudioWorld.cpp');n=read('ForestArtNative.cpp')
  for x in ('LiveNear.Find(Q)','LiveCanopy.Find(Q)','(**N).SeatedItems.Num()','(**C).SeatedItems.Num()','GetInstanceTransform(Item.StaticIndex,T,true)','GetInstanceTransform(Item.SkinId,T,true)','Item.PhysicalCollider.Get()','Proxy->IsRegistered()','ELiveClear::Missing','ELiveClear::Blocked','GetComponentTransform()','Surface.LineTraceComponent','Hit.GetComponent()!=&Surface','MaxDelta>1.5','Difference< -.03000001','Difference>.10000001','Difference>.01000001','Visible*2<Interior','actual_terrain_collision=1','source_collision=0','nav=0','water_geometry_changed=0'):self.assertIn(x,s)
  self.assertLess(s.index('Component->RegisterComponent()'),s.index('const auto ActualPose'))
  self.assertLess(s.index('const auto ActualPose'),s.index('Surface.LineTraceComponent'))
  self.assertIn('CompleteRiverRockSeats=SeatWitness&&WildwoodStudio::RiverRockDryCommandScope()',n)
  self.assertIn('RiverRock complete native seat halo roster mismatch',n)
  self.assertIn('Run.RiverDry.Active&&Surface',w)
 def test_preserve_no_solid_or_path_changes(self):
  s=read('StudioRiverDryNative.cpp')
  for x in ('SetCollisionEnabled(ECollisionEnabled::NoCollision)','SetGenerateOverlapEvents(false)','SetCanEverAffectNavigation(false)','Owner.RemoveInstanceComponent','DestroyComponent','SamePlan','NativeOK=false','dry_only=1','collision=0 hydraulic_change=0'):self.assertIn(x,s)
  self.assertNotIn('CreateMeshSection',s);self.assertNotIn('SetActorLocation',s);self.assertNotIn('SetCollisionEnabled(ECollisionEnabled::Query',s)
if __name__=='__main__':unittest.main()
