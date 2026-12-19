#pragma once
#include "../Horizon.h"
#include "../Tether/Grapple.h"
#include "../Verdant/Terra/Woodland.h"
#include "GrappleProfile.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"

struct FGrappleGround
{
    // Synchronous host callback for a hit from the device sweep. The same
    // stored trace is checked again independently of any later view direction.
    static bool Resolve(APawn* Pawn,const FHitResult& Hit,Tether::FSupport& Out)
    {
        Out={};
        if (!IsValid(Pawn) || !Pawn->HasAuthority() || Pawn->GetNetMode()!=NM_Standalone ||
            !Pawn->IsPlayerControlled() || !Hit.IsValidBlockingHit() || Hit.ImpactPoint.ContainsNaN() ||
            Hit.TraceStart.ContainsNaN() || Hit.TraceEnd.ContainsNaN() || Hit.ImpactNormal.ContainsNaN() || !Hit.ImpactNormal.IsNormalized())
            return false;
        auto* Island=Cast<AIsland>(Hit.GetActor());
        auto* Ground=Cast<UGenesisTerrain>(Hit.GetComponent());
        if (!IsValid(Island) || !IsValid(Ground) || !Island->HasAuthority() || !Island->Ready ||
            Island->GetWorld()!=Pawn->GetWorld() || Island->Surface.Get()!=Ground ||
            Ground->GetOwner()!=Island || !Ground->IsRegistered() || !Ground->IsQueryCollisionEnabled() ||
            Ground->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
            Ground->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
            !Island->WorldId.IsValid() || !Island->IsWildwood() || Island->IsShowcase() ||
            Island->AuthoredRevision!=1 || Island->Recipe.ForestVersion!=2) return false;
        const auto* Field=Island->ReadyValley();
        const FVector P=Hit.ImpactPoint;
        const FVector Local=Island->GetActorTransform().InverseTransformPosition(P);
        if (!Field || Local.ContainsNaN() || Local.Z<120. ||
            FVector::DistSquared(P,Pawn->GetActorLocation())>2500.*2500.) return false;
        const auto Soil=Field->At(Local.X*.01,Local.Y*.01);
        if (!Soil || Soil->Bedrock<.25 || FMath::Abs(100.*Soil->ElevationM-Local.Z)>1.) return false;

        const FVector Into=(FVector(Hit.TraceEnd)-FVector(Hit.TraceStart)).GetSafeNormal();
        const FVector Along=Into.GetSafeNormal2D();
        if (Along.IsNearlyZero()) return false;
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Along);
        const auto* State=Island->GetWorld()->GetGameState();
        const double Clock=State ? State->GetServerWorldTimeSeconds() : Island->GetWorld()->GetTimeSeconds();
        if (!FMath::IsFinite(Clock)) return false;
        const auto Sample=[&](double X,double Y,double& Z)
        {
            const FVector Probe=P+Along*X+Across*Y;
            double Height;
            FCoastalWater Water;
            if (!Island->SampleGround(Probe,Height,Clock,&Water) || Water.Valid || !FMath::IsFinite(Height)) return false;
            FVector At=Island->GetActorTransform().InverseTransformPosition(Probe);
            At.Z=Height;
            const double Floor=Island->GetActorTransform().TransformPosition(At).Z;
            if (Floor<Island->GetActorLocation().Z+120.) return false;
            Z=Floor-P.Z;
            return true;
        };
        GrappleGround::Profile Lip{Soil->Bedrock,Hit.ImpactNormal.Z,-FVector::DotProduct(Into,Hit.ImpactNormal),0,0,0,0,0};
        double Centre;
        if (!Sample(0,0,Centre) || FMath::Abs(Centre)>1. || !Sample(-85,0,Lip.Fore) ||
            !Sample(25,0,Lip.Heel) || !Sample(85,0,Lip.Back) || !Sample(25,-20,Lip.Left) ||
            !Sample(25,20,Lip.Right) || !Lip.Seats()) return false;

        FHitResult Physical;
        FCollisionQueryParams Test(SCENE_QUERY_STAT(GrappleSeat),true,Pawn);
        Test.bReturnFaceIndex=true;
        if (!Island->GetWorld()->LineTraceSingleByChannel(Physical,P+FVector(0,0,24),P-FVector(0,0,6),
            ECC_Visibility,Test) || !Physical.IsValidBlockingHit() || Physical.GetComponent()!=Ground ||
            !Physical.ImpactPoint.Equals(P,1.) || FVector::DotProduct(Physical.ImpactNormal,Hit.ImpactNormal)<.995)
            return false;
        // IDs are scoped to the world+recipe stamp. One generated terrain
        // body, one collision section. A transient Chaos index is not its ID.
        Out.Body=0x5445525241494eULL;
        Out.Component=1;
        Out.Generation=uint64(Ground->GetUniqueID())+1;
        Out.Local=Ground->GetComponentTransform().InverseTransformPosition(P);
        Out.World=P;
        Out.RatingN=25.; // light shot retention only, never T02 traction
        return !Out.Local.ContainsNaN();
    }
};
