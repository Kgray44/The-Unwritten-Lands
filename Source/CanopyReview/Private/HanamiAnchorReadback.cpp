#include "HanamiAnchorReadback.h"
#include "Containers/Ticker.h"
#include "Engine/SkeletalMesh.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Engine/World.h"
#include "Engine/NaniteAssemblyData.h"
#include "FXRenderingUtils.h"
#include "GlobalShader.h"
#include "PrimitiveSceneInfo.h"
#include "Rendering/NaniteResources.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderUtils.h"
#include "RHIGPUReadback.h"
#include "SceneInterface.h"
#include "ShaderParameterStruct.h"

namespace CanopyReview
{
bool ResolveCookedSingleBoneAnchor(const USkeletalMesh& Mesh,int32 NativeSourceNode,
    const FString& ExactPartObject,FVector3f ActualNativePartPointCm,FSingleBoneAnchorBinding& Out)
{
    Out={};if(Mesh.IsCompiling()||Mesh.HasAnyDependenciesCompiling()||!Mesh.IsNaniteAssembly()||!Mesh.HasCachedNaniteAssemblyReferences()||ActualNativePartPointCm.ContainsNaN())return false;
    const auto& Authored=Mesh.GetNaniteSettings().NaniteAssemblyData;
    const auto& Parts=Mesh.GetCachedNaniteAssemblyReferences();if(!Authored.IsValid()||!Authored.Nodes.IsValidIndex(NativeSourceNode)||Parts.Num()!=Authored.Parts.Num())return false;
    const auto& Node=Authored.Nodes[NativeSourceNode];if(!Parts.IsValidIndex(Node.PartIndex)||!Parts[Node.PartIndex]||Parts[Node.PartIndex]->GetPathName()!=ExactPartObject||
       Node.BoneInfluences.Num()!=1||!FMath::IsNearlyEqual(Node.BoneInfluences[0].BoneWeight,1.f,.0001f)||!Node.Transform.IsValid())return false;
    const auto NativePartBounds=Parts[Node.PartIndex]->GetImportedBounds().GetBox();
    if(!NativePartBounds.IsValid||!NativePartBounds.ExpandBy(.01).IsInsideOrOn(FVector(ActualNativePartPointCm)))return false;
    const int32 Bone=Node.BoneInfluences[0].BoneIndex;const auto& Ref=Mesh.GetRefSkeleton();const auto& Local=Ref.GetRefBonePose();
    if(!Local.IsValidIndex(Bone))return false;
    TArray<FTransform> Bind;Bind.SetNum(Local.Num());
    for(int32 I=0;I<Local.Num();++I){const int32 Parent=Ref.GetParentIndex(I);if(Parent>=I||Parent<INDEX_NONE||!Local[I].IsValid())return false;Bind[I]=Parent==INDEX_NONE?Local[I]:Local[I]*Bind[Parent];}
    if(Node.TransformSpace!=ENaniteAssemblyNodeTransformSpace::Local&&Node.TransformSpace!=ENaniteAssemblyNodeTransformSpace::BoneRelative)return false;
    const auto AuthoredPoint=[&](const FVector3f& P){
        const FVector Q(Node.Transform.TransformPosition(P));return Node.TransformSpace==ENaniteAssemblyNodeTransformSpace::BoneRelative?Bind[Bone].TransformPosition(Q):Q;};
    const auto* RenderData=Mesh.GetResourceForRendering();if(!RenderData||!RenderData->HasValidNaniteData()||!RenderData->NaniteResourcesPtr)return false;
    const auto& Resource=*RenderData->NaniteResourcesPtr;
    if(Resource.AssemblyTransforms.IsEmpty()||Resource.AssemblyTransforms.Num()!=int32(Resource.NumAssemblyTransforms)||Resource.AssemblyBoneAttachmentData.Num()<Resource.AssemblyTransforms.Num())return false;
    // Native encoded persistent transform is stored as three transposed
    // affine rows. Compare four independent source-space points, not a
    // guessed node array index or nearest position. Require unique match.
    int32 Encoded=INDEX_NONE;
    for(int32 I=0;I<Resource.AssemblyTransforms.Num();++I){
        const uint32 Header=Resource.AssemblyBoneAttachmentData[I];
        if((Header>>24u)!=1u||(Header&0xFFFFFFu)!=uint32(Bone))continue;
        const auto& M=Resource.AssemblyTransforms[I];
        const auto EncodedPoint=[&](const FVector3f& P){return FVector(
            M.M[0][0]*P.X+M.M[0][1]*P.Y+M.M[0][2]*P.Z+M.M[0][3],
            M.M[1][0]*P.X+M.M[1][1]*P.Y+M.M[1][2]*P.Z+M.M[1][3],
            M.M[2][0]*P.X+M.M[2][1]*P.Y+M.M[2][2]*P.Z+M.M[2][3]);};
        bool Same=true;for(const FVector3f& P:{FVector3f::ZeroVector,FVector3f(10,0,0),FVector3f(0,10,0),FVector3f(0,0,10)})
            if(FVector::Dist(EncodedPoint(P),AuthoredPoint(P))>.01){Same=false;break;}
        if(!Same)continue;if(Encoded!=INDEX_NONE)return false;Encoded=I;
    }
    if(Encoded==INDEX_NONE)return false;
    const auto& M=Resource.AssemblyTransforms[Encoded];const FVector3f P=ActualNativePartPointCm;
    const FVector3f Anchor(M.M[0][0]*P.X+M.M[0][1]*P.Y+M.M[0][2]*P.Z+M.M[0][3],
        M.M[1][0]*P.X+M.M[1][1]*P.Y+M.M[1][2]*P.Z+M.M[1][3],
        M.M[2][0]*P.X+M.M[2][1]*P.Y+M.M[2][2]*P.Z+M.M[2][3]);
    if(Anchor.ContainsNaN()||FVector::Dist(FVector(Anchor),AuthoredPoint(P))>.01)return false;
    Out.SourceNode=NativeSourceNode;Out.EncodedPart=Encoded;Out.BoneIndex=Bone;Out.BindLocalCm=Anchor;Out.PartLocalCm=P;
    for(int32 I=0;I<3;++I)Out.AssemblyRows[I]=FVector4f(M.M[I][0],M.M[I][1],M.M[I][2],M.M[I][3]);
    return true;
}

bool ResolveCookedPartWitness(const USkeletalMesh& Mesh,const FString& ExactPartObject,
    TConstArrayView<FNativeSurfacePoint> NativePoints,FCookedPartWitnessSet& Out)
{
    Out={};
    if(Mesh.IsCompiling()||Mesh.HasAnyDependenciesCompiling()||!Mesh.IsNaniteAssembly()||!Mesh.HasCachedNaniteAssemblyReferences()||
       NativePoints.IsEmpty()||NativePoints.Num()>4||ExactPartObject.IsEmpty())return false;
    TSet<uint64> Identities;
    for(const auto& P:NativePoints){if(!P.SourcePointIdentity||P.NativePartCm.ContainsNaN()||Identities.Contains(P.SourcePointIdentity))return false;Identities.Add(P.SourcePointIdentity);}
    const auto& Authored=Mesh.GetNaniteSettings().NaniteAssemblyData;
    const auto& Parts=Mesh.GetCachedNaniteAssemblyReferences();
    if(!Authored.IsValid()||Parts.Num()!=Authored.Parts.Num())return false;
    TSet<int32> SelectedBones;
    for(int32 I=0;I<Authored.Nodes.Num();++I){
        const auto& Node=Authored.Nodes[I];
        if(!Parts.IsValidIndex(Node.PartIndex)||!Parts[Node.PartIndex]||Parts[Node.PartIndex]->GetPathName()!=ExactPartObject)continue;
        ++Out.MatchingSourceNodes;
        // Cap actual source resolution work independently of total assembly
        // size. Counts retain all matched original source nodes; not all have
        // been checked for encoded single-bone suitability.
        if(Out.ExaminedSourceNodes>=64||Out.Points.Num()>=8)continue;
        ++Out.ExaminedSourceNodes;
        const auto& Point=NativePoints[Out.Points.Num()%NativePoints.Num()];
        FSingleBoneAnchorBinding B;
        if(!ResolveCookedSingleBoneAnchor(Mesh,I,ExactPartObject,Point.NativePartCm,B)){++Out.RejectedSourceNodes;continue;}
        ++Out.VerifiedNodes;
        if(SelectedBones.Contains(B.BoneIndex)){++Out.DuplicateBones;continue;}
        SelectedBones.Add(B.BoneIndex);Out.Points.Add({Point.SourcePointIdentity,B});
    }
    return Out.Points.Num()>=2&&SelectedBones.Num()==Out.Points.Num();
}
class FHanamiAnchorCS final:public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FHanamiAnchorCS);
    SHADER_USE_PARAMETER_STRUCT(FHanamiAnchorCS,FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
        SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneUniformParameters,Scene)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint4>,Trees)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>,Anchors)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>,Bones)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>,Frames)
        SHADER_PARAMETER(uint32,Count)
    END_SHADER_PARAMETER_STRUCT()
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& P)
    {return IsPCPlatform(P.Platform)&&IsFeatureLevelSupported(P.Platform,ERHIFeatureLevel::SM6);}
    static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& P,FShaderCompilerEnvironment& E)
    {FGlobalShader::ModifyCompilationEnvironment(P,E);E.CompilerFlags.Add(CFLAG_HLSL2021);}
};
IMPLEMENT_GLOBAL_SHADER(FHanamiAnchorCS,"/Project/HanamiAnchorRead.usf","ReadAnchors",SF_Compute);
struct FAnchorWork
{
    TUniquePtr<FRHIGPUBufferReadback> Copy;
    TArray<FAttachedPointSlot> Source;
    TArray<FAttachedPointSample> Results;
    uint32 RenderFrame=0;
    double CaptureSeconds=0.;
    int32 Age=0;
    TAtomic<bool> Done{false};
};
void ReadAttachedPoints(FSceneInterface* Scene,TArray<FAttachedPointSlot> Slots,TFunction<void(TArray<FAttachedPointSample>)> Finish)
{
    check(IsInGameThread());
    if(!Scene||Slots.IsEmpty()||Slots.Num()>64||Scene->GetFeatureLevel()!=ERHIFeatureLevel::SM6||!IsPCPlatform(Scene->GetShaderPlatform())){Finish({});return;}
    for(const auto& S:Slots)if(!S.StableTreeId||!S.SourcePointIdentity||S.Binding.SourceNode<0||S.Binding.EncodedPart<0||S.Binding.BoneIndex<0||S.Binding.BindLocalCm.ContainsNaN()||S.Binding.PartLocalCm.ContainsNaN()){Finish({});return;}
    auto Work=MakeShared<FAnchorWork>();Work->Source=MoveTemp(Slots);
    ENQUEUE_RENDER_COMMAND(ReadHanamiAnchor)([Scene,Work](FRHICommandListImmediate& Cmd)
    {
        TArray<FUintVector4> Rows;TArray<FVector4f> Anchors;TArray<uint32> Bones;
        for(const auto& S:Work->Source){
            const auto& Tree=S.Tree;const auto* Info=Scene->GetPrimitiveSceneInfo(Tree.Component);
            if(!Info||Tree.Row<0||Tree.Row>=Tree.Count||Info->GetNumInstanceSceneDataEntries()!=Tree.Count||Info->GetInstanceSceneDataOffset()<0||Info->GetPersistentIndex().Index<0)break;
            Rows.Emplace(Info->GetInstanceSceneDataOffset()+Tree.Row,Info->GetPersistentIndex().Index,Tree.Row,Tree.Count);
            for(int32 I=0;I<3;++I)Anchors.Add(S.Binding.AssemblyRows[I]);
            Anchors.Emplace(S.Binding.PartLocalCm.X,S.Binding.PartLocalCm.Y,S.Binding.PartLocalCm.Z,1.f);Bones.Add(uint32(S.Binding.BoneIndex));
        }
        if(Rows.Num()!=Work->Source.Num())return;
        Work->RenderFrame=GFrameNumberRenderThread;Work->CaptureSeconds=FPlatformTime::Seconds();
        FRDGBuilder Graph(Cmd);auto* P=Graph.AllocParameters<FHanamiAnchorCS::FParameters>();
        auto& Uniforms=UE::FXRenderingUtils::CreateSceneUniformBuffer(Graph,Scene);
        P->Scene=UE::FXRenderingUtils::GetSceneUniformBuffer(Graph,Uniforms);P->Count=Rows.Num();
        P->Trees=Graph.CreateSRV(CreateStructuredBuffer(Graph,TEXT("Hanami.Anchor.InstanceIds"),Rows));
        P->Anchors=Graph.CreateSRV(CreateStructuredBuffer(Graph,TEXT("Hanami.Anchor.BindPoints"),Anchors));
        P->Bones=Graph.CreateSRV(CreateStructuredBuffer(Graph,TEXT("Hanami.Anchor.Bones"),Bones));
        auto* Out=Graph.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f),P->Count*9),TEXT("Hanami.Anchor.PosedPositions"));P->Frames=Graph.CreateUAV(Out);
        TShaderMapRef<FHanamiAnchorCS> Shader(GetGlobalShaderMap(Scene->GetFeatureLevel()));
        FComputeShaderUtils::AddPass(Graph,RDG_EVENT_NAME("HanamiAnchorRead"),Shader,P,FIntVector(FMath::DivideAndRoundUp(Rows.Num(),64),1,1));
        Work->Copy=MakeUnique<FRHIGPUBufferReadback>(TEXT("Hanami.Anchor.Readback"));AddEnqueueCopyPass(Graph,Work->Copy.Get(),Out,0);Graph.Execute();
    });
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Work,Finish=MoveTemp(Finish)](float)
    {
        if(Work->Done.Load()){Finish(MoveTemp(Work->Results));return false;}
        ENQUEUE_RENDER_COMMAND(DrainHanamiAnchor)([Work](FRHICommandListImmediate&)
        {
            if(Work->Done.Load())return;
            if(!Work->Copy||++Work->Age>120){Work->Copy.Reset();Work->Done.Store(true);return;}
            if(!Work->Copy->IsReady())return;
            const auto* Data=static_cast<const FVector4f*>(Work->Copy->Lock(uint32(Work->Source.Num()*9*sizeof(FVector4f))));
            if(Data){
                const auto Vec=[](const FVector4f& P){return FVector(P.X,P.Y,P.Z);};
                for(int32 I=0;I<Work->Source.Num();++I){
                    const auto* V=Data+I*9;const auto& Source=Work->Source[I];
                    if(V[0].W!=1.f||V[2].W!=1.f||V[8].W!=1.f){Work->Results.Reset();break;}
                    const FVector Current=Vec(V[0])+Vec(V[1]),Previous=Vec(V[2])+Vec(V[3]);
                    const FMatrix GpuRoot(Vec(V[4]),Vec(V[5]),Vec(V[6]),Vec(V[7])+Vec(V[8]));
                    if(Current.ContainsNaN()||Previous.ContainsNaN()||GpuRoot.ContainsNaN()){Work->Results.Reset();break;}
                    Work->Results.Add({Source.StableTreeId,Source.SourcePointIdentity,Source.Binding.SourceNode,Source.Binding.EncodedPart,Source.Binding.BoneIndex,Current,Previous,GpuRoot,Work->RenderFrame,Work->CaptureSeconds});
                }
                Work->Copy->Unlock();
            }
            Work->Copy.Reset();Work->Done.Store(true);
        });
        return true;
    }));
}
namespace
{
bool SameAnchorRoot(const FMatrix& Actual,const FMatrix& Expected)
{
    if(Actual.ContainsNaN()||Expected.ContainsNaN()||FVector::Dist(Actual.GetOrigin(),Expected.GetOrigin())>.01)return false;
    for(EAxis::Type Axis:{EAxis::X,EAxis::Y,EAxis::Z})
        if(FVector::Dist(Actual.GetScaledAxis(Axis),Expected.GetScaledAxis(Axis))>.0001)return false;
    return true;
}
}
void ReadSkinnedPartWitness(UInstancedSkinnedMeshComponent& Batch,FPrimitiveInstanceId SkinId,
    uint64 StableTreeId,const FString& ExactPartObject,TConstArrayView<FNativeSurfacePoint> NativePoints,
    TFunction<void(TArray<FAttachedPointSample>)> Finish)
{
    check(IsInGameThread());
    auto* Mesh=Cast<USkeletalMesh>(Batch.GetSkinnedAsset());auto* World=Batch.GetWorld();
    const int32 Count=Batch.GetInstanceCount();
    FTransform NativeRoot;
    if(!StableTreeId||!SkinId.IsValid()||!Mesh||!World||!World->Scene||!Batch.IsRegistered()||
       !Batch.GetPrimitiveSceneId().IsValid()||Count<1||Count>64||Batch.GetInstanceCountGPUOnly()!=0||
       !Batch.GetInstanceTransform(SkinId,NativeRoot,true)||!NativeRoot.IsValid()){Finish({});return;}
    // CPU index may differ from renderer scene row (UE supports Optimize).
    // Verify exact source instance identity via same authoritative transform.
    int32 NativeMatches=0;
    for(int32 I=0;I<Count;++I)if(Batch.GetInstanceId(I)==SkinId)++NativeMatches;
    FCookedPartWitnessSet Bindings;
    if(NativeMatches!=1||!ResolveCookedPartWitness(*Mesh,ExactPartObject,NativePoints,Bindings)){Finish({});return;}
    const auto Component=Batch.GetPrimitiveSceneId();const auto ExpectedRoot=NativeRoot.ToMatrixWithScale();
    const TWeakObjectPtr<UInstancedSkinnedMeshComponent> WeakBatch(&Batch);
    const TWeakObjectPtr<USkeletalMesh> WeakMesh(Mesh);
    const auto Revalidate=[WeakBatch,WeakMesh,Component,Count,SkinId,ExpectedRoot](){
        const auto* Current=WeakBatch.Get();FTransform Root;
        return Current&&WeakMesh.IsValid()&&Current->GetSkinnedAsset()==WeakMesh.Get()&&Current->IsRegistered()&&
            Current->GetPrimitiveSceneId()==Component&&Current->GetInstanceCount()==Count&&Current->GetInstanceCountGPUOnly()==0&&
            Current->GetInstanceTransform(SkinId,Root,true)&&Root.IsValid()&&SameAnchorRoot(Root.ToMatrixWithScale(),ExpectedRoot);
    };
    TArray<FSlot> Candidates;
    for(int32 Row=0;Row<Count;++Row)Candidates.Add({Component,Row,Count});
    Read(World->Scene,MoveTemp(Candidates),[WeakBatch,Component,Count,StableTreeId,ExpectedRoot,Bindings=MoveTemp(Bindings),Revalidate,Finish=MoveTemp(Finish)](TArray<FMatrix> Poses)mutable{
        if(!Revalidate()||Poses.Num()!=Count){Finish({});return;}
        int32 ExactRow=INDEX_NONE;
        for(int32 Row=0;Row<Poses.Num();++Row)if(SameAnchorRoot(Poses[Row],ExpectedRoot)){if(ExactRow!=INDEX_NONE){Finish({});return;}ExactRow=Row;}
        if(ExactRow==INDEX_NONE){Finish({});return;}
        auto* Current=WeakBatch.Get();auto* CurrentWorld=Current?Current->GetWorld():nullptr;
        if(!CurrentWorld||!CurrentWorld->Scene){Finish({});return;}
        TArray<FAttachedPointSlot> Slots;
        for(const auto& Witness:Bindings.Points)Slots.Add({{Component,ExactRow,Count},StableTreeId,Witness.SourcePointIdentity,Witness.Binding});
        const int32 ExpectedCount=Slots.Num();
        ReadAttachedPoints(CurrentWorld->Scene,MoveTemp(Slots),[Revalidate,ExpectedCount,ExpectedRoot,Finish=MoveTemp(Finish)](TArray<FAttachedPointSample> Samples)mutable{
            if(!Revalidate()||Samples.Num()!=ExpectedCount){Finish({});return;}
            for(const auto& S:Samples)if(!SameAnchorRoot(S.ActualGpuInstanceToWorld,ExpectedRoot)){Finish({});return;}
            Finish(MoveTemp(Samples));
        });
    });
}
}
