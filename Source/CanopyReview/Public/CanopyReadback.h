#pragma once
#include "CoreMinimal.h"
#include "PrimitiveComponentId.h"

class FSceneInterface;
namespace CanopyReview
{
struct FSlot
{
    FPrimitiveComponentId Component;
    int32 Row,Count;
};

// Game thread in and out. Empty result on missing or stale GPU data.
CANOPYREVIEW_API void Read(FSceneInterface* Scene,TArray<FSlot> Slots,TFunction<void(TArray<FMatrix>)> Finish);
}
