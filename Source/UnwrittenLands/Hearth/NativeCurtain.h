#pragma once

#include "Curtain.h"
#include "../Homestead/Homestead.h"
#include "ProceduralMeshComponent.h"

namespace Hearth
{
// An owner-provided section on the actual window. Rebuild on a changed
// accepted fitting or LOD, never on the HUD tick. Use Tailor's admitted
// material. The mount owns component lifetime across Homestead::Refresh.
inline bool DressWindow(const UHomestead& Homes,const Links<FGuid>& Room,const Setting& Accepted,
                        AHomeAssembly& Window,UProceduralMeshComponent& Mesh,
                        UMaterialInterface* Fabric,const Panel& Prepared)
{
    if (!IsInGameThread() || !Prepared.Current(Room,Homes.State(),Accepted) ||
        Window.Piece!=*Homes.State().Find(Room.Window) || Window.GetWorld()!=Homes.GetWorld() ||
        Mesh.GetOwner()!=&Window ||
        Mesh.GetAttachParent()!=Window.GetRootComponent() || Window.Piece.Kind!=EHomeKind::Window ||
        !Mesh.GetRelativeTransform().Equals(FTransform::Identity) || !IsValid(Fabric) ||
        Window.GetNetMode()==NM_DedicatedServer) return false;
    const auto& Cloth=Prepared.Samples;
    TArray<FVector> V,Normals;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;
    const int32 Count=int32(Cloth.size());
    V.Reserve(2*Count);
    Normals.Reserve(2*Count);
    Tangents.Reserve(2*Count);
    UV.Reserve(2*Count);
    Indices.Reserve(Across*Down*12);
    for (int Face=0;Face<2;++Face)
    {
        auto PointAt=[&](int I){ const auto& P=Cloth[I]; return FVector(P.X,P.Y,P.Z); };
        for (int I=0;I<Count;++I)
        {
            const int X=I%(Across+1),Y=I/(Across+1);
            const FVector Along=PointAt(I+(X<Across))-PointAt(I-(X>0));
            const FVector Drop=PointAt(I+(Y<Down ? Across+1 : 0))-PointAt(I-(Y>0 ? Across+1 : 0));
            const FVector N=FVector::CrossProduct(Along,Drop).GetSafeNormal();
            if (N.ContainsNaN() || N.IsNearlyZero()) return false;
            V.Add(PointAt(I));
            Normals.Add(Face ? -N : N);
            const bool Reversed=Cloth[0].U>Cloth[Across].U;
            Tangents.Emplace((Reversed ? -Along : Along).GetSafeNormal(),Reversed!=(Face!=0));
            UV.Emplace(Cloth[I].U,Cloth[I].V);
            if (X==Across || Y==Down) continue;
            const int32 A=Face*Count+I, B=A+1, C=A+Across+1, D=C+1;
            // Unreal uses clockwise front faces. Retain the opposite side
            // for the walk back to the mill from the stream.
            if (Face) Indices.Append({A,B,C,B,D,C});
            else Indices.Append({A,C,B,B,C,D});
        }
    }
    Mesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh.SetCanEverAffectNavigation(false);
    Mesh.CreateMeshSection(0,V,Indices,Normals,UV,TArray<FColor>{},Tangents,false);
    Mesh.SetMaterial(0,Fabric);
    return Mesh.GetProcMeshSection(0)!=nullptr;
}
}
