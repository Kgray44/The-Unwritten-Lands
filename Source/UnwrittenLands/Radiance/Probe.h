#pragma once

#include "ProceduralMeshComponent.h"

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
    FVector Rim[8];
    bool bRing;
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
    if (Out.bRing)
    {
        if (K > Vertices.Num()-8) return false;
        Out.Local = FVector::ZeroVector;
        for (int32 I = 0; I < 8; ++I)
        {
            Out.Rim[I] = FVector(Vertices[K+I].Position);
            Out.Local += Out.Rim[I] / 8.;
        }
    }
    else if (Tag.GetPlainNameString().StartsWith(TEXT("Hem")))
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
        Out.Local = (Out.Anchor + FVector(Vertices[Indices[Face]].Position) +
                     FVector(Vertices[Indices[Face+1]].Position)) / 3.;
    }
    return !Out.Local.ContainsNaN() && !Out.Transform.ContainsNaN();
}
}
