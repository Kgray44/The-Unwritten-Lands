#pragma once

namespace Radiance
{
// All luminances are scene-linear, prior to the display transform. Fractions
// describe sample coverage, including the sky and foreground silhouettes.
struct FForestReading
{
    uint64 Frame=0;
    float Pre=0, Low=0, Mid=0, High=0, Ground=0, Centre=0;
    float Dark=0, Open=0, Lit=0;
    float ReferenceRatio=0,ReferenceMean=0,ReferenceHigh=0,ReferenceGround=0,ReferenceCentre=0,ReferenceDark=0,ReferenceOpen=0,ReferenceLit=0;
    FVector Eye=FVector::ZeroVector;
    FVector Aim=FVector::ZeroVector;
};
}
