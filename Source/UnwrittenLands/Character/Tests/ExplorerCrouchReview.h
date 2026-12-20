#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT

#include "../ExplorerCrouch.h"
#include "../ExplorerWardrobe.h"
#include "../../Horizon.h"
#include "../../Camera/FreeGazeCamera.h"
#include "../../Equipment/FieldCamera.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"

// Only called inside the existing private BookRoute profile checks.
// No pawn collision, hit, movement, camera, equipment or input overrides.
namespace ExplorerCrouchReview
{
inline bool Run(APlayerController* Controller,const FString& Op)
{
    auto* PC=Cast<AHorizonController>(Controller);
    auto* Pawn=PC ? PC->GetCharacter() : nullptr;
    auto* World=PC ? PC->GetWorld() : nullptr;
    if (!World || !IsValid(Pawn) || !Pawn->HasAuthority() || PC->GetViewTarget()!=Pawn ||
        !PC->IsLocalController() || !PC->PlayerCameraManager || World->WorldType!=EWorldType::Game ||
        World->GetNetMode()!=NM_Standalone || !FParse::Param(FCommandLine::Get(),TEXT("CrouchReview")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("game")) || !UFreeGazeCamera::Find(PC)) return false;
    auto* Move=Pawn->GetCharacterMovement();
    auto* Cap=Pawn->GetCapsuleComponent();
    auto* Rig=Pawn->GetMesh();
    const auto* Kit=Pawn->FindComponentByClass<UFieldCamera>();
    const auto* Wear=Pawn->FindComponentByClass<UExplorerWardrobe>();
    if (!Move || !Cap || !Rig || !Kit || !Wear || !PC->LocalWalkState().bReady) return false;
    const FVector Origin(2000.,18000.,16000.);
    static TWeakObjectPtr<ACharacter> Started;
    static TWeakObjectPtr<AStaticMeshActor> Beam;
    if (Op==TEXT("LowStart"))
    {
        if (Started.IsValid() || Beam.IsValid() || !Move->IsMovingOnGround() ||
            ExplorerCrouch::Lowered(Pawn) || PC->FirstPersonWalk() || Kit->CameraPhase()!=0 ||
            !PC->WaymarkPage(0,1).IsEmpty()) return false;
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Cube) return false;
        auto Block=[&](FVector Where,FVector Size)
        {
            FActorSpawnParameters Params;
            Params.ObjectFlags|=RF_Transient;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Part=World->SpawnActor<AStaticMeshActor>(Origin+Where,FRotator::ZeroRotator,Params);
            if (Part)
            {
                auto* Mesh=Part->GetStaticMeshComponent();
                Mesh->SetMobility(EComponentMobility::Movable);
                Mesh->SetStaticMesh(Cube);
                Mesh->SetWorldScale3D(Size*.01);
                Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            }
            return Part;
        };
        if (!Block(FVector(300.,0.,-25.),FVector(2400.,1800.,50.))) return false;
        Beam=Block(FVector(365.,0.,162.5),FVector(290.,380.,25.));
        // Only move to the open start. Walk under the beam and out on input.
        if (!Beam.IsValid() || !Pawn->TeleportTo(Origin+FVector(0.,0.,Cap->GetScaledCapsuleHalfHeight()+5.),
            FRotator::ZeroRotator,false,false)) return false;
        PC->SetControlRotation(FRotator(-8.,78.,0.));
        Started=Pawn;
        UE_LOG(LogTemp,Display,TEXT("LOW_START beam=220..510 clearance=150"));
        return true;
    }
    if (Started.Get()!=Pawn || !Beam.IsValid()) return false;
    if (Op==TEXT("LowLine"))
    {
        PC->SetControlRotation(FRotator(0.,0.,0.));
        return true;
    }
    if (!Op.StartsWith(TEXT("Low")) || !Op.Mid(3).IsNumeric()) return false;
    const FVector At=Pawn->GetActorLocation();
    const auto Bone=[&](const TCHAR* Name){return Rig->GetSocketLocation(FName(Name))-Origin;};
    const FVector Hip=Bone(TEXT("pelvis")),Head=Bone(TEXT("head"));
    const FVector Eye=PC->PlayerCameraManager->GetCameraLocation()-Origin;
    const FVector Left=Bone(TEXT("foot_l")),Right=Bone(TEXT("foot_r"));
    const FVector KL=Bone(TEXT("calf_l")),KR=Bone(TEXT("calf_r"));
    const FVector HL=Bone(TEXT("thigh_l")),HR=Bone(TEXT("thigh_r"));
    FHitResult Roof;
    World->LineTraceSingleByChannel(Roof,At,At+FVector(0.,0.,200.),ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(CrouchReview),false,Pawn));
    const bool Under=Roof.bBlockingHit && Roof.GetActor()==Beam.Get();
    const bool Empty=PC->LocalWalkState().JourneyMessage.StartsWith(TEXT("No waymarks yet"));
    UE_LOG(LogTemp,Display,TEXT("LOW_SAMPLE i=%s f=%llu dt=%.6f x=%.3f base=%.3f half=%.3f down=%d want=%d ground=%d roof=%.3f speed=%.3f hip=%.3f head=%.3f eye=%.3f left=%.3f right=%.3f kneeL=%.3f kneeR=%.3f thigh=%.3f shin=%.3f footX=%.3f cloth=%d first=%d kit=%d empty=%d"),
        *Op.Mid(3),GFrameCounter,World->GetDeltaSeconds(),At.X-Origin.X,At.Z-Origin.Z-Cap->GetScaledCapsuleHalfHeight(),
        Cap->GetScaledCapsuleHalfHeight(),int32(Pawn->bIsCrouched),int32(Move->bWantsToCrouch),
        int32(Move->IsMovingOnGround() && Move->CurrentFloor.IsWalkableFloor()),
        Under ? Roof.ImpactPoint.Z-Origin.Z : -1.,Pawn->GetVelocity().Size2D(),Hip.Z,Head.Z,Eye.Z,Left.Z,Right.Z,
        KL.X-HL.X,KR.X-HR.X,(KL-HL).Size(),(Left-KL).Size(),Left.X-Right.X,Wear->ClothSteps,
        int32(PC->FirstPersonWalk()),Kit->CameraPhase(),int32(Empty));
    return true;
}
}
#endif
