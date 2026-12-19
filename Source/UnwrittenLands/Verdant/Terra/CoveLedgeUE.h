#pragma once
#include "../../Horizon.h"
#include "../../Hydrology/WaterQuery.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CoveLedge.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace Terra::Valley::Ledge
{
// Original Surface only. No second terrain, material instance or water clock.
// Core binds the three revisions to the current lifetime, section and frozen
// coverage. Drop the whole result on any change, including a same-GUID reload.
inline UMaterialInstanceDynamic* ParentMaterial(AIsland& Island,UGenesisTerrain& Surface,const Grant& Live)
{
    if (!IsInGameThread() || !IsValid(&Island) || !IsValid(&Surface) || !Live.OriginalSolo ||
        !Live.Complete || !Live.Approved || !Island.GetWorld() || !Island.GetWorld()->IsGameWorld() ||
        !Island.IsVerdantCove() || Surface.GetOwner()!=&Island || !Surface.IsRegistered() ||
        !Surface.GetComponentTransform().Equals(Island.GetActorTransform())) return nullptr;
    const auto& Id=Island.WorldId;
    if (Live.WorldId!=std::array<Coast::U32,4>{Id.A,Id.B,Id.C,Id.D}) return nullptr;
    auto* Mid=Cast<UMaterialInstanceDynamic>(Surface.GetMaterial(0));
    if (!IsValid(Mid) || !IsValid(Mid->Parent.Get()) ||
        Mid->Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Fracture/MI_Fracture.MI_Fracture"))
        return nullptr;
    const auto* Part=Surface.GetProcMeshSection(0);
    if (!Part || !Part->bSectionVisible || !Part->bEnableCollision ||
        Part->ProcVertexBuffer.Num()!=129673 || Part->ProcIndexBuffer.Num()!=257700*3) return nullptr;
    return Mid;
}

// Game thread at the final occupancy barrier. Coverage must include all
// intersecting supports, edits, installations and the complete water mask.
inline Snapshot Capture(AIsland& Island,UGenesisTerrain& Surface,const Grant& Live,
                        std::span<const Disk> Masks)
{
    if (!ParentMaterial(Island,Surface,Live)) return {};
    const auto* Source=Island.ReadyValley();
    const auto& Part=*Surface.GetProcMeshSection(0);
    const auto& Indices=Part.ProcIndexBuffer;
    if (!Source || !OriginalFaces({Indices.GetData(),size_t(Indices.Num())})) return {};
    const auto Transform=Island.GetActorTransform();
    return Snapshot::Capture(*Source,Live,Masks,[&](int K)->std::optional<Anchor>
    {
        const auto& P=Part.ProcVertexBuffer[K];
        const FVector Point=Transform.TransformPosition(P.Position);
        const auto Q=Confluence::At(Island,Point);
        if (Q.World!=Island.WorldId || Q.Body==Confluence::EBody::Outside ||
            !(FMath::Abs(Q.BedM*100.-Point.Z)<.0001) || P.Tangent.bFlipTangentY) return {};
        const auto& T=P.Tangent.TangentX;
        return Anchor{{P.Position.X*.01,P.Position.Y*.01,P.Position.Z*.01},
            {P.Normal.X,P.Normal.Y,P.Normal.Z},{T.X,T.Y,T.Z},
            {double(P.Color.R),double(P.Color.G),double(P.Color.B),double(P.Color.A),
             P.UV0.X,P.UV0.Y,P.UV1.X,P.UV1.Y,P.UV2.X,P.UV2.Y,P.UV3.X,P.UV3.Y},
            Q.Body==Confluence::EBody::Dry && Q.DepthM==0.};
    });
}

// Only Snapshot::Build runs off thread. Call once on the game thread with
// a freshly resolved grant. Retain in Generated and remove before any
// invalidation of that grant, including changes to the bound ground MID.
inline UProceduralMeshComponent* Install(AIsland& Island,UGenesisTerrain& Surface,
                                        const Grant& Live,const Skin& Result)
{
    if (!Result.Current(Live)) return nullptr;
    auto* Mid=ParentMaterial(Island,Surface,Live);
    if (!Mid) return nullptr;
    const double Start=FPlatformTime::Seconds();
    FProcMeshSection Section;
    Section.bEnableCollision=false;
    Section.ProcVertexBuffer.SetNum(int32(Result.Points.size()));
    Section.ProcIndexBuffer.Reserve(int32(Result.Faces.size()));
    for (int I:Result.Faces) Section.ProcIndexBuffer.Add(uint32(I));
    for (int32 I=0;I<Section.ProcVertexBuffer.Num();++I)
    {
        const auto& V=Result.Points[I];
        auto& P=Section.ProcVertexBuffer[I];
        P.Position=FVector(100.*V.Position.X,100.*V.Position.Y,100.*V.Position.Z);
        Section.SectionLocalBox+=P.Position;
        P.Normal=FVector(V.Normal.X,V.Normal.Y,V.Normal.Z);
        P.Tangent=FProcMeshTangent(FVector(V.Tangent.X,V.Tangent.Y,V.Tangent.Z),false);
        const auto& F=V.Field;
        P.UV0=FVector2D(F[4],F[5]);
        P.UV1=FVector2D(F[6],F[7]);
        P.UV2=FVector2D(F[8],F[9]);
        P.UV3=FVector2D(F[10],F[11]);
        const auto Byte=[&](int J){return uint8(FMath::RoundToInt(F[J]));};
        P.Color=FColor(Byte(0),Byte(1),Byte(2),Byte(3));
    }
    const double Staged=FPlatformTime::Seconds();
    auto* Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(&Surface);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->SetMaterial(0,Mid);
    Mesh->SetProcMeshSection(0,Section);
    const double Submitted=FPlatformTime::Seconds();
    Mesh->RegisterComponent();
    if (!Mesh->IsRegistered()) { Mesh->DestroyComponent(); return nullptr; }
    const double Ready=FPlatformTime::Seconds();
    UE_LOG(LogTemp,Display,TEXT("TERRA COVE ledge halo=%d points=%d faces=%d stage_B=%llu stage_ms=%.3f section_ms=%.3f register_ms=%.3f"),
        int(Live.KeepSurveyHalo),Section.ProcVertexBuffer.Num(),Section.ProcIndexBuffer.Num()/3,
        uint64(Section.ProcVertexBuffer.GetAllocatedSize()+Section.ProcIndexBuffer.GetAllocatedSize()),
        1000.*(Staged-Start),1000.*(Submitted-Staged),1000.*(Ready-Submitted));
    return Mesh;
}
}
#endif
