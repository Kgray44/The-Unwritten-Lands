#pragma once
#include "../Horizon.h"
#include "../Tether/Grapple.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

// Private editor exercise only. No saved geometry, terrain ratings or
// alternative pawn. The visible beam is also the swept hook target.
struct FGrapplePier
{
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<UStaticMeshComponent> Beam,Deck;
    TWeakObjectPtr<UStaticMesh> Shape;
    TArray<TPair<TWeakObjectPtr<UStaticMeshComponent>,FTransform>> Pieces;
    FVector Base{};
    FGuid World;
    double ReserveJ=12000.;
    static constexpr double Height=150.;
    static constexpr double Edge=71.;
    ~FGrapplePier()
    {
        for (auto& Piece:Pieces)
            if (auto* C=Piece.Key.Get()) C->DestroyComponent();
    }
    bool Current(const ACharacter& Body) const
    {
        auto* A=Island.Get();
        if (!A || !A->Ready || !A->HasAuthority() || A->WorldId!=World || !Shape.IsValid() ||
            A->GetWorld()!=Body.GetWorld() || Body.GetNetMode()!=NM_Standalone ||
            Walker.Get()!=&Body || !Body.IsPlayerControlled() || !Beam.IsValid() || !Deck.IsValid()) return false;
        for (const auto& Piece:Pieces)
        {
            auto* C=Piece.Key.Get();
            if (!C || !C->IsRegistered() || C->GetOwner()!=A || C->GetStaticMesh()!=Shape.Get() ||
                !C->IsQueryCollisionEnabled() || !C->IsVisible() || C->IsSimulatingPhysics() ||
                C->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
                C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
                !C->GetComponentTransform().Equals(Piece.Value,1.e-5)) return false;
        }
        return true;
    }
    bool Build(ACharacter& Body,AIsland& Land,bool LowRoof)
    {
        auto* Move=Body.GetCharacterMovement();
        if (Pieces.Num() || !Move || !Move->IsMovingOnGround() || !Land.Ready ||
            !Land.HasAuthority() || !Land.WorldId.IsValid() || !FApp::IsUnattended() ||
            !FParse::Param(FCommandLine::Get(),TEXT("TetherRig"))) return false;
        FFindFloorResult Floor;
        Move->FindFloor(Body.GetActorLocation(),Floor,false);
        if (!Floor.IsWalkableFloor() || Floor.HitResult.GetActor()!=&Land ||
            Floor.HitResult.ImpactNormal.Z<.97) return false;
        Base=Body.GetActorLocation();
        Base.Z=Floor.HitResult.ImpactPoint.Z;
        const auto Site=Land.SampleEnvironment(Base);
        if (!Site.bValid || Site.Water.Valid) return false;
        auto* Scene=Body.GetWorld();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(Pier),false,&Body);
        if (Scene->OverlapBlockingTestByChannel(Base+FVector(100,0,280),FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeBox(FVector(180,120,210)),Q)) return false;
        Shape=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Shape.IsValid()) return false;
        Island=&Land;
        Walker=&Body;
        World=Land.WorldId;
        auto Stock=[&](FVector Centre,FVector Size)
        {
            auto* C=NewObject<UStaticMeshComponent>(&Land,NAME_None,RF_Transient);
            C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Shape.Get());
            C->SetWorldTransform(FTransform(FQuat::Identity,Base+Centre,Size*.01));
            C->SetCanEverAffectNavigation(false);
            C->SetGenerateOverlapEvents(false);
            C->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            C->RegisterComponent();
            Pieces.Emplace(TWeakObjectPtr<UStaticMeshComponent>(C),C->GetComponentTransform());
            return C;
        };
        Deck=Stock({Edge+90,0,Height-10},{180,210,20});
        for (double Side:{-91.,91.})
        {
            for (double X:{Edge+14.,Edge+166.})
                Stock({X,Side,43},{20,20,174});
            Stock({16,Side,198},{16,16,484});
            Stock({51,Side,Height-22},{96,16,20});
        }
        Beam=Stock({16,0,450},{42,202,20});
        if (LowRoof) Stock({Edge+94,0,Height+145},{156,196,12});
        return Current(Body);
    }
    bool Resolve(ACharacter& Body,const FHitResult& Hit,Tether::FSupport& Result) const
    {
        auto* C=Beam.Get();
        if (!C || Hit.GetComponent()!=C || !Hit.IsValidBlockingHit() || !Current(Body) ||
            Hit.ImpactPoint.ContainsNaN() || Hit.ImpactNormal.Z>-.99 ||
            !Hit.ImpactNormal.IsNormalized() || (Hit.TraceEnd-Hit.TraceStart).GetSafeNormal().Z<.85) return false;
        const auto Local=C->GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
        if (Local.ContainsNaN() || FMath::Abs(Local.X)>47. || FMath::Abs(Local.Y)>32. ||
            FMath::Abs(Local.Z+50.)>.1) return false;
        Result={0x50494552u,1,uint64(C->GetUniqueID())+1,Local,Hit.ImpactPoint,3200.};
        return true;
    }
};
