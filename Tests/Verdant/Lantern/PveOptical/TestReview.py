import unittest
from pathlib import Path
import numpy as np
from PIL import Image,ImageFilter
from Review import motion,actual_sm6,bound_provenance
ROOT=Path(__file__).resolve().parent
class PveProofSourceTests(unittest.TestCase):
    def test_no_rigid_substitute_and_real_provider(self):
        s=(ROOT/'Source/PveOpticalProof/Private/PveOpticalGameMode.cpp').read_text()
        for v in ('GetRawBoneNum()','GetRawParentIndex(I)','GetBoneSimulationGroupIndex(I)','Groups[P]==TrunkGroup','Bone.LengthInMeters>.08f','Bone.LeafArea<Bone.PhysicalArea*.8f','distinct_subtrees=1','NativePose=FTransform','IsGpuOnly()','UsesSkeletonBatching()','SetTransformProvider(Provider)','UpdateWindParameters(P)','GetBlendedWindAmplitude()','NumResidentClusters','GetNumRemainingJobs()','reference_bone_projection=1 actual_deformed_coordinate=0','NativePose,.001'):
            self.assertIn(v,s)
        self.assertNotIn('SetBoneTransform',s);self.assertNotIn('Specimen->SetWorldScale3D',s);self.assertNotIn('Owner->SetActorScale3D',s)
        self.assertIn('release=0',s)
    def test_installed_internal_include_resolution(self):
        s=(ROOT/'Source/PveOpticalProof/PveOpticalProof.Build.cs').read_text()
        self.assertIn('PrivateIncludePaths.Add(Path.Combine(GetModuleDirectory("DynamicWind"),"Internal"))',s)
        self.assertIn('PrivateDependencyModuleNames',s)
        self.assertNotIn('PublicIncludePaths',s)
        self.assertNotIn('DynamicWindLog.h"',s)
    def test_actor_member_shadow_and_real_texture_ready(self):
        s=(ROOT/'Source/PveOpticalProof/Private/PveOpticalGameMode.cpp').read_text()
        self.assertIn("Top,BoneChildCounts;",s)
        self.assertIn("auto* SpecimenActor=W->SpawnActor<AActor>()",s)
        self.assertIn("for(const auto& Item:Textures){auto* T=Item.Get();",s)
        self.assertIn("!T->IsFullyStreamedIn()",s)
    def test_real_deferred_dynamic_wind_source_admission(self):
        s=(ROOT/'Source/PveOpticalProof/Private/PveOpticalGameMode.cpp').read_text()
        for v in ("HasCachedNaniteAssemblyReferences()","HasAnyDependenciesCompiling()","Meta->RegenerateMeshBoneDataIfNeeded()","Meta->MeshBoneData.Num()==1564","BakeRequests<2","PVE_OPTICAL_BAKE_READY","actual DynamicWind derived bake unavailable"):
            self.assertIn(v,s)
        self.assertNotIn("MeshBoneData.SetNum",s)
        self.assertNotIn("MeshBoneData.Add",s)
        self.assertNotIn("SavePackage",s)
    def test_installed_actual_sm6_not_commandline(self):
        selected='RHI D3D12 with Feature Level SM6 is supported and will be used.\nCreating D3D12 RHI with Max Feature Level SM6\nrhifeaturelevel="SM6"\nshaderplatform="PCD3D_SM6"'
        self.assertTrue(actual_sm6(selected))
        self.assertFalse(actual_sm6("-dx12 -sm6"))
        self.assertFalse(actual_sm6(selected.replace("PCD3D_SM6","PCD3D_SM5")))
    def test_exact_admission_rejection_diagnostic(self):
        s=(ROOT/'Source/PveOpticalProof/Private/PveOpticalGameMode.cpp').read_text()
        for v in ("PVE_OPTICAL_REJECT clause=","PVE_OPTICAL_BOUNDS","PVE_OPTICAL_GROUPS","PVE_OPTICAL_WOOD_CANDIDATES","two_independent_woody_branches","native_scale_bounds","branch_parent_count"):
            self.assertIn(v,s)
        for v in ("Prior.Equals(FVector(800.173920,774.424530,1139.044506),.2)","Ext.Equals(FVector(949.954224,894.614136,1216.997925),.2)","ExpectedAfter.Min.Equals(Extended.Min,.01)","B.GetSize().Z,Root.Z","if(D<65.)","if(D<150.)","Bone.LeafArea<Bone.PhysicalArea*.8f"):
            self.assertIn(v,s)
    def test_nanite_bounds_identifier_distinct_from_proxy(self):
        s=(ROOT/'Source/PveOpticalProof/Private/PveOpticalGameMode.cpp').read_text()
        self.assertIn("const auto& NaniteAssemblyBounds=Data->NaniteResourcesPtr->MeshBounds;",s)
        self.assertNotIn("const auto& Nanite=",s)
        self.assertIn("bool Nanite=false;ENQUEUE_RENDER_COMMAND",s)
    def test_bound_provenance_arithmetic_rejects_mismatch(self):
        # Synthetic only: validate the parser against exact prior measured dimensions.
        raw="""PVE_OPTICAL_BOUND_SOURCE kind=imported min=0,0,-1.769482 max=800.173920,774.424530,1137.275024
PVE_OPTICAL_BOUND_SOURCE kind=nanite min=0,0,-1.769531 max=949.954224,894.614136,1215.228394
PVE_OPTICAL_BOUND_SOURCE kind=extended min=0,0,-1.769531 max=949.954224,894.614136,1215.228394
PVE_OPTICAL_BOUND_EXTENSION negative=0,0,0 positive=0,0,0 assembly=1"""
        self.assertAlmostEqual(bound_provenance(raw)['native_unextended_height_cm'],1216.997925)
        for bad in (raw.replace('assembly=1','assembly=0'),raw.replace('positive=0,0,0','positive=0,0,1'),raw.replace('774.424530','775.424530'),raw.replace('kind=nanite','kind=other')):
            with self.assertRaises(ValueError):bound_provenance(bad)
    def test_disjoint_relative_motion_measured(self):
        rng=np.random.default_rng(24);a=np.asarray(Image.fromarray(np.uint8(rng.uniform(0,255,(400,400)))).filter(ImageFilter.GaussianBlur(1)),dtype=np.float32);a=np.clip((a-128)*3+128,0,255)
        b=a.copy();b[200:340,200:340]=np.roll(a[200:340,200:340],4,axis=1)
        q=motion(a,b,{'anchor':[30,30,170,170],'tip':[220,220,320,320]});self.assertEqual(q['status'],'MEASURED');self.assertGreater(q['regions']['tip']['anchor_p90'],3.);self.assertLess(q['regions']['anchor']['anchor_p90'],1.)
    def test_flat_hold(self):
        a=np.ones((400,400))*50.;self.assertEqual(motion(a,a,{'anchor':[30,30,170,170],'tip':[220,220,320,320]})['status'],'INSUFFICIENT_WOOD_TEXTURE')
if __name__=='__main__':unittest.main()
