#pragma once
#include "CoreMinimal.h"
class UWorld;
namespace WildwoodStudio {
// Returns current registered A-form source proof; unknown support never
// claims clearance. SafeCm is positive only for an admissible swept segment.
// Optional explicit source status. A false legacy result still means either
// unknown, clear, or no admissible camera length; never infer clearance from it.
struct FHanamiKnownWoodCameraWitness {
 bool Complete=false,KnownHit=false,StartsInside=false,UpperEnvelope=false;
 bool GroundValid=false,CompressionEligible=false,RejectedBelowBodyMinimum=false;
 unsigned ActualTrees=0;double GroundCm=0.,CompressionFraction=1.,KnownFraction=1.,RejectedSafeCm=0.;
};
bool HanamiKnownWoodCameraClamp(UWorld& World,const FVector& Start,const FVector& End,double ProbeRadiusCm,double& SafeCm,FHanamiKnownWoodCameraWitness* Witness=nullptr);
}
