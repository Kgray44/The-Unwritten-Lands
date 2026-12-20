#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WildStagWindow.h"
#include "WildStag.generated.h"

class UAnimSequence;
class USkeletalMesh;
class UPoseableMeshComponent;
class AIsland;
class ALivingWilds;
struct FWildCensus;
struct FWildSite;
struct FStreamableHandle;
namespace Wilds { struct Pose; }

// One adult render set. No population, authority, collision or save data.
// Native sequences use local bone space with no world translation or root motion.
UCLASS(BlueprintType)
class UWildStagSet : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Review")
    bool bApprovedForTrial=false;
    // Independent approval. A private preview cannot authorize play.
    UPROPERTY(EditAnywhere,Category="Review")
    bool bApprovedForPlay=false;
    UPROPERTY(EditAnywhere,Category="Adult")
    TObjectPtr<USkeletalMesh> Body;
    UPROPERTY(EditAnywhere,Category="Adult")
    float ForwardCorrectionDegrees=0.f;
    // Rest hoof plane beneath the torso in imported component cm, before scaling.
    UPROPERTY(EditAnywhere,Category="Adult")
    FVector GroundPivot=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Adult")
    FName Neck=TEXT("neck_01");
    UPROPERTY(EditAnywhere,Category="Adult")
    TArray<FName> Toes;
    UPROPERTY(EditAnywhere,Category="Quiet")
    TObjectPtr<UAnimSequence> Rest;
    UPROPERTY(EditAnywhere,Category="Quiet")
    TObjectPtr<UAnimSequence> Browse;
    UPROPERTY(EditAnywhere,Category="Quiet")
    TObjectPtr<UAnimSequence> Watch;
    UPROPERTY(EditAnywhere,Category="Travel")
    TObjectPtr<UAnimSequence> Walk;
    UPROPERTY(EditAnywhere,Category="Travel")
    TObjectPtr<UAnimSequence> Flight;
};

#if !UE_SERVER
// One display slot per world. Only the existing adult lead can occupy it.
// A rejected set, unavailable component or missing floor keeps the entire herd.
struct FWildStagTrial
{
    int32 Slot=INDEX_NONE;
    void Select(ALivingWilds& Owner,const FWildCensus& Census,TConstArrayView<FVector> Eyes,double Time,
                const FSoftObjectPath& Configured);
    bool Present(ALivingWilds& Owner,const AIsland& Land,const FWildSite& Site,
                 const Wilds::Pose& Lead,double Time);
    void Clear();
    void Reject(double Time) {Hide(); Set.Reset(); Retry=Time+1.;}
private:
    void Hide();
    Wilds::StagWindow Window;
    TSharedPtr<FStreamableHandle> Request;
    TWeakObjectPtr<UPoseableMeshComponent> Body;
    TWeakObjectPtr<UWildStagSet> Set;
    double Retry=0.;
    FVector Observer=FVector::ZeroVector;
    FSoftObjectPath Requested;
    bool bPreview=false;
    bool bChecked=false;
};
#endif
