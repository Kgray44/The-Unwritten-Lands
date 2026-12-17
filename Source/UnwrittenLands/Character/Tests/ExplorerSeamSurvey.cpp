#if WITH_EDITOR
#include "../ExplorerWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ProceduralMeshComponent.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"

// Expensive independent sample for the unattended fitting route. Use the
// native follower skinning path and the actual procedural mesh section,
// not points or envelopes from the solver. Count proper crossings only.
namespace ExplorerSeamSurvey
{
struct FTriangle
{
    FVector A,B,C;
    FBox Box;
    FTriangle(FVector X,FVector Y,FVector Z) : A(X),B(Y),C(Z),Box(ForceInit)
    {
        Box+=A; Box+=B; Box+=C;
    }

    bool Cuts(FVector P,FVector Q) const
    {
        const FVector Edge=B-A, Other=C-A;
        const FVector Ray=Q-P, H=Ray^Other;
        const double Det=Edge|H;
        if (FMath::Abs(Det)<1.e-9) return false;
        const FVector D=P-A;
        const double U=(D|H)/Det;
        if (U<0. || U>1.) return false;
        const FVector K=D^Edge;
        const double V=(Ray|K)/Det;
        if (V<0. || U+V>1.) return false;
        const double T=(Other|K)/Det;
        return T>1.e-6 && T<1.-1.e-6;
    }

    bool Crosses(const FTriangle& T) const
    {
        return Box.Intersect(T.Box) &&
            (Cuts(T.A,T.B) || Cuts(T.B,T.C) || Cuts(T.C,T.A) ||
             T.Cuts(A,B) || T.Cuts(B,C) || T.Cuts(C,A));
    }

