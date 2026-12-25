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
if __name__=='__main__':unittest.main()
