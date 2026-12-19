#pragma once
#include "../Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

// Editor-only BookRoute. One collision-checked starting mark per exercise.
// Subsequent commands adjust the observer only. Never select a hook target,
// forge a hit, edit the world or move a participant during a shot.
namespace GrappleWalk
{
inline bool Run(APlayerController& PC,AIsland& Land,const FString& Command)
{
    auto* Owner=Cast<AHorizonController>(&PC);
    auto* Pawn=PC.GetCharacter();
    if (!Owner || !Owner->GrappleTrial() || !FParse::Param(FCommandLine::Get(),TEXT("TetherReview")) ||
        !FApp::IsUnattended() || !Pawn || !Land.Ready || !Land.HasAuthority() ||
        Land.GetNetMode()!=NM_Standalone || Land.Digest!=0x845b1ddbu || PC.GetViewTarget()!=Pawn ||
        !PC.PlayerCameraManager) return false;
    if (Command.StartsWith(TEXT("HookPier"))) return Owner->InspectPier(Land,Command);
    struct FMark { FVector Feet, Lip; };
    static const FMark Marks[]={
        // The original face centroid looked rocky, but the hit itself
        // interpolates below .25. Keep it as a negative control.
        {{59.893,62.480,29.234},{65.400,62.508,31.431}},
        {{96.687,57.192,51.052},{99.890,58.602,52.811}},
        {{101.944,62.100,53.500},{105.494,63.945,55.477}},
        {{144.705,66.760,44.396},{141.096,64.072,46.757}}
    };
    const auto Origin=Land.GetActorTransform();
    auto* Body=Pawn->GetCapsuleComponent();
    auto* Move=Pawn->GetCharacterMovement();
    if (!Body || !Move || !Move->IsMovingOnGround()) return false;
    if (Command==TEXT("HookStart"))
    {
        if (Owner->GrappleInHand()) return false;
        for (const auto& M:Marks)
        {
            auto Start=Origin.TransformPosition(M.Feet*100.);
            const auto Target=Origin.TransformPosition(M.Lip*100.);
            const auto Sample=Land.SampleEnvironment(Start);
            if (!Sample.bValid || Sample.Water.Valid || FMath::Abs(Sample.FloorZ-Start.Z)>1.) continue;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(TetherStart),true,Pawn);
            FHitResult Floor;
            if (!PC.GetWorld()->LineTraceSingleByChannel(Floor,Start+FVector(0,0,60),Start-FVector(0,0,10),ECC_Visibility,Q) ||
                Floor.GetActor()!=&Land || !Move->IsWalkable(Floor)) continue;
            Start.Z=Floor.ImpactPoint.Z+Body->GetScaledCapsuleHalfHeight()+9.;
            if (PC.GetWorld()->OverlapBlockingTestByChannel(Start,FQuat::Identity,ECC_Pawn,Body->GetCollisionShape(),Q)) continue;
            FHitResult Sight;
            if (!PC.GetWorld()->LineTraceSingleByChannel(Sight,Start+FVector(0,0,56),Target-FVector(0,0,3),ECC_Visibility,Q) ||
                !Cast<UGenesisTerrain>(Sight.GetComponent()) || !Sight.ImpactPoint.Equals(Target,10.)) continue;
            const FRotator Yaw(0.,(Target-Start).Rotation().Yaw,0.);
            if (!Pawn->TeleportTo(Start,Yaw,false,false) || !Pawn->GetActorLocation().Equals(Start,2.)) return false;
            PC.SetControlRotation(Yaw);
            UE_LOG(LogTemp,Display,TEXT("TETHER_START feet=%s lip=%s"),*M.Feet.ToString(),*M.Lip.ToString());
            return true;
        }
        return false;
    }
    for (const auto& M:Marks)
    {
        const FVector P=Pawn->GetActorLocation();
        const auto Feet=Origin.TransformPosition(M.Feet*100.);
        if (FVector::DistSquared2D(Feet,P)>100.*100.) continue;
        const FVector Eye=PC.PlayerCameraManager->GetCameraCacheView().Location;
        const FVector Target=Origin.TransformPosition(M.Lip*100.);
        FRotator View=(Target-Eye).Rotation();
        if (Command==TEXT("HookMiss")) { View.Pitch=36.; View.Yaw-=19.; }
        else if (Command==TEXT("HookLook")) View.Yaw+=40.;
        else if (Command!=TEXT("HookAim")) return false;
        PC.SetControlRotation(View);
        UE_LOG(LogTemp,Display,TEXT("TETHER_LOOK mode=%s first=%d eye=%s target=%s yaw=%.3f pitch=%.3f"),
            *Command,int(Owner->FirstPersonWalk()),*Eye.ToString(),*Target.ToString(),View.Yaw,View.Pitch);
        return true;
    }
    return false;
}
}
