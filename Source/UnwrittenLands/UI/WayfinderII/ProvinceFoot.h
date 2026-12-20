#pragma once
#include "../../Horizon.h"
#include "../../Character/ExplorerExpression.h"
#include "../WayfinderHUD.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"

namespace WayfinderII::SurveyHost
{
// One temporary expedition on the actual possessed character. The survey
// actor continues to own every floor section until after this visit ends.
struct FVisitBody
{
    TWeakObjectPtr<AHorizonController> Controller;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<AWayfinderHUD> Book;
    TWeakObjectPtr<AActor> Map;
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<UPrimitiveComponent> HomeBase;
    FVector Home{},LastSafe{};
    FRotator Facing{},Aim{};
    bool Active=false,Resume=false,First=false;
    int32 Samples=0;
    double TravelCm=0.;

    static bool Available()
    {
        return !FParse::Param(FCommandLine::Get(),TEXT("NoProvinceExplorer"));
    }
    static void Stop(ACharacter& Pawn)
    {
        Pawn.ConsumeMovementInputVector();
        Pawn.GetCharacterMovement()->StopMovementImmediately();
    }
    static bool Clear(ACharacter& Pawn,FVector Centre)
    {
        const auto* Body=Pawn.GetCapsuleComponent();
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(&Pawn);
        return !Pawn.GetWorld()->OverlapBlockingTestByChannel(Centre,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Body->GetScaledCapsuleRadius(),Body->GetScaledCapsuleHalfHeight()),Params);
    }
    static bool Put(ACharacter& Pawn,FVector Centre,FRotator Rotation)
    {
        Stop(Pawn);
        Pawn.SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
        const bool Placed=Pawn.TeleportTo(Centre,Rotation,false,true);
        auto* Motion=Pawn.GetCharacterMovement();
        Motion->SetMovementMode(MOVE_Walking);
        return Placed && Pawn.GetActorLocation().Equals(Centre,.05);
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TWeakObjectPtr<UBoxComponent> Obstruction;
    void TestHome(AActor& Host,ACharacter& Pawn)
    {
        if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("ProvinceBlockHome"))) return;
        auto* Box=NewObject<UBoxComponent>(&Host,NAME_None,RF_Transient);
        Box->SetAbsolute(true,true,true);
        Box->SetCanEverAffectNavigation(false);
        Box->SetWorldLocation(Home);
        Box->InitBoxExtent(FVector(36.,36.,50.));
        Box->SetGenerateOverlapEvents(false);
        Box->SetCollisionObjectType(ECC_WorldStatic);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->RegisterComponent();
        Obstruction=Box;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_HOME blocked=%d actor=%u"),
            int(Box->IsRegistered() && !Clear(Pawn,Home)),Pawn.GetUniqueID());
    }
