#pragma once
#include "GameFramework/GameModeBase.h"
#include "HornbeamCloseGameMode.generated.h"
class UInstancedStaticMeshComponent;
class UMaterialParameterCollectionInstance;
class ACameraActor;
UCLASS()
class AHornbeamCloseGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHornbeamCloseGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<AActor> SpecimenActor;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Specimen;
    UPROPERTY() TObjectPtr<ACameraActor> FixedCamera;
    UPROPERTY() TObjectPtr<UMaterialParameterCollectionInstance> Wind;
    FVector BoundCenter=FVector::ZeroVector,BoundExtent=FVector::ZeroVector,CameraLocation=FVector::ZeroVector;
    FRotator CameraRotation=FRotator::ZeroRotator,WholeRotation=FRotator::ZeroRotator;
    FVector CloseAim=FVector::ZeroVector;
    FString EvidenceDir,PendingPath;
    float AuthoredDefaults[4]={};
    int32 TreeIndex=0,ViewIndex=0,WindState=0,ShadowArm=0,SampleIndex=0;
    uint64 CaptureFrame=0;
    double NextAt=0.,BeginRealTime=0.;
    bool bStarted=false,bPending=false,bOriginalShadows=true,bStopped=false;
    bool SetupScene(APlayerController& PC);
    bool SetupTree(APlayerController& PC);
    bool SetView(APlayerController& PC);
    bool SetArm();
    bool RequestFrame(APlayerController& PC);
    bool ValidateFrame();
    void EndProof(int32 Code,const TCHAR* Reason);
};
