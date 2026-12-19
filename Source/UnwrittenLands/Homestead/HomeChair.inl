// Private Chair.patch only. Measure the actual submitted triangles in the
// seat socket frame, independently of the garment's own contact solver.
#include "../Character/ExplorerGear.h"
#include "../Character/ExplorerWardrobe.h"
#include "Collision.h"
#include "ProceduralMeshComponent.h"

namespace HomeChair
{
inline bool Measure(const ACharacter& Walker,int Phase,double Time)
{
    FHomePose Pose;
    const auto* Gear=Walker.FindComponentByClass<UExplorerGear>();
    const auto* Wardrobe=Walker.FindComponentByClass<UExplorerWardrobe>();
    auto* Cloak=Wardrobe ? Wardrobe->Cloak.Get() : nullptr;
    if (!ReadHomePose(Walker,Pose) || Pose.Action!=1 || !Gear || IsValid(Gear->Pack.Get()) ||
        !IsValid(Cloak) || !Cloak->IsRegistered()) return false;
    const auto* Section=Cloak->GetProcMeshSection(0);
    if (!Section || !Section->bSectionVisible || Section->ProcVertexBuffer.IsEmpty() ||
        Section->ProcVertexBuffer.Num()>32768 || Section->ProcIndexBuffer.IsEmpty() ||
        Section->ProcIndexBuffer.Num()>196608 || Section->ProcIndexBuffer.Num()%3) return false;
    TArray<FVector> Points;
    Points.Reserve(Section->ProcVertexBuffer.Num());
    for (const auto& Vertex : Section->ProcVertexBuffer)
    {
        const FVector P=Pose.Anchor.InverseTransformPosition(Cloak->GetComponentTransform().TransformPosition(Vertex.Position));
        if (P.ContainsNaN() || P.GetAbsMax()>500.) return false;
        Points.Add(P);
    }
    // Sink test faces 1 mm into each solid. Contact at the surface is fine.
    // Positions are relative to the 46 cm seat. Include both posts separately.
    const FVector Board(-29,0,28),BoardExtent(2.9,26.4,18.4),PostExtent(3.4,3.4,25.4);
    int BoardHits=0,PostHits=0,SeatHits=0;
    TArray<FVector> Triangle;
    Triangle.SetNum(3);
    for (int I=0;I<Section->ProcIndexBuffer.Num();I+=3)
    {
        for (int J=0;J<3;++J)
        {
            const auto Index=Section->ProcIndexBuffer[I+J];
            if (Index>=uint32(Points.Num())) return false;
            Triangle[J]=Points[int32(Index)];
        }
        if (FSeparatingAxisPointCheck(Triangle,Board,BoardExtent,false).bHit) ++BoardHits;
        for (double Y : {-21.,21.})
            if (FSeparatingAxisPointCheck(Triangle,FVector(-28,Y,21),PostExtent,false).bHit) ++PostHits;
        if (FSeparatingAxisPointCheck(Triangle,FVector(0,0,-3),FVector(31.9,26.9,2.9),false).bHit) ++SeatHits;
    }
    UE_LOG(LogTemp,Display,TEXT("HOME_CLOTH step=%d time=%.4f triangles=%d board=%d posts=%d seat=%d"),
        Phase,Time,Section->ProcIndexBuffer.Num()/3,BoardHits,PostHits,SeatHits);
    // Keep collecting the rest of the route even if cloth clips. The separate
    // evidence reader reports this independently from gaze, travel and saving.
    return true;
}
}
