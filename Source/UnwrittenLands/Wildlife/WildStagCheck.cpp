#include "WildStag.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Engine/SkeletalMesh.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "UObject/UObjectGlobals.h"

namespace Wilds::CoastalReview
{
// One manual inspection of an already loaded private draft. No loads,
// writes, actor changes, approval or tick work. Imported soft vertices
// and built render budgets are separate requirements.
static bool Inspect(const TArray<FString>& Args)
{
    if (!IsInGameThread() || Args.Num()>1) return false;
    const FString Tag=Args.IsEmpty()?TEXT("Coastal146"):Args[0];
    if (!Tag.StartsWith(TEXT("Coastal146"),ESearchCase::CaseSensitive) || Tag.Len()>22) return false;
    for (int32 I=10;I<Tag.Len();++I)
        if (Tag[I]>127 || !FChar::IsAlnum(Tag[I])) return false;
    const FString Folder=TEXT("/Game/UnwrittenLands/Wildlife/Staging/")+Tag;
    const FString Path=Folder+TEXT("/DA_CoastalStag.DA_CoastalStag");
    const auto* Set=FindObject<UWildStagSet>(nullptr,*Path);
    if (!IsValid(Set) || Set->GetPathName()!=Path || Set->bApprovedForTrial || Set->bApprovedForPlay || Set->Toes.Num()!=4 ||
        !Set->GroundPivot.Equals(FVector(15.71584,-30.99121,.01977),.001) ||
        !FMath::IsNearlyEqual(Set->ForwardCorrectionDegrees,-90.f,.001f)) return false;
    const auto* Mesh=Set->Body.Get();
    if (!IsValid(Mesh) || Mesh->IsCompiling() ||
        Mesh->GetPathName()!=Folder+TEXT("/SK_CoastalReduced.SK_CoastalReduced")) return false;
    const auto* Source=Mesh->GetImportedModel();
    const auto* Render=Mesh->GetResourceForRendering();
    if (!Source || !Render || !Render->IsInitialized() ||
        Source->LODModels.Num()!=2 || Render->LODRenderData.Num()!=2) return false;

    const auto& Ref=Mesh->GetRefSkeleton();
    int32 Toes[4],Feet[4];
    for (int32 I=0;I<4;++I)
    {
        Toes[I]=Ref.FindBoneIndex(Set->Toes[I]);
        if (Toes[I]==INDEX_NONE || Set->Toes.Find(Set->Toes[I])!=I) return false;
        Feet[I]=Ref.GetParentIndex(Toes[I]);
        if (Feet[I]==INDEX_NONE) return false;
    }
    // Unscaled UE reference cm, taken from pinned CoastalStag-146.glb.
    const FVector Sole[]={{22.78343,27.43462,.42678},{-5.46902,39.57490,.27240},
                          {35.92020,-73.82790,.55310},{-4.73920,-48.07367,.39871}};
    bool Good=true;
    int32 Previous=50001;
    for (int32 L=0;L<2;++L)
    {
        const auto& Model=Source->LODModels[L];
        const auto& Built=Render->LODRenderData[L];
        const int32 Faces=Built.GetTotalFaces();
        if (Faces<=0 || Faces>=Previous || Faces>(L?12000:50000) ||
            Model.IndexBuffer.Num()!=3*Faces || Model.Sections.IsEmpty() || Model.Sections.Num()>64) return false;
        Previous=Faces;
        const double Tolerance=L?2.:1.;
        double Best[4]={1.e6,1.e6,1.e6,1.e6};
        int32 Hits[4]{};
        uint32 First=0;
        for (const auto& Section:Model.Sections)
        {
            if (Section.bDisabled || Section.NumVertices>3*Faces || Section.NumVertices!=Section.SoftVertices.Num() ||
                Section.BaseIndex!=First || Section.NumTriangles>uint32(Faces)-First/3) return false;
            const uint32 End=First+3*Section.NumTriangles;
            TBitArray<> Used(false,Section.SoftVertices.Num());
            for (;First<End;++First)
            {
                const uint32 Index=Model.IndexBuffer[First]-Section.BaseVertexIndex;
                if (Index>=uint32(Used.Num())) return false;
                if (Used[Index]) continue;
                Used[Index]=true;
                const auto& Vertex=Section.SoftVertices[Index];
                const FVector P(Vertex.Position);
                if (P.ContainsNaN()) return false;
                for (int32 I=0;I<4;++I)
                {
                    const double D2=FVector::DistSquared(P,Sole[I]);
                    if (D2>FMath::Square(2.5*Tolerance)) continue;
                    uint32 Total=0,Local=0;
                    for (int32 J=0;J<MAX_TOTAL_INFLUENCES;++J)
                    {
                        const uint32 Weight=Vertex.InfluenceWeights[J];
                        if (!Weight) continue;
                        const int32 Joint=Vertex.InfluenceBones[J];
                        if (!Section.BoneMap.IsValidIndex(Joint)) return false;
                        const int32 Bone=Section.BoneMap[Joint];
                        Total+=Weight;
                        if (Bone==Toes[I] || Bone==Feet[I]) Local+=Weight;
                    }
                    if (Total<65531 || Total>65539 || Local*100<98*Total) continue;
                    Best[I]=FMath::Min(Best[I],FMath::Sqrt(D2));
                    ++Hits[I];
                }
            }
        }
        if (First!=uint32(Model.IndexBuffer.Num())) return false;
        for (int32 I=0;I<4;++I)
        {
            const bool Pass=Best[I]<=Tolerance && Hits[I]>=3 &&
                Built.RequiredBones.Contains(FBoneIndexType(Toes[I])) &&
                Built.RequiredBones.Contains(FBoneIndexType(Feet[I]));
            UE_LOG(LogTemp,Display,TEXT("STAG_SOLE lod=%d faces=%d limb=%d local_vertices=%d nearest_cm=%.5f pass=%d"),
                L,Faces,I,Hits[I],Best[I],int32(Pass));
            Good&=Pass;
        }
    }
    return Good;
}

static FAutoConsoleCommand CheckSoles(TEXT("Genesis.CheckCoastalLods"),
    TEXT("Read an already loaded unapproved Coastal146 draft. Optional stage tag."),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        const bool Result=Inspect(Args);
        UE_LOG(LogTemp,Display,TEXT("STAG_SOLES accepted=%d"),int32(Result));
    }));
}
#endif
