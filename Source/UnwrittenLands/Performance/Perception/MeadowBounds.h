#pragma once
#include "CoreMinimal.h"
#if UE_BUILD_DEVELOPMENT
#include "MeadowTrace.h"
#include "../../Horizon.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "SceneView.h"

namespace Unwritten::Perception
{
// Same game-thread bounds for O00 paired PIE and the local Wayfinder trial.
// No per-instance walks or GPU queries. Input matrix uses world centimetres.
inline bool CountMeadowBounds(const AIsland* Land, const FSceneView& V, FMeadowRow& Row)
{
    check(IsInGameThread());
    if (!IsValid(Land) || !Land->Ready || !IsValid(Land->Grass.Get()) ||
        Land->GetComponents().Num()>int32(FMeadowTrace::ComponentLimit)) return false;
    const auto Metres=[](const FVector& P){ return FPoint{P.X*.01,P.Y*.01,P.Z*.01}; };
    const auto& Clip=V.ViewMatrices.GetWorldToClip();
    FProjection::FMatrix Matrix{};
    for (int32 R=0;R<4;++R)
        for (int32 C=0;C<4;++C)
            Matrix[R][C]=Clip.M[R][C]*(R==3 ? 1. : 100.);
    const auto Camera=FProjection::From(Matrix);
    for (UActorComponent* Part:Land->GetComponents())
    {
        if (!IsValid(Part) || !Part->IsRegistered()) continue;
        const auto* Batch=Cast<UHierarchicalInstancedStaticMeshComponent>(Part);
        if (!Batch || Batch->GetStaticMesh()!=Land->Grass.Get()) continue;
        const int32 Population=Batch->GetInstanceCount();
        if (Population<0) return false;
        if (Population==0) continue;
        const auto& Box=Batch->GetBounds();
        Row.Add(Camera,{Metres(Box.Origin),Metres(Box.BoxExtent),
                Box.SphereRadius>0. ? double(Land->GrassWindClearance)*.01 : -1.},uint32(Population));
    }
    return true;
}
}
#endif
