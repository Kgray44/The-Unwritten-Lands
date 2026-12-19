#pragma once
#include "CoreMinimal.h"
#include "Wash.h"

class AIsland;
struct FCoastalWater;

namespace Verdant::Zephyr
{
// One per existing local USpindrift batch. No component or object references.
struct FWash
{
    Wading::Trail Trail;
    bool Active() const {return Trail.Live!=0;}
    unsigned Contact(double Time,int32 Side,FVector At,FVector Limb,FVector Body,double ImpactCmS,
                     double Depth,double Weight,double Wet,const FCoastalWater& Water);

    // Add to remaining spray quads after the normal Spindrift pass. Count is
    // the current vertex count. All values except Wind are in cm and seconds.
    Wading::Report Draw(const AIsland& Island,double Time,double Delta,FVector Eye,FVector Forward,
                        FVector Right,FVector Wind,float Light,const FTransform& Transform,
                        TArray<FVector>& Positions,TArray<FColor>& Colors,int32& Count);
};
}
