#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WildRigStudy.generated.h"

class USkeletalMesh;
class UAnimSequence;

// Private review bindings only. No world registration, runtime selection,
// animal identity, network state, gameplay approval or asset auto-discovery.
UCLASS(BlueprintType)
class UWildRigStudy : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Source")
    FString ReviewSource;
#if WITH_EDITORONLY_DATA
    // Separate review of the imported weights, clips and colour material.
    // Applies only to BrushWalk147 on the unattended 454 route.
    UPROPERTY(EditAnywhere,Category="Source")
    bool bApprovedForBrushWalk=false;
#endif
    UPROPERTY(EditAnywhere,Category="Source")
    FString SourceDigest;
    UPROPERTY(EditAnywhere,Category="Source")
    FName Animal;
    UPROPERTY(EditAnywhere,Category="Anatomy")
    TObjectPtr<USkeletalMesh> AuthorBody;
    UPROPERTY(EditAnywhere,Category="Anatomy")
    TMap<FName,FName> Landmarks;
    UPROPERTY(EditAnywhere,Category="Clips")
    TMap<FName,TObjectPtr<UAnimSequence>> ReviewedRoles;
    UPROPERTY(EditAnywhere,Category="Clips")
    TArray<FName> MissingRoles;
};
