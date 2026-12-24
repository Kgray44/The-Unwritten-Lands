#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "StudioWoodReadback.generated.h"

class UStaticMesh;
UCLASS()
class CANOPYREVIEW_API UStudioWoodReadback : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Private Studio Evidence")
    static bool VerifyWoodDistanceField(UStaticMesh* Mesh);
    UFUNCTION(BlueprintCallable, Category="Private Studio Evidence")
    static bool VerifyWoodSourceBuildSettings(UStaticMesh* Mesh);
};
