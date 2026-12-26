#pragma once
#include "CoreMinimal.h"
class UWorld;
namespace WildwoodStudio {
// Returns current registered A-form source proof; unknown support never
// claims clearance. SafeCm is positive only for an admissible swept segment.
bool HanamiKnownWoodCameraClamp(UWorld& World,const FVector& Start,const FVector& End,double ProbeRadiusCm,double& SafeCm);
}
