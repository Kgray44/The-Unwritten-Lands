#pragma once

#include "Fitting.h"
#include "../Kestrel/KestrelPractice.h"
#include "GameFramework/Character.h"

namespace Tailor
{
// Sample a worn ground rig at a fitting decision. Reuse caller scratch.
// Kestrel withholds the ground mount during pilot override. Never pass a
// cached ground sample as a flight sweep or as a proposed alternate route.
inline std::optional<ShoulderBands> WornHarness(const UKestrelPractice& Rig,
    const ACharacter& Wearer,const FTransform& Shoulder,TArray<FVector>& Scratch)
{
    FTransform Mount;
    if (!IsInGameThread() || Rig.GetOwner()!=&Wearer || !Shoulder.IsValid() ||
        !Rig.ProbeWornMount(Mount) || !Rig.ProbeStrapVertices(Scratch)) return {};
    const auto& Root=Wearer.GetActorTransform();
    return SampleHarness(Scratch.Num(),[&](std::size_t Index)
    {
        const auto World=Root.TransformPosition(Mount.TransformPosition(Scratch[int32(Index)]));
        const auto V=Shoulder.InverseTransformPosition(World);
        return ExplorerDrape::Point{float(V.X),float(V.Y),float(V.Z)};
    });
}
}
