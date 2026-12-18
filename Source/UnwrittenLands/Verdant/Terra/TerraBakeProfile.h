#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Regions.h"
#include "TerraBakeProfile.generated.h"

// Author a profile independently of any island. No asset is created or
// loaded by default. Snapshot on the game thread, then take only the value
// key and a cleared immutable floor window into an offline RegionalTile bake.
UCLASS(BlueprintType)
class UTerraBakeProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    // Explicitly opt in to proposed relief. Off gives a stock field bake.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terra")
    bool bProposeRelief=false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terra", meta=(EditCondition="bProposeRelief", ClampMin="0", ClampMax="1"))
    double LandformStrength=1.;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terra", meta=(EditCondition="bProposeRelief", ClampMin="0", ClampMax="1"))
    double HydraulicStrength=1.;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terra", meta=(EditCondition="bProposeRelief", ClampMin="0", ClampMax="1"))
    double ThermalStrength=1.;

    // Rise over run, not degrees. Lower values release more scree.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Terra", meta=(EditCondition="bProposeRelief", ClampMin="0.45", ClampMax="1"))
    double ReposeGrade=.68;

    Terra::Key MakeKey(const Terra::Source& Base,FIntPoint Index) const
    {
        const Terra::Profile Settings=bProposeRelief
            ? Terra::Profile{LandformStrength,HydraulicStrength,ThermalStrength,ReposeGrade}
            : Terra::Profile{0.,0.,0.,.68};
        return {Base,Settings,Index.X,Index.Y,Terra::RegionalVersion};
    }
};
