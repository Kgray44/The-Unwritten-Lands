#pragma once

#include "CoreMinimal.h"

class APlayerController;
class UMaterialParameterCollectionInstance;

// Per local camera. Only a single local view may publish in a world.
// A collection is optional and must already be loaded by the material.
struct FGazeSightline
{
    void Clear();
    void Update(APlayerController& PC, FVector Eye, FVector Subject, double Strength);

private:
    TWeakObjectPtr<UMaterialParameterCollectionInstance> Instance;
    TWeakObjectPtr<UWorld> BoundWorld;
    uint64 RetryFrame = 0;
    bool Active = false;
};
