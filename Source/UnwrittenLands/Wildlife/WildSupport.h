#pragma once

// Included only by WildShelter.cpp in the private post-plant editor route.
// Probe the installed ground under the exact volume of the BrushRefuge
// study. This can fail evidence but cannot admit, move or hide a resident.
namespace Wilds::Warren
{
inline bool InspectSupport(const AIsland& Land,const FTransform& Expected,
                           UInstancedStaticMeshComponent& Arch,int32 Item,uint32 Key,
                           uint64 Event,uint64 Parent,uint64 Generation,const TCHAR* View,int32* StudyFace=nullptr)
{
    if (Key!=2712963596u || Event!=10167019767438754ull || Parent!=876188467258ull ||
        Land.Digest!=0x845b1ddbu || !Generation || !Land.GetWorld()) return false;
    const auto& Map=Land.GetActorTransform();
    FTransform Actual;
    if (!Arch.GetInstanceTransform(Item,Actual,true) || !Actual.IsValid() ||
        !Map.GetScale3D().Equals(FVector::OneVector,.000001) ||
        !Map.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector,.000001)) return false;

    // This is a test reference, never a placement or movement instruction.
    const FVector Origin(-29931.60948483646,23823.90068349247,835.9027546285137);
    const FVector Up=FVector(.020,-.095,1.).GetSafeNormal();
    const FVector Nose(.5908835846268512,-.806756834131898,0.);
    const FVector Along=FVector(Nose.X,Nose.Y,-.020*Nose.X+.095*Nose.Y).GetSafeNormal();
    const FTransform Study(FRotationMatrix::MakeFromXZ(Along,Up).ToQuat(),Origin);
    const FTransform Target=Study*Map;
    constexpr double ErrorCm=.005;
    double Mount=0.,Bed=0.,Physics=0.;
    int32 Face=INDEX_NONE;
    UGenesisTerrain* Surface=nullptr;
    FCollisionQueryParams Params;
    Params.bTraceComplex=true;
    Params.bReturnFaceIndex=true;
    const FCollisionObjectQueryParams Static(ECC_WorldStatic);
    int32 Samples=0;
    for (double X:{-75.,0.,87.})
        for (double Y:{-24.,0.,24.})
        {
            const FVector Offset(X,Y,0.);
            const FVector P=Target.TransformPosition(Offset);
            // Bound rigid map drift throughout the box by its corners.
            for (double Z:{0.,50.})
            {
                const FVector Q(X,Y,Z);
                const FVector Ref=Target.TransformPosition(Q);
                Mount=FMath::Max3(Mount,FVector::Dist(Ref,Expected.TransformPosition(Q)),
                                  FVector::Dist(Ref,Actual.TransformPosition(Q)));
            }
            double Z;
            if (!Land.FloorAt(P,Z) || !FMath::IsFinite(Z)) return false;
            Bed=FMath::Max(Bed,FMath::Abs(Z-Study.TransformPosition(Offset).Z));
            FHitResult Hit;
            const FVector Ray(0.,0.,6.);
            if (!Land.GetWorld()->LineTraceSingleByObjectType(Hit,P+Ray,P-Ray,Static,Params) ||
                Hit.bStartPenetrating || Hit.FaceIndex<0 || Hit.ImpactPoint.ContainsNaN()) return false;
            if (!Surface)
            {
                Surface=Cast<UGenesisTerrain>(Hit.GetComponent());
                Face=Hit.FaceIndex;
                if (!IsValid(Surface) || Surface->GetOwner()!=&Land || !Surface->IsRegistered() ||
                    !Surface->IsQueryCollisionEnabled() || !Surface->IsPhysicsStateCreated() ||
                    Surface->GeometryKey.IsEmpty() || Surface->GetNumSections()!=1) return false;
                // A remapped or unavailable collision face is inconclusive.
                // Verify the three actual provider vertices as well as its hit.
                const auto* Sheet=Surface->GetProcMeshSection(0);
                if (!Sheet || !Sheet->bEnableCollision || Face>=Sheet->ProcIndexBuffer.Num()/3) return false;
                const FVector Corners[]={FVector(-30000.,23600.,816.),
                    FVector(-29600.,23600.,808.),FVector(-30000.,24000.,854.)};
                unsigned Seen=0;
                for (int32 I=0;I<3;++I)
                {
                    const uint32 Index=Sheet->ProcIndexBuffer[3*Face+I];
                    if (Index>=uint32(Sheet->ProcVertexBuffer.Num())) return false;
                    const auto Vertex=Surface->GetComponentTransform().TransformPosition(
                        Sheet->ProcVertexBuffer[Index].Position);
                    for (int32 J=0;J<3;++J)
                        if (FVector::Dist(Vertex,Map.TransformPosition(Corners[J]))<=ErrorCm) Seen|=1u<<J;
                }
                if (Seen!=7u) return false;
            }
            if (Hit.GetComponent()!=Surface || Hit.FaceIndex!=Face) return false;
            Physics=FMath::Max(Physics,FVector::Dist(P,Hit.ImpactPoint));
            ++Samples;
        }
    if (!Surface) return false;
    const bool Good=Samples==9 && FMath::Max3(Bed,Physics,Mount)<=ErrorCm;
    // Preflight before drawing. Never count this as a visit or an eye.
    if (StudyFace)
    {
        *StudyFace=Face;
        return Good;
    }
    UE_LOG(LogTemp,Display,TEXT("WILDS_SUPPORT view=%s key=%u generation=%llu event=%llu tree=%llu instance=%d surface=%u face=%d probes=%d mount_cm=%.7f floor_cm=%.7f collision_cm=%.7f ok=%d"),
        View,Key,Generation,Event,Parent,Item,uint32(Surface->GetUniqueID()),Face,Samples,Mount,Bed,Physics,int32(Good));
    return Good;
}
}
