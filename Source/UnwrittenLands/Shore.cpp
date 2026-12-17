#include "Horizon.h"
#include "Spindrift.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AHorizonController::ClientReturnToShore_Implementation(bool Nearby)
{
    Notify(Nearby ? TEXT("Deep water · Returned to shore") : TEXT("Deep water · Returned to the clearing"));
}

void AIsland::UpdateShore(double Time)
{
    if (!Ready || !Surface) return;
    for (auto It=ShoreTracks.CreateIterator(); It; ++It)
        if (!It.Key().IsValid()) It.RemoveCurrent();
    for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
    {
        ACharacter* Walker=*It;
        if (!Walker->IsPlayerControlled() && !Walker->GetPlayerState()) continue;
        auto* Move=Walker->GetCharacterMovement();
        const FVector Location=Walker->GetActorLocation();
        const FVector Relative=Location-GetActorLocation();
        const float Half=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const double Feet=Relative.Z-Half;
        FShoreTrack& Track=ShoreTracks.FindOrAdd(Walker);
        const bool Walking=Move->IsMovingOnGround();
        // Cosmetic rings originate from locally observed positions, including
        // simulated proxies. No per-step traffic or authority over client water.
        if ((StreamWater || (Water && HasRings && Feet<5.+110.*SwashReach)) && Walking && Feet>=-WadeLimit &&
            Walker->GetVelocity().Size2D()>30. && Time-Track.RingTime>.17 &&
            (Time-Track.RingTime>.75 || FVector::DistSquared2D(Track.LastRing,Location)>85.*85.))
        {
            const FCoastalWater Here=WaterAt(Location,Time);
            auto* TargetWater=Here.IsCreek ? StreamWater.Get() : (HasRings ? Water.Get() : nullptr);
            if (TargetWater && Here.Valid && Here.SurfaceZ>Location.Z-Half-3.)
            {
                static const FName Rings[] = {TEXT("WakeA"),TEXT("WakeB"),TEXT("WakeC"),TEXT("WakeD")};
                TargetWater->SetVectorParameterValue(Rings[NextRing],FLinearColor(Location.X*.01,Location.Y*.01,Time));
                NextRing=(NextRing+1)%4;
                if (auto* Spray=FindComponentByClass<USpindrift>())
                    Spray->Footfall(FVector(Location.X,Location.Y,Here.SurfaceZ+3.),Walker->GetVelocity());
                Track.LastRing=Location;
                Track.RingTime=Time;
                if (FParse::Param(FCommandLine::Get(),TEXT("WadeTest")))
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_RING x_cm=%.1f depth_cm=%.1f"),Relative.X,Here.MeanDepth);
            }
        }
        if (!HasAuthority()) continue;
        const bool Within=Relative.Size2D()<Recipe.Radius*98.;
        if (Within && Feet>-WadeLimit)
        {
            const auto& Floor=Move->CurrentFloor;
            if (Walking && Feet>=35. && Floor.IsWalkableFloor() && !CreekAt(Location,Time).Valid &&
                Floor.HitResult.GetComponent()==Surface && Floor.HitResult.ImpactNormal.Z>.84)
            {
                Track.HasLanding=true;
                Track.DryPosition=Location;
            }
            continue;
        }
        bool Nearby=false, Restored=false;
        if (Track.HasLanding)
        {
            FHitResult Hit;
            FCollisionQueryParams Params;
            Params.AddIgnoredActor(Walker);
            const FVector Span(0,0,Half+35.);
            if (GetWorld()->LineTraceSingleByChannel(Hit,Track.DryPosition+Span,Track.DryPosition-Span,ECC_Visibility,Params)
                && Hit.GetComponent()==Surface && Hit.ImpactPoint.Z>GetActorLocation().Z+24. && Hit.ImpactNormal.Z>.84)
            {
                const FVector Target=Hit.ImpactPoint+FVector(0,0,Half+12.);
                const float Radius=Walker->GetCapsuleComponent()->GetScaledCapsuleRadius();
                if (!GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
                    FCollisionShape::MakeCapsule(Radius,Half),Params))
                    Nearby=Restored=Walker->TeleportTo(Target,Walker->GetActorRotation());
            }
        }
        FVector Safe;
        for (int32 i=0; !Restored && i<8; ++i)
            if (Landing(Safe,i)) Restored=Walker->TeleportTo(Safe,Walker->GetActorRotation());
        if (!Restored) continue;
        Move->StopMovementImmediately();
        if (auto* PC=Cast<AHorizonController>(Walker->GetController())) PC->ClientReturnToShore(Nearby);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RETURN nearby=%d feet_cm=%.1f"),Nearby,Feet);
    }
}
