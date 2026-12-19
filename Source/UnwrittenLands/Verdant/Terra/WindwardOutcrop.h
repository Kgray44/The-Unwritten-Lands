#pragma once
#include "../../Horizon.h"
#include "../../Hydrology/WaterQuery.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Outcrop.h"

namespace Terra
{
// Core calls once after Ready on the game thread. Supply the existing
// Landscape M_LittoralBeds (or its wet MID), never load an asset here.
// Living Landscape owns the returned component and destroys it in Clear.
inline UProceduralMeshComponent* InstallOutcrop(AIsland& Island,UMaterialInterface* Stone,bool bCleared,
                                                const TArray<FVector>& Exclusions={})
{
    if (!IsInGameThread() || !bCleared || !Island.Ready || !IsValid(Stone) ||
        !Island.GetWorld() || !Island.GetWorld()->IsGameWorld() || Island.GetNetMode()!=NM_Standalone ||
        !Island.GetRootComponent() || !Island.WorldId.IsValid()) return nullptr;
    const double Start=FPlatformTime::Seconds();
    if (Exclusions.Num()>Outcrop::MaxExclusions) return nullptr;
    std::array<Outcrop::Disk,Outcrop::MaxExclusions> Local;
    for (int32 I=0;I<Exclusions.Num();++I)
    {
        const auto& C=Exclusions[I];
        Local[I]={C.X,C.Y,C.Z}; // island-local metres (centre x,y and radius)
    }
    const auto& R=Island.Recipe;
    const auto Transform=Island.GetActorTransform();
    Outcrop::Support Ground;
    const auto Skin=Outcrop::Build({uint32(R.Seed),R.Radius,R.Relief},R.Version,Island.Digest,bCleared,
        [&](double X,double Y,double& Z)
        {
            const FVector Point=Transform.TransformPosition(FVector(X*100.,Y*100.,0.));
            const auto Q=Confluence::At(Island,Point);
            if (Q.Body!=Confluence::EBody::Dry || Q.World!=Island.WorldId) return false;
            Z=.01*Transform.InverseTransformPosition(FVector(Point.X,Point.Y,Q.BedM*100.)).Z;
            return true;
        },std::span<const Outcrop::Disk>(Local.data(),size_t(Exclusions.Num())),&Ground);
    if (Skin.Faces.empty()) return nullptr;
    const double Geometry=FPlatformTime::Seconds();
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Color;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Faces;
    const int32 Count=int32(Skin.Points.size());
    P.Reserve(Count); N.Reserve(Count); UV.Reserve(Count);
    Color.Reserve(Count); Tangents.Reserve(Count);
    Faces.Append(Skin.Faces.data(),int32(Skin.Faces.size()));
    for (const auto& V:Skin.Points)
    {
        P.Emplace(V.X*100.,V.Y*100.,V.Z*100.);
        Color.Emplace(V.R,V.G,V.B,V.Coverage);
        UV.Emplace(V.X,V.Y);
    }
    for (int32 I=0;I<Count;++I)
    {
        constexpr int32 W=Outcrop::W;
        const FVector DX=P[I+(I%W<W-1)]-P[I-(I%W>0)];
        const FVector DY=P[I+W*(I+W<Count)]-P[I-W*(I>=W)];
        const auto& V=Skin.Points[I];
        const auto Base=Ground.At(V.X,V.Y);
        const FVector Normal(Base.Normal.X,Base.Normal.Y,Base.Normal.Z);
        const FVector Tangent(Base.Tangent.X,Base.Tangent.Y,Base.Tangent.Z);
        const double Weight=V.Coverage;
        N.Add((Normal+((DX^DY).GetSafeNormal()-Normal)*Weight).GetSafeNormal());
        Tangents.Emplace((Tangent+(DX.GetSafeNormal()-Tangent)*Weight).GetSafeNormal(),false);
    }
    const double Prepared=FPlatformTime::Seconds();
    auto* Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(Island.GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->SetMaterial(0,Stone);
    Mesh->CreateMeshSection_LinearColor(0,P,Faces,N,UV,{},{},{},Color,Tangents,false,false);
    const double Section=FPlatformTime::Seconds();
    Mesh->RegisterComponent();
    if (!Mesh->IsRegistered()) { Mesh->DestroyComponent(); return nullptr; }
    UE_LOG(LogTemp,Display,TEXT("TERRA V05 digest=%08x exclusions=%d verts=%d tris=%d generation_ms=%.3f staging_ms=%.3f section_ms=%.3f register_ms=%.3f"),
        Island.Digest,Exclusions.Num(),Count,Faces.Num()/3,1000.*(Geometry-Start),1000.*(Prepared-Geometry),
        1000.*(Section-Prepared),1000.*(FPlatformTime::Seconds()-Section));
    return Mesh;
}
}
