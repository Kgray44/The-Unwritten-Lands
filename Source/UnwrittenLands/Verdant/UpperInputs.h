#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

namespace Verdant::Wildwood
{
// Only copied for the isolated Palmate survey. Channel and rock bounds
// come from the same input used to admit the original stems.
struct FUpperInputs
{
    using FBatch=UHierarchicalInstancedStaticMeshComponent;
    FGuid World;
    uint64 Identity=0;
    TMap<FIntPoint,TArray<FVector>> Holds;
    TArray<TPair<uint64,uint32>> Order;
    struct FSource
    {
        TWeakObjectPtr<FBatch> Component;
        TWeakObjectPtr<UStaticMesh> Mesh;
        TWeakObjectPtr<UMaterialInterface> Material;
    };
    TMap<uint32,FSource> Draws;

    bool Clear(double X,double Y,double R) const
    {
        // The largest expanded head can meet a rock across two 16 m cells.
        const int U=FMath::FloorToInt(X/16.),V=FMath::FloorToInt(Y/16.);
        for (int J=V-2;J<=V+2;++J)
        for (int I=U-2;I<=U+2;++I)
            if (const auto* Group=Holds.Find(FIntPoint(I,J)))
                for (const FVector& P:*Group)
                    if (FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<=FMath::Square(R+P.Z)) return false;
        // Retain the original arrival, approach and turn as open columns.
        return FMath::Square(X)+FMath::Square(Y)>FMath::Square(6.71+R) &&
            !(X>=-R && X<=68.+R && FMath::Abs(Y)<=3.55+R) &&
            !(X>=43.-R && X<=61.+R && Y>=-R && Y<=7.+R);
    }
};
}
#endif