    template<class Visitor>
    void Cells(Visitor Visit) const
    {
        auto Bin=[](double V){ return FMath::FloorToInt(V*.2); };
        for (int j=Bin(Box.Min.Y);j<=Bin(Box.Max.Y);++j)
        for (int k=Bin(Box.Min.Z);k<=Bin(Box.Max.Z);++k)
            Visit(FIntPoint(j,k));
    }
};

static bool Sample(UWorld& World,int32 Shot,bool Boots)
{
    auto* PC=World.GetFirstPlayerController();
    auto* Pawn=PC ? PC->GetCharacter() : nullptr;
    auto* Outfit=Pawn ? Pawn->FindComponentByClass<UExplorerWardrobe>() : nullptr;
    auto* Shirt=Outfit ? (Boots ? Outfit->Boots.Get() : Outfit->Tunic.Get()) : nullptr;
    auto* Cape=Outfit ? Outfit->Cloak.Get() : nullptr;
    if (!IsValid(Shirt) || !IsValid(Cape) || !Shirt->IsVisible() || !Cape->IsVisible() ||
        Shirt->LeaderPoseComponent.Get()!=Pawn->GetMesh()) return false;
    const auto* Mesh=Cape->GetProcMeshSection(0);
    auto* Data=Shirt->GetSkeletalMeshRenderData();
    const int32 Level=Shirt->GetPredictedLODLevel();
    if (!Data || !Data->LODRenderData.IsValidIndex(Level) || !Mesh || Mesh->ProcVertexBuffer.Num()!=2139) return false;
    // Verify submitted colour bytes, independently of the dry cache and
    // solver. R carries local moisture. G carries fold shade and absorption.
    if (!Boots && FParse::Param(FCommandLine::Get(),TEXT("CheckExplorerDye")))
    {
        double Error=0.;
        for (int32 I=0;I<441;++I)
        {
            const auto C=Mesh->ProcVertexBuffer[I].Color;
            const double Dry=.81+.125*FMath::Cos((double(I%21)/10.-1.)*14.+.035*(I/21));
            const double W=C.R/255.;
            const double Air=1.-W;
            const double Expected=Dry*(.18+.82*Air*Air*Air*Air);
            Error=FMath::Max(Error,FMath::Abs(C.G-Expected*255.));
        }
        const auto Hem=Mesh->ProcVertexBuffer[430].Color;
        UE_LOG(LogTemp,Display,TEXT("EMBODY_WOOL_DYE shot=%d red=%d green=%d max_error=%.4f"),
            Shot,int32(Hem.R),int32(Hem.G),Error);
    }
    const auto& LOD=Data->LODRenderData[Level];
    const auto& Rest=LOD.StaticVertexBuffers.PositionVertexBuffer;
    auto* Skin=Shirt->GetSkinWeightBuffer(Level);
    if (!Skin || !Skin->GetNeedsCPUAccess() || !Rest.GetVertexData() ||
        Rest.GetNumVertices()!=Skin->GetNumVertices() || !LOD.MultiSizeIndexContainer.IsIndexBufferValid()) return false;

    TArray<FVector> V;
    const auto ToFrame=Shirt->GetComponentTransform().GetRelativeTransform(Cape->GetComponentTransform());
    for (uint32 i=0;i<Rest.GetNumVertices();++i)
    {
        const FVector P(USkinnedMeshComponent::GetSkinnedVertexPosition(Shirt,int32(i),LOD,*Skin));
        V.Add(ToFrame.TransformPosition(P));
    }
    TArray<uint32> Indices;
    LOD.MultiSizeIndexContainer.GetIndexBuffer(Indices);
    if (Indices.IsEmpty() || Indices.Num()%3) return false;
    TArray<FTriangle> Wool;
    TMap<FIntPoint,TArray<int32>> Grid;
    auto Fabric=[&](int32 i){return Mesh->ProcVertexBuffer[Mesh->ProcIndexBuffer[i]].Position;};
    for (int32 i=0;i<Mesh->ProcIndexBuffer.Num();i+=3)
    {
        const int32 Id=Wool.Emplace(Fabric(i),Fabric(i+1),Fabric(i+2));
        Wool[Id].Cells([&](FIntPoint Key){Grid.FindOrAdd(Key).Add(Id);});
    }

    int32 Crossings[5]{};
    TArray<int32> Tested;
    Tested.Init(-1,Wool.Num());
    FVector First=FVector::ZeroVector;
    int32 Total=0;
    for (int32 i=0;i<Indices.Num();i+=3)
    {
        const FTriangle T(V[Indices[i]],V[Indices[i+1]],V[Indices[i+2]]);
        T.Cells([&](FIntPoint Key)
        {
            const auto* Local=Grid.Find(Key);
            if (!Local) return;
            for (int32 Id:*Local)
            {
                if (Tested[Id]==i) continue;
                Tested[Id]=i;
                if (!Wool[Id].Crosses(T)) continue;
                const FVector P=T.Box.GetCenter();
                const int32 A=Mesh->ProcIndexBuffer[Id*3];
                const int32 Zone=A<441 ? (P.Z<-58. ? 3 : P.Z<-15. ? 2 : 1) :
                    A>=1806 ? 4 : FMath::Abs(P.Y)>11. ? 1 : 0;
                ++Crossings[Zone];
                if (!Total++)
                {
                    First=P;
                    const auto Bind=Rest.VertexPosition(Indices[i]);
                    UE_LOG(LogTemp,Display,TEXT("EMBODY_OVERLAP shot=%d section=%s v=%d bind=%.2f,%.2f,%.2f local=%.2f,%.2f,%.2f"),
                        Shot,A<441 ? TEXT("sheet") : A<1806 ? TEXT("capelet") : TEXT("clasp"),A,
                        Bind.X,Bind.Y,Bind.Z,P.X,P.Y,P.Z);
                }
            }
        });
    }
    if (Boots)
    {
        UE_LOG(LogTemp,Display,TEXT("EMBODY_SHOE shot=%d lod=%d boots=%d pairs=%d"),Shot,Level,Indices.Num()/3,Total);
        return true;
    }
    UE_LOG(LogTemp,Display,TEXT("EMBODY_SEAM shot=%d lod=%d tunic=%d cloak=%d pairs=%d collar=%d shoulder=%d back=%d hem=%d pin=%d first=%.2f,%.2f,%.2f speed=%.2f"),
        Shot,Level,Indices.Num()/3,Wool.Num(),Total,Crossings[0],Crossings[1],Crossings[2],Crossings[3],Crossings[4],
        First.X,First.Y,First.Z,Pawn->GetVelocity().Size());
    return true;
}

static void Read(const TArray<FString>& Args,UWorld* World)
{
    if (!World || World->WorldType!=EWorldType::PIE || World->GetNetMode()!=NM_Standalone ||
        !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("CheckExplorerSeams"))) return;
    const bool Boots=FParse::Param(FCommandLine::Get(),TEXT("CheckExplorerBoots"));
    const int32 Shot=Args.Num()==1 ? FCString::Atoi(*Args[0]) : -1;
    if (Shot<0 || !Sample(*World,Shot,false) || (Boots && !Sample(*World,Shot,true)))
        UE_LOG(LogTemp,Error,TEXT("EMBODY_SEAM FAIL check the worn tunic, cape, indices and CPU access"));
}

static FAutoConsoleCommandWithWorldAndArgs Command(
    TEXT("ExplorerSeamSurvey"),TEXT("Measure intersecting tunic and cloak triangle pairs in standalone PIE."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Read));
}
#endif
