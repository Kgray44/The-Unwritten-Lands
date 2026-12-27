#pragma once
#include "CoreMinimal.h"
class UWorld;
namespace WildwoodStudio::HanamiAggregateVisual {
bool Scope();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Exact canonical fixed-Lit capture. No actual color or visibility mutation.
// Begin may decline a geometric opportunity without altering the ordinary capture.
void Begin(UWorld&,int32 Station,int32 View,FVector Eye,FVector Direction,double Fov);
bool Poll(const FString& LitFile,uint64 RequestFrame);
void Cancel();
bool Exclusive(UWorld&);
bool Active();
#endif
}
