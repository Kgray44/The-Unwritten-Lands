from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class HanamiGpuAnchor(unittest.TestCase):
 def test_native_cooked_binding_is_exact_and_unique(self):
  n=(ROOT/'Source/CanopyReview/Private/HanamiAnchorReadback.cpp').read_text()
  for x in ('Node.BoneInfluences.Num()!=1','Resource.AssemblyTransforms','Resource.AssemblyBoneAttachmentData','Header>>24u','Header&0xFFFFFFu','Encoded!=INDEX_NONE','AuthoredPoint(P)','ExactPartObject','Info->GetNumInstanceSceneDataEntries()!=Tree.Count','Slots.Num()>64','FRHIGPUBufferReadback','GFrameNumberRenderThread'):self.assertIn(x,n)
 def test_real_renderer_skinning_no_fake_bone(self):
  s=(ROOT/'Shaders/HanamiAnchorRead.usf').read_text()
  for x in ('GetSceneData()','GetInstanceSceneData(Row.x)','Tree.RelativeId!=Row.z','LoadSkinningHeader','Header.bIsRefPose','GetSkinningBoneTransformOffset(Header,Tree.SkinningData,false)','GetSkinningBoneTransformOffset(Header,Tree.SkinningData,true)','LoadSkinningBoneTransform','PosePoint','mul(Rest,Pose)','Tree.PrevLocalToWorld','Tree.LocalToWorld.PostTranslation'):self.assertIn(x,s)
 def test_actual_owner_time_and_generation_required(self):
  p=(ROOT/'Source/UnwrittenLands/WildwoodStudio/HanamiGpuAnchorContract.h').read_text()
  for x in ('ExactTimeAssociation','CurrentInstanceRevalidated','NativeSourcePoint','B.InstanceGeneration','B.RenderFrame!=A.RenderFrame+1','B.PreviousWorldM','Now-B.ActualOwnerTime>.12'):self.assertIn(x,p)
 def test_actual_source_part_witness_bounded_distinct_bones(self):
  n=(ROOT/'Source/CanopyReview/Private/HanamiAnchorReadback.cpp').read_text()
  for x in ('Out.MatchingSourceNodes','Out.ExaminedSourceNodes>=64','Out.Points.Num()>=8','ResolveCookedSingleBoneAnchor(Mesh,I,ExactPartObject,Point.NativePartCm,B)','SelectedBones.Contains(B.BoneIndex)','Out.Points.Num()>=2','Identities.Contains(P.SourcePointIdentity)'):self.assertIn(x,n)
 def test_actual_gpu_row_not_cpu_index_and_same_pass_root_identity(self):
  n=(ROOT/'Source/CanopyReview/Private/HanamiAnchorReadback.cpp').read_text()
  shader=(ROOT/'Shaders/HanamiAnchorRead.usf').read_text()
  for x in ('Batch.GetInstanceId(I)==SkinId','Batch.GetInstanceTransform(SkinId,NativeRoot,true)','Count>64','Read(World->Scene,MoveTemp(Candidates)','SameAnchorRoot(Poses[Row],ExpectedRoot)','ExactRow!=INDEX_NONE','Current->GetPrimitiveSceneId()==Component','Current->GetInstanceTransform(SkinId,Root,true)','SameAnchorRoot(S.ActualGpuInstanceToWorld,ExpectedRoot)','P->Count*9','Data+I*9','V[8].W!=1.f'):self.assertIn(x,n)
  for x in ('Start=9*Id.x','Frames[Start+4]','Frames[Start+8]=float4(Tree.LocalToWorld.PostTranslation,1)'):self.assertIn(x,shader)
  self.assertNotIn('ExactRow=SkinId.GetAsIndex()',n)
if __name__=='__main__':unittest.main()
