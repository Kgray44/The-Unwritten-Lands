#pragma once

#include "ProceduralMeshComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SubmittedShape.h"
#include "TemporalVelocityState.h"
#include "UObject/ObjectKey.h"

class SWindow;

namespace Radiance
{
constexpr int32 MaxTracks = 12;
constexpr int32 MaxFrames = 3200;

struct FSource
{
    TWeakObjectPtr<const UProceduralMeshComponent> Mesh;
    int32 Section = 0;
    int32 Vertex = 0;
    uint32 Generation = 0;
    int32 Vertices = 0;
    int32 Indices = 0;
    bool bPendingReset = false;
};

// No mutable component, scene proxy or borrowed array crosses the thread boundary.
struct FPoint
{
    FName Tag;
    uint32 Generation;
    int32 Vertex;
    FTransform Transform;
    FVector Local;
    FVector Anchor;
    TSubmittedShape<FVector, 8> Shape;
    TSubmittedShape<FVector, 3> Hem;
    FIntVector Triangle;
    FObjectKey Component;
    float ScreenTime;
    bool bRequested;
    bool bBound;
    bool bReset;
    bool bInvalidUV;
    bool bRing;
    bool bHem;
};

struct FSubmission
{
    uint64 Frame = MAX_uint64;
    TArray<FPoint> Points;
    const SWindow* Window = nullptr; // identity comparison only
    int32 Dynamic = -1;
    int32 WindowMode = -1;
    float Dpi = -1;
    double Time = 0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool bLight = false;
    bool bWetSites = false;
    bool bWireSites = false;
    TemporalVelocity::FPhase VelocityPhase;
#endif
};

inline bool Sample(FSource& Source, FName Tag, FPoint& Out, uint32& Serial)
{
    const auto* Mesh = Source.Mesh.Get();
    if (!Mesh || !Mesh->IsRegistered() || !Mesh->IsVisible() || Mesh->bHiddenInGame ||
        Mesh->bOwnerNoSee || !Mesh->IsMeshSectionVisible(Source.Section)) return false;
    // UE 5.9 exposes only a mutable section getter. Never modify or retain it.
    const auto* Section = const_cast<UProceduralMeshComponent*>(Mesh)->GetProcMeshSection(Source.Section);
    if (!Section) return false;
    const auto& Vertices = Section->ProcVertexBuffer;
    const auto& Indices = Section->ProcIndexBuffer;
    const int32 K = Source.Vertex;
    if (!Vertices.IsValidIndex(K)) return false;
    if (Source.Vertices != Vertices.Num() || Source.Indices != Indices.Num())
    {
        Source.Generation = ++Serial;
        Source.Vertices = Vertices.Num();
        Source.Indices = Indices.Num();
    }
    Out.Tag = Tag;
    Out.Vertex = K;
    Out.Generation = Source.Generation;
    Out.Transform = Mesh->GetComponentTransform();
    Out.Anchor = FVector(Vertices[K].Position);
    Out.Local = Out.Anchor;
    Out.bRing = Tag.GetPlainNameString() == TEXT("Lead");
    Out.bHem = Tag.GetPlainNameString().StartsWith(TEXT("Hem"));
    if (Out.bRing || Out.bHem)
    {
        static const bool Requested = FParse::Param(FCommandLine::Get(), TEXT("RadianceVelocity"));
        static const bool Cape = FParse::Param(FCommandLine::Get(), TEXT("RadianceCapeVelocity"));
        const auto* Material = Mesh->GetMaterial(Source.Section);
        // A fitted cloak has an instance for its dyes. Check its root
        // material on the game thread, never cache the UObject.
        const UMaterialInterface* Root = Out.bHem && Material ? Material->GetMaterial() : Material;
        Out.bRequested = Out.bHem ? Cape : Requested;
        Out.bBound = Root && Root->GetPathName().Equals(Out.bHem ?
            TEXT("/Game/UnwrittenLands/Radiance/M_CapeMotion.M_CapeMotion") :
            TEXT("/Game/UnwrittenLands/Radiance/M_LeadMotion.M_LeadMotion"), ESearchCase::CaseSensitive);
        Out.bReset = Source.bPendingReset;
        Out.Component = FObjectKey(Mesh);
        Out.ScreenTime = Mesh->GetLastRenderTimeOnScreen();
    }
    const auto ReadOffset = [&Out](const FProcMeshVertex& V)
    {
        if (V.UV1.ContainsNaN() || V.UV2.ContainsNaN())
        {
            Out.bInvalidUV = true;
            return FVector::ZeroVector;
        }
        return FVector(V.UV1.X, V.UV1.Y, V.UV2.X);
    };
    if (Out.bRing)
    {
        if (K > Vertices.Num()-8) return false;
        Out.Local = FVector::ZeroVector;
        for (int32 I = 0; I < 8; ++I)
        {
            const auto& V = Vertices[K+I];
            Out.Shape.Local[I] = FVector(V.Position);
            Out.Local += Out.Shape.Local[I] / 8.;
            Out.Shape.Offset[I] = ReadOffset(V);
        }
    }
    else if (Out.bHem)
    {
        // A silhouette vertex alone does not guarantee a covered pixel. Track
        // the same triangle interior as well as the actual material vertex.
        int32 Face = INDEX_NONE;
        for (int32 I = 0; I+2 < Indices.Num(); I += 3)
        {
            if (Indices[I+2] == uint32(K)) { Face = I; break; }
        }
        if (Face == INDEX_NONE || Indices[Face] >= uint32(Vertices.Num()) ||
            Indices[Face+1] >= uint32(Vertices.Num())) return false;
        Out.Triangle = FIntVector(int32(Indices[Face]), int32(Indices[Face+1]), K);
        for (int32 I = 0; I < 3; ++I)
        {
            const auto& V = Vertices[Indices[Face+I]];
            Out.Hem.Local[I] = FVector(V.Position);
            Out.Hem.Offset[I] = ReadOffset(V);
        }
        Out.Local = (Out.Anchor + Out.Hem.Local[0] + Out.Hem.Local[1]) / 3.;
    }
    if (Out.Local.ContainsNaN() || Out.Transform.ContainsNaN()) return false;
    Source.bPendingReset = false;
    return true;
}
}
