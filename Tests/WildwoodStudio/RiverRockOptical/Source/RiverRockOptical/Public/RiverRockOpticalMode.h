#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RiverRockOpticalMode.generated.h"
class ACameraActor;
class AStaticMeshActor;
class UProceduralMeshComponent;
class UTexture2D;
class UStaticMesh;
UCLASS()
class ARiverRockOpticalMode final:public AGameModeBase{
 GENERATED_BODY()
public:
 ARiverRockOpticalMode();
 void BeginPlay() override;
 void Tick(float Dt) override;
private:
 bool SetupSpecimen();
 bool ConfigureView();
 bool PollReady();
 bool Capture();
 void End(int32 Code,const TCHAR* Why);
 UPROPERTY() TObjectPtr<ACameraActor> Camera;
 UPROPERTY() TObjectPtr<AStaticMeshActor> Specimen;
 UPROPERTY() TObjectPtr<AActor> Ground;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> GroundMesh;
 UPROPERTY() TObjectPtr<UStaticMesh> SourceMesh;
 UPROPERTY() TArray<TObjectPtr<UTexture2D>> Textures;
 FString Folder,Pending,PriorBuffer;
 FVector Eye;
 FRotator Aim;
 double Started=0.,NewAt=0.;
 uint64 LastFrame=0,CaptureFrame=0;
 int32 Index=0,View=0,Stable=0;
 bool bSetup=false,bPending=false,bStopped=false,bOpenGravel=false;
};
