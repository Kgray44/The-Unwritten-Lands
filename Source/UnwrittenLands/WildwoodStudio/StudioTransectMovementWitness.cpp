#include "StudioTransectMovementWitness.h"
#include "StudioTransectMotionPolicy.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
bool UStudioTransectMovementWitness::Begin(ACharacter& Character)
{
    if(Walker.IsValid()||!Character.GetCharacterMovement())return false;
    Walker=&Character;PreviousEnd=Character.GetActorLocation();CaptureLocked=false;Failure.Reset();TotalM=MaxSimSeconds=MaxMoveM=MaxCaptureDriftM=0.;OwnerEvents=0;
    Character.OnCharacterMovementUpdated.AddDynamic(this,&UStudioTransectMovementWitness::Observe);return true;
}
void UStudioTransectMovementWitness::End(){if(auto* Character=Walker.Get())Character->OnCharacterMovementUpdated.RemoveDynamic(this,&UStudioTransectMovementWitness::Observe);Walker.Reset();CaptureLocked=false;}
void UStudioTransectMovementWitness::LockCapture(){if(auto* Character=Walker.Get()){CaptureAnchor=Character->GetActorLocation();CaptureLocked=true;MaxCaptureDriftM=0.;}}
bool UStudioTransectMovementWitness::ReadCurrent(FString& Why)const
{
    const auto* Character=Walker.Get();if(!Character){Why=TEXT("actual movement owner unavailable");return false;}if(!Failure.IsEmpty()){Why=Failure;return false;}
    const FVector End=Character->GetActorLocation();const double Gap=FVector::Dist2D(End,PreviousEnd)*.01,ZGap=FMath::Abs(End.Z-PreviousEnd.Z)*.01;
    if(Gap>.08||ZGap>.15){Why=FString::Printf(TEXT("actual owner endpoint mismatch gap_m=%.6f vertical_m=%.6f"),Gap,ZGap);return false;}
    if(CaptureLocked&&!WildwoodStudio::TransectMotion::Stationary(FVector::Dist2D(End,CaptureAnchor)*.01,FMath::Abs(End.Z-CaptureAnchor.Z)*.01)){Why=TEXT("actual stationary capture seat moved");return false;}return true;
}
void UStudioTransectMovementWitness::Observe(float DeltaSeconds,FVector OldLocation,FVector OldVelocity)
{
    const auto* Character=Walker.Get();if(!Character||!Failure.IsEmpty())return;
    const auto* Move=Character->GetCharacterMovement();if(!Move){Failure=TEXT("actual movement component gone");return;}
    const FVector End=Character->GetActorLocation();using namespace WildwoodStudio::TransectMotion;
    const Event Evidence{FVector::Dist2D(OldLocation,PreviousEnd)*.01,FMath::Abs(OldLocation.Z-PreviousEnd.Z)*.01,FVector::Dist2D(End,OldLocation)*.01,FMath::Abs(End.Z-OldLocation.Z)*.01,double(DeltaSeconds),double(Move->GetMaxSpeed())*.01,double(Move->MaxStepHeight)*.01,bool(Move->bJustTeleported),Move->IsMovingOnGround()};
    if(const char* Why=Reject(Evidence)){Failure=FString::Printf(TEXT("%s owner_dt=%.6f chain_m=%.6f chain_z_m=%.6f moved_m=%.6f moved_z_m=%.6f max_speed_mps=%.6f teleport=%d grounded=%d old_velocity_mps=%.6f current_velocity_mps=%.6f"),UTF8_TO_TCHAR(Why),Evidence.SimulationSeconds,Evidence.ChainM,Evidence.ChainZ,Evidence.TravelM,Evidence.TravelZ,Evidence.MaxSpeedMps,int32(Evidence.TeleportOrCorrection),int32(Evidence.Grounded),OldVelocity.Size2D()*.01,Move->Velocity.Size2D()*.01);return;}
    if(CaptureLocked){const double Drift=FVector::Dist2D(End,CaptureAnchor)*.01;MaxCaptureDriftM=FMath::Max(MaxCaptureDriftM,Drift);if(!Stationary(Drift,FMath::Abs(End.Z-CaptureAnchor.Z)*.01)){Failure=FString::Printf(TEXT("actual stationary capture drift_m=%.6f owner_dt=%.6f"),Drift,Evidence.SimulationSeconds);return;}}
    PreviousEnd=End;TotalM+=Evidence.TravelM;MaxSimSeconds=FMath::Max(MaxSimSeconds,Evidence.SimulationSeconds);MaxMoveM=FMath::Max(MaxMoveM,Evidence.TravelM);++OwnerEvents;
}
