#pragma once
#include "../../Horizon.h"
#include "../../Hydrology/WaterQuery.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NorthFace.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT

namespace Terra
{
// Opt in separately on the game thread after the final accepted Scarp
// and before Living Landscape clears its root and stone indices. Caller
// supplies the weather-driven MID and retains the component until Clear.
inline UProceduralMeshComponent* InstallNorth(AIsland& Island,UMaterialInstanceDynamic* Stone,bool bCleared,
    const TMap<FIntPoint,FVector2D>& Roots,const TMap<FIntPoint,TArray<FVector>>& RockCells,
    const North::Masks& Scarps)
{
    if (!IsInGameThread() || !bCleared || !Island.Ready || !IsValid(Stone) || !Scarps.Valid() ||
        !Scarps.Count() || !IsValid(Stone->Parent.Get()) ||
        Stone->Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4/MI_Outcrop.MI_Outcrop") ||
        !Island.GetWorld() || !Island.GetWorld()->IsGameWorld() || Island.GetNetMode()!=NM_Standalone ||
        !Island.GetRootComponent() || !Island.WorldId.IsValid() || Island.AuthoredRevision!=1 ||
        Island.Digest!=Outcrop::Windward || Roots.IsEmpty() || RockCells.IsEmpty()) return nullptr;
    const double Start=FPlatformTime::Seconds();
    auto Masks=Scarps;
    for (const auto& Entry:Roots) Masks.Add(Entry.Value.X,Entry.Value.Y,1.);
    const int Trees=Masks.Count()-Scarps.Count();
    for (const auto& Cell:RockCells)
        for (const auto& P:Cell.Value)
        {
            if (!(P.Z>0. && P.Z<=12.)) return nullptr;
            Masks.Add(P.X,P.Y,P.Z+.20);
        }
    if (!Masks.Valid()) return nullptr;
    const double Gathered=FPlatformTime::Seconds();
    const auto& R=Island.Recipe;
    const auto Transform=Island.GetActorTransform();
    North::Support Base;
    const auto Skin=North::Build({uint32(R.Seed),R.Radius,R.Relief},R.Version,Island.Digest,
        Island.AuthoredRevision,bCleared,Masks,[&](double X,double Y,double& Z)
        {
            const auto P=Transform.TransformPosition(FVector(X*100.,Y*100.,0.));
            const auto Q=Confluence::At(Island,P);
            if (Q.Body!=Confluence::EBody::Dry || Q.World!=Island.WorldId || Q.DepthM!=0.) return false;
            Z=.01*Transform.InverseTransformPosition(FVector(P.X,P.Y,Q.BedM*100.)).Z;
            return true;
        },Base);
    if (Skin.Faces.empty()) return nullptr;
    const double Built=FPlatformTime::Seconds();
    // Preserve full-lattice neighbours for shading but upload only used
    // vertices. The map is local to this installation and has no save ID.
    TArray<int32> Remap;
    Remap.Init(INDEX_NONE,int32(Skin.Points.size()));
    int32 Count=0;
    for (int32 I:Skin.Faces) if (Remap[I]==INDEX_NONE) Remap[I]=Count++;
    FProcMeshSection Section;
    Section.bEnableCollision=false;
    Section.ProcVertexBuffer.SetNum(Count);
    Section.ProcIndexBuffer.Reserve(int32(Skin.Faces.size()));
    for (int32 I:Skin.Faces) Section.ProcIndexBuffer.Add(uint32(Remap[I]));
    const auto Position=[&](int32 I)
    {
        const auto& V=Skin.Points[I];
        return FVector(V.X*100.,V.Y*100.,V.Z*100.);
    };
    for (int32 I=0;I<Remap.Num();++I)
    {
        if (Remap[I]==INDEX_NONE) continue;
        constexpr int32 W=North::W;
        const auto& V=Skin.Points[I];
        auto& P=Section.ProcVertexBuffer[Remap[I]];
        P.Position=Position(I);
        Section.SectionLocalBox+=P.Position;
        const FVector DX=Position(I+(I%W<W-1))-Position(I-(I%W>0));
        const FVector DY=Position(I+W*(I+W<Remap.Num()))-Position(I-W*(I>=W));
        const auto Frame=Base.At(V.X,V.Y);
        const FVector Normal(Frame.Normal.X,Frame.Normal.Y,Frame.Normal.Z);
        const FVector Tangent(Frame.Tangent.X,Frame.Tangent.Y,Frame.Tangent.Z);
        const double Weight=V.Coverage;
        P.Normal=(Normal+((DX^DY).GetSafeNormal()-Normal)*Weight).GetSafeNormal();
        P.Tangent=FProcMeshTangent((Tangent+(DX.GetSafeNormal()-Tangent)*Weight).GetSafeNormal(),false);
        P.UV0=FVector2D(V.X,V.Y);
        P.UV1=FVector2D::ZeroVector;
        P.Color=FLinearColor(V.R,V.G,V.B,V.Coverage).ToFColor(false);
    }
    const double Prepared=FPlatformTime::Seconds();
    auto* Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(Island.GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->SetMaterial(0,Stone);
    Mesh->SetProcMeshSection(0,Section);
    const double Submitted=FPlatformTime::Seconds();
    Mesh->RegisterComponent();
    if (!Mesh->IsRegistered()) { Mesh->DestroyComponent(); return nullptr; }
    const double Ready=FPlatformTime::Seconds();
    UE_LOG(LogTemp,Display,TEXT("TERRA V01-north digest=%08x scarps=%d trees=%d rocks=%d verts=%d tris=%d stage_B=%llu mask_ms=%.3f generation_ms=%.3f staging_ms=%.3f section_ms=%.3f register_ms=%.3f"),
        Island.Digest,Scarps.Count(),Trees,Masks.Count()-Scarps.Count()-Trees,Count,int32(Skin.Faces.size()/3),
        uint64(Section.ProcVertexBuffer.GetAllocatedSize()+Section.ProcIndexBuffer.GetAllocatedSize()+Remap.GetAllocatedSize()),
        1000.*(Gathered-Start),1000.*(Built-Gathered),1000.*(Prepared-Built),1000.*(Submitted-Prepared),1000.*(Ready-Submitted));
    return Mesh;
}
}
#endif
