#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "SceneView.h"
#include "HAL/CriticalSection.h"
#include "Misc/ScopeLock.h"

namespace WildwoodStudio::CanonicalTransport
{
// Game-thread lease: only the actual station camera created by the coverage
// owner may replace the pawn view. Never admit arbitrary camera actors.
inline TWeakObjectPtr<ACameraActor> Camera;
inline TWeakObjectPtr<APlayerController> Controller;
inline void Bind(APlayerController& PC,ACameraActor& Eye){check(IsInGameThread());Controller=&PC;Camera=&Eye;}
inline void Clear(){check(IsInGameThread());Camera.Reset();Controller.Reset();}
inline bool Matches(const APlayerController& PC,const FSceneViewFamily& Family)
{
    check(IsInGameThread());
    const auto* Eye=Camera.Get();
    const APlayerCameraManager* Manager=PC.PlayerCameraManager.Get();
    if(Controller.Get()!=&PC||!Eye||!Manager||!PC.GetPawn()||PC.GetViewTarget()!=Eye||
       Eye->GetWorld()!=PC.GetWorld()||Family.Views.Num()!=1||!Family.Views[0])return false;
    const auto& V=*Family.Views[0];
    return FVector::Dist(V.ViewLocation,Eye->GetActorLocation())<=.10&&
        FVector::Dist(V.ViewLocation,Manager->GetCameraLocation())<=.10&&
        FVector::DotProduct(V.GetViewDirection(),Eye->GetActorForwardVector())>=.999998&&
        FMath::Abs(V.FOV-Manager->GetFOVAngle())<=.03;
}
struct FObserved {uint64 Frame=0;FVector Eye=FVector::ZeroVector,Direction=FVector::ZeroVector;double Fov=0.,EV=0.;bool Fixed=false;};
inline FCriticalSection Lock;
inline FObserved Observed;
inline void Publish(const FSceneView& V)
{
    FScopeLock Scope(&Lock);
    Observed={V.Family->FrameCounter,V.ViewLocation,V.GetViewDirection(),V.FOV,V.Family->ExposureSettings.FixedEV100,V.Family->ExposureSettings.bFixed};
}
inline bool Read(uint64 Frame,const FVector& Eye,const FVector& Direction,double Fov,FObserved& Out,double ExpectedEV=-4.614979)
{
    FScopeLock Scope(&Lock);
    if(!Observed.Frame||Observed.Frame>Frame||Frame-Observed.Frame>8||
       FVector::Dist(Eye,Observed.Eye)>.10||FVector::DotProduct(Direction,Observed.Direction)<.999998||
       FMath::Abs(Fov-Observed.Fov)>.03||!Observed.Fixed||!FMath::IsNearlyEqual(Observed.EV,ExpectedEV,.00001))return false;
    Out=Observed;return true;
}
inline bool ReadAuto(uint64 Frame,const FVector& Eye,const FVector& Direction,double Fov,FObserved& Out){
    FScopeLock Scope(&Lock);
    if(!Observed.Frame||Observed.Frame>Frame||Frame-Observed.Frame>8||Observed.Fixed||
       FVector::Dist(Eye,Observed.Eye)>.10||FVector::DotProduct(Direction,Observed.Direction)<.999998||
       FMath::Abs(Fov-Observed.Fov)>.03)return false;
    Out=Observed;return true;
}
}
#endif
