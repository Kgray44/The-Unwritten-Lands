#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LanternOpacityReadback.generated.h"

class UStaticMesh;

// Editor-only readback for one exact owner asset. Returns private material-bake
// and source triangle evidence; never edits or saves an asset.
UCLASS()
class CANOPYREVIEW_API ULanternOpacityReadback : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Private Lantern diagnostics")
    static FString InspectBranchMask(UStaticMesh* Mesh, int32 Resolution);
    // Distinct opaque-geometry proof; never relaxes the old mask gate.
    UFUNCTION(BlueprintCallable, Category="Private Lantern diagnostics")
    static FString InspectBranchRepresentation(UStaticMesh* Mesh);
};
