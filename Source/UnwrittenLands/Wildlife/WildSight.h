#pragma once
#include <array>

// Optional private evidence. This reads registered render geometry through
// Relics only. No stream requests, LOD changes or per-frame visibility work.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#if __has_include("../Verdant/Relics/InstalledWindfallUE.h")
#include "../Verdant/Relics/InstalledWindfallUE.h"
#endif

namespace Wilds::Warren
{
inline bool InspectOptics(UWorld& World,UInstancedStaticMeshComponent& Component,int32 Instance,
    const TCHAR* Label,uint32 Key,uint64 Generation,uint64 Event,FVector Eye,
    const std::array<FVector,18>& Targets,uint32 Physical,uint32 Clear)
{
#if __has_include("../Verdant/Relics/InstalledWindfallUE.h")
    FTransform Actual;
    if (Instance<0 || Instance>=Component.GetInstanceCount() || Component.GetWorld()!=&World ||
        !Component.IsVisible() || !Component.GetInstanceTransform(Instance,Actual,true) ||
        !Actual.IsValid() || !Actual.GetScale3D().Equals(FVector::OneVector,.0001)) return false;
    // Optional paired-build evidence. Never infer or activate a revision
    // from the probe itself. Compare the prepared mesh on the actual item.
#if __has_include("../Verdant/Relics/Rib3303.h")
    if (FParse::Param(FCommandLine::Get(),TEXT("WarrenRib")))
    {
        const UStaticMesh* Wood=Component.GetStaticMesh();
        if (!IsValid(Wood) || Wood->GetPathName()!=Verdant::Relics::Bodies::Path(454u)) return false;
        UE_LOG(LogTemp,Display,TEXT("WILDS_RIB view=%s key=%u generation=%llu event=%llu instance=%d revision=%u asset=%s"),
            Label,Key,Generation,Event,Instance,Verdant::Relics::Bodies::Trial3303::Revision,*Wood->GetPathName());
    }
#endif
    const FVector Start=Actual.InverseTransformPosition(Eye);
    std::array<FVector,18> Ends;
    for (unsigned I=0;I<Ends.size();++I)
        Ends[I]=Actual.InverseTransformPosition(Targets[I]);
    // One independent rib diagnostic from the 454 chamber. This is NOT
    // an eye ray or a test of the unrelated 451 fallen tree.
    const FVector SideFrom(52.,0.,15.),SideTo(52.,65.,15.);
    FHitResult Hit;
    const bool Rib=World.LineTraceSingleByObjectType(Hit,Actual.TransformPosition(SideFrom),
        Actual.TransformPosition(SideTo),FCollisionObjectQueryParams(ECC_WorldStatic)) &&
        Hit.GetComponent()==&Component && Hit.Item==Instance && !Hit.bStartPenetrating;
    const double SideCm=Rib?double(Hit.Distance):-1.;
    for (int32 Tier=0;Tier<4;++Tier)
    {
        uint32 Faces=0,Mask=0;
        double Nearest=-1.;
        const bool Read=Verdant::Relics::NurseLog::Installed::Faces(Component.GetStaticMesh(),Tier,
            [&](const auto& Face)
            {
                ++Faces;
                const auto Cut=[&](const FVector& A,const FVector& B,FVector& Point)
                {
                    FVector Normal;
                    return FMath::SegmentTriangleIntersection(A,B,Face[0],Face[1],Face[2],Point,Normal) ||
                           FMath::SegmentTriangleIntersection(A,B,Face[2],Face[1],Face[0],Point,Normal);
                };
                FVector At;
                for (unsigned I=0;I<Ends.size();++I)
                    if (!(Mask&(1u<<I)) && Cut(Start,Ends[I],At))
                        Mask|=1u<<I;
                if (Cut(SideFrom,SideTo,At))
                {
                    const double Distance=FVector::Dist(SideFrom,At);
                    if (Nearest<0. || Distance<Nearest) Nearest=Distance;
                }
            });
        if (!Read || !Faces)
        {
            UE_LOG(LogTemp,Display,TEXT("WILDS_OPTICS unavailable=%d key=%u"),Tier,Key);
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("WILDS_OPTICS view=%s key=%u generation=%llu event=%llu instance=%d tier=%d faces=%u physical=%u clear=%u mesh=%u rib_cm=%.5f mesh_cm=%.5f"),
            Label,Key,Generation,Event,Instance,Tier,Faces,Physical,Clear,Mask,SideCm,Nearest);
    }
    return true;
#else
    UE_LOG(LogTemp,Display,TEXT("WILDS_OPTICS unavailable=Relics key=%u"),Key);
    return false;
#endif
}
}
#endif
