#pragma once
#include "CoreMinimal.h"
class UWorld;
class USkeletalMesh;
namespace WildwoodStudio::PveMidstoryPilot
{
// Future isolated editor-only pilot; no ordinary route calls this yet.
// Returns null unless a separate reviewed private source+slot receipt exists.
USkeletalMesh* ResolveReviewedReadySource(UWorld& World,uint64 StableId,FString& Error);
}