#endif

    bool Restore(ACharacter& Pawn,FVector Centre,bool Original)
    {
        if (!Clear(Pawn,Centre)) return false;
        FFindFloorResult Floor;
        Pawn.GetCharacterMovement()->FindFloor(Centre,Floor,false);
        auto* Base=Floor.HitResult.GetComponent();
        if (!Base || !Floor.IsWalkableFloor() || Floor.FloorDist<0.f || Floor.FloorDist>30.f ||
            (Original ? HomeBase.Get()!=Base : Base->GetOwner()!=Island.Get())) return false;
        if (!Put(Pawn,Centre,Facing)) return false;
        FMovementBaseInterfaceData Support(Base);
        Pawn.SetBase(&Support);
        return true;
    }

    bool Nearby(ACharacter& Pawn,AIsland& Land)
    {
        // Try a dry stance on the original floor close to the player's
        // actual starting point before considering an island landing.
        auto* Original=HomeBase.Get();
        if (!Original || Original->GetOwner()!=&Land || !Original->IsRegistered()) return false;
        const auto* Body=Pawn.GetCapsuleComponent();
        const auto Hull=FCollisionShape::MakeCapsule(Body->GetScaledCapsuleRadius(),Body->GetScaledCapsuleHalfHeight());
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(&Pawn);
        for (int32 I=0;I<8;++I)
        {
            const FVector Point=Home+FRotator(0.,I*45.,0.).Vector()*125.;
            FHitResult Hit;
            if (!Land.GetWorld()->SweepSingleByChannel(Hit,Point+FVector::UpVector*40.,
                Point-FVector::UpVector*40.,FQuat::Identity,ECC_Pawn,Hull,Params) ||
                Hit.bStartPenetrating || Hit.GetComponent()!=Original || Hit.ImpactNormal.Z<.85 ||
                FMath::Abs(Hit.Location.Z-Home.Z)>28.) continue;
            const FVector Place=Hit.Location+FVector::UpVector*2.15;
            const auto At=Land.SampleEnvironment(Place);
            if (At.bValid && !At.Water.Valid && Restore(Pawn,Place,true)) return true;
        }
        return false;
    }

    bool Leave()
    {
        if (!Active) return true;
        auto* PC=Controller.Get();
        auto* Pawn=Walker.Get();
        bool Restored=false;
        if (Pawn)
        {
            if (Pawn->GetWorld() && !Pawn->GetWorld()->bIsTearingDown)
            {
                if (!Pawn->GetCharacterMovement() || !Pawn->GetCapsuleComponent()) return false;
                // A moving obstruction can take the original spot. Use
                // the same verified landing alternatives as shore recovery.
                Restored=Restore(*Pawn,Home,true);
                auto* Land=Island.Get();
                if (!Restored && Land) Restored=Nearby(*Pawn,*Land);
                FVector Safe;
                for (int32 I=0;!Restored && Land && I<8;++I)
                    if (Land->Landing(Safe,I))
                    {
                        // Landing returns a generous spawn height. Put the
                        // capsule within the walking solver's floor range.
                        Safe.Z+=Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15-112.;
                        Restored=Restore(*Pawn,Safe,false);
                    }
                if (!Restored) {Stop(*Pawn);return false;}
                if (PC && PC->GetCharacter()==Pawn && PC->ProvinceFirstPerson()!=First) PC->ToggleView();
            }
            Pawn->Tags.Remove(TEXT("WayfinderTerrainSurvey"));
        }
        if (PC)
        {
            PC->ProvinceWalker.Reset();
            PC->ProvinceHost.Reset();
            if (Pawn && PC->GetCharacter()==Pawn)
            {
                PC->SetControlRotation(Aim);
                if (Map.IsValid() && PC->GetViewTarget()==Pawn) PC->SetViewTarget(Map.Get());
            }
        }
        Active=false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (auto* Box=Obstruction.Get()) Box->DestroyComponent();
        Obstruction.Reset();
#endif
        if (Resume && Book.IsValid() && Book->IsFieldMenuOpen()) Book->SetActionBook(false);
        const bool Exact=Restored && Pawn && Pawn->GetActorLocation().Equals(Home,.1);
        Restored=Restored && Pawn && PC && PC->GetCharacter()==Pawn &&
            PC->ProvinceFirstPerson()==First && !PC->IsProvinceVisit(Pawn);
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_BODY returned=%d actor=%u samples=%d travel_cm=%.3f exact=%d"),
            int(Restored),Pawn ? Pawn->GetUniqueID() : 0u,Samples,TravelCm,int(Exact));
        Walker.Reset();
        Controller.Reset();
        Map.Reset();
        Book.Reset();
        return true;
    }

    template<class Bed>
    bool Enter(APlayerController* Player,AActor* Host,AIsland& Source,FVector Foot,FRotator Look,const Bed& Ground)
    {
        auto* PC=Cast<AHorizonController>(Player);
        if (Active || !Available() || !PC || !Host || PC->GetNetMode()!=NM_Standalone ||
            !PC->IsLocalController() || PC->GetViewTarget()!=Host || PC->ProvinceHost.IsValid() ||
            PC->GrappleInHand() || PC->IsRefittingReel() || PC->IsMoveInputIgnored()) return false;
        auto* Hud=Cast<AWayfinderHUD>(PC->GetHUD());
        auto* Pawn=PC->GetCharacter();
        if (!Hud || !Hud->IsFieldMenuOpen() || !Pawn || !Pawn->HasAuthority() || Pawn->GetAttachParentActor() ||
            Pawn->ActorHasTag(TEXT("WayfinderTerrainSurvey")) || !Pawn->GetCapsuleComponent()) return false;
        const auto* Expression=Pawn->FindComponentByClass<UExplorerExpression>();
        if (Expression && Expression->Expression.Gesture!=EExplorerGesture::Idle) return false;
        auto* Original=Cast<UPrimitiveComponent>(Pawn->GetMovementBaseObject());
        auto* Motion=Pawn->GetCharacterMovement();
        if (!Motion || !Motion->IsMovingOnGround() || !Motion->CurrentFloor.IsWalkableFloor() ||
            !Motion->Velocity.IsNearlyZero(1.) || !Original || Original->IsSimulatingPhysics()) return false;
        const auto* Body=Pawn->GetCapsuleComponent();
        const float Radius=Body->GetScaledCapsuleRadius();
        const float Half=Body->GetScaledCapsuleHalfHeight();
        if (Radius>44.f || Half>110.f || Radius<1.f || Half<Radius || Body->GetCollisionObjectType()!=ECC_Pawn) return false;
        FHitResult Hit;
        const FVector Up=FVector::UpVector;
        if (!Host->GetWorld()->LineTraceSingleByChannel(Hit,Foot+Up*120.,Foot-Up*90.,ECC_Pawn) ||
            !Ground.Contains(Hit.GetComponent()) || FMath::Abs(Hit.ImpactPoint.Z-Foot.Z)>.08 ||
            Hit.ImpactNormal.Z<.83) return false;
        const FVector Place=Foot+Up*(Half+2.15+Radius*(1./Hit.ImpactNormal.Z-1.));
        if (!Clear(*Pawn,Place)) return false;
        Controller=PC;
        Book=Hud;
        Map=Host;
        Walker=Pawn;
        Home=Pawn->GetActorLocation();
        HomeBase=Original;
        Island=&Source;
        Facing=Pawn->GetActorRotation();
        Aim=PC->GetControlRotation();
        First=PC->ProvinceFirstPerson();
        Resume=PC->IsPaused();
        if (Resume) Hud->SetActionBook(true);
        if (PC->IsPaused()) {Walker.Reset();return false;}
        Active=true;
        Samples=0;
        TravelCm=0.;
        PC->ProvinceWalker=Pawn;
        PC->ProvinceHost=Host;
        Pawn->Tags.Add(TEXT("WayfinderTerrainSurvey"));
        if (!Put(*Pawn,Place,FRotator(0.,Look.Yaw,0.))) {Leave();return false;}
        FFindFloorResult Check;
        Motion->FindFloor(Place,Check,false);
        if (!Check.IsWalkableFloor() || !Ground.Contains(Check.HitResult.GetComponent()))
        {
            Leave();
            return false;
        }
        FMovementBaseInterfaceData Support(Check.HitResult.GetComponent());
        Pawn->SetBase(&Support);
        LastSafe=Place;
        PC->SetControlRotation(Look);
        PC->SetViewTarget(Pawn);
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->UpdateCamera(0.f);
        if (PC->GetViewTarget()!=Pawn) {Leave();return false;}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        TestHome(*Host,*Pawn);
#endif
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_BODY entered=1 actor=%u floor=%u foot=%.3f,%.3f,%.3f radius=%.2f half=%.2f"),
            Pawn->GetUniqueID(),Check.HitResult.GetComponent()->GetUniqueID(),Foot.X,Foot.Y,Foot.Z,Radius,Half);
        return true;
    }
};
}
