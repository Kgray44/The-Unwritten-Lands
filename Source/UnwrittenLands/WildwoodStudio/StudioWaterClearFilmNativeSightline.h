#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "StudioWaterClearFilmSightline.h"
class AIsland;
class AActor;
namespace WildwoodStudio::ClearFilmNativeSightline
{
struct FView
{
    ClearFilmSightline::View Source;
    FVector Seat=FVector::ZeroVector,Eye=FVector::ZeroVector,Surface=FVector::ZeroVector,Bed=FVector::ZeroVector;
    bool Submerged=false;
};
bool Scope(const AIsland& Owner);
bool Plan(const AIsland& Owner,TArray<FView>& Out);
bool Validate(const AIsland& Owner,const AActor& Walker,const FView& Candidate,int32 ViewIndex);
}
#endif
