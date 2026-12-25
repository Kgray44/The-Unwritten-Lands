#pragma once
#include "GameFramework/GameModeBase.h"
#include "PveOpticalGameMode.generated.h"
class USkeletalMesh;class UInstancedSkinnedMeshComponent;class UTransformProviderData;class ACameraActor;class UTexture2D;
UCLASS()
class APveOpticalGameMode:public AGameModeBase
{
 GENERATED_BODY()
public:
 APveOpticalGameMode();virtual void BeginPlay()override;virtual void Tick(float)override;
private:
 UPROPERTY() TObjectPtr<USkeletalMesh> SourceMesh;UPROPERTY() TObjectPtr<UInstancedSkinnedMeshComponent> Specimen;UPROPERTY() TObjectPtr<UTransformProviderData> Provider;UPROPERTY() TObjectPtr<ACameraActor> Camera;UPROPERTY() TArray<TObjectPtr<UTexture2D>> Textures;
 FVector Root,Trunk,AParent,ATip,BParent,BTip,Eye,ViewDirection;FRotator Aim;FString Folder,Pending;FTransform NativePose;
 int32 View=0,Arm=0,Sample=0,PriorMode=-1,Stable=0;uint64 LastFrame=0,CaptureFrame=0;double Started=0.,NextAt=0.;bool bReady=false,bStopped=false,bPending=false;int32 BakeRequests=0;double LastBakeAt=-1.,LastBakeLog=-1.;
 int32 PrepareSource();bool Setup(APlayerController&);bool SetView(APlayerController&);bool SetWind();bool Capture(APlayerController&);bool Validate();bool PollReady();void End(int32,const TCHAR*);
};
