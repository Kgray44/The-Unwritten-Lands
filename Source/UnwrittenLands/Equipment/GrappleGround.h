#pragma once
#include "../Horizon.h"
#include "../Tether/Grapple.h"
#include "../Verdant/Terra/Woodland.h"
#include "GrappleProfile.h"
#if UE_BUILD_DEVELOPMENT
#include "GrapplePier.h"
#endif
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "../Tether/Shot.h"
#include "../Engineering/ReelAssembly.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"

struct FGrappleGround
{
    static UGenesisTerrain* FloorMesh(AIsland& Land) { return Land.Surface.Get(); }
    // The field head bites fixed collision, independent of species, tree
    // height or slope. Its game load limit belongs to the fitted head.
    // This is separate from the timber clamp and the training lift.
    static bool Fixed(APawn* Pawn,const FHitResult& Hit,Tether::FSupport& Out)
    {
        Out={};
        UPrimitiveComponent* Part=Hit.GetComponent();
        AActor* Host=Hit.GetActor();
        if (!IsValid(Pawn) || !Pawn->IsLocallyControlled() || !Pawn->HasAuthority() ||
            Pawn->GetNetMode()!=NM_Standalone || !Pawn->IsPlayerControlled() ||
            !Hit.IsValidBlockingHit() || Hit.ImpactPoint.ContainsNaN() || !Hit.ImpactNormal.IsNormalized() ||
            !IsValid(Part) || !IsValid(Host) || Host->IsA<APawn>() || !Host->HasAuthority() ||
            Host->GetWorld()!=Pawn->GetWorld() || Host!=Part->GetOwner() || !Part->IsRegistered() ||
            !Part->IsQueryCollisionEnabled() || Part->IsSimulatingPhysics() ||
            Part->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
            Part->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
            !Part->GetComponentVelocity().IsNearlyZero() || !Host->GetVelocity().IsNearlyZero()) return false;
        FTransform Pose=Part->GetComponentTransform();
        uint64 Generation=1;
        if (auto* Group=Cast<UInstancedStaticMeshComponent>(Part))
        {
            if (Hit.Item<0 || Hit.Item>=Group->GetInstanceCount() ||
                !Group->GetInstanceTransform(Hit.Item,Pose,true)) return false;
            Generation=uint64(Hit.Item)+2;
        }
        if (!Pose.IsValid()) return false;
        Out.Body=uint64(Host->GetUniqueID())+1;
        Out.Component=uint64(Part->GetUniqueID())+1;
        Out.Generation=Generation;
        Out.World=Hit.ImpactPoint;
        Out.Local=Pose.InverseTransformPosition(Out.World);
        Out.RatingN=Ingenuity::Reel::Field().Chassis.HookN;
        return !Out.Local.ContainsNaN();
    }
    static bool Fasten(APawn* Pawn,const FHitResult& Hit,Tether::FSupport& Out)
    {
#if UE_BUILD_DEVELOPMENT
        auto* PC=IsValid(Pawn) ? Cast<AHorizonController>(Pawn->GetController()) : nullptr;
        if (PC && PC->TrainingPier && PC->TrainingPier->Beam.Get()==Hit.GetComponent())
            return Resolve(Pawn,Hit,Out);
#endif
        // Repeat the actual last segment. Reject a replaced surface, an
        // intervening blocker or a neighbouring item of the same batch.
        if (!Fixed(Pawn,Hit,Out) || Hit.TraceStart.ContainsNaN() || Hit.TraceEnd.ContainsNaN()) return false;
        FHitResult Live;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(FieldBite),true,Pawn);
        Q.bReturnFaceIndex=true;
        Q.bFindInitialOverlaps=true;
        return Pawn->GetWorld()->SweepSingleByChannel(Live,Hit.TraceStart,Hit.TraceEnd,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(float(Tether::FShot::RadiusCm)),Q) &&
            Live.IsValidBlockingHit() && Live.GetComponent()==Hit.GetComponent() &&
            Live.Item==Hit.Item && Live.ImpactPoint.Equals(Hit.ImpactPoint,.1);
    }
    // Synchronous host callback for a hit from the device sweep. The same
    // stored trace is checked again independently of any later view direction.
    static bool Resolve(APawn* Pawn,const FHitResult& Hit,Tether::FSupport& Out)
    {
        Out={};
        GrappleGround::Profile Lip{};
        const auto Refuse=[&](const TCHAR* Reason)
        {
#if UE_BUILD_DEVELOPMENT
            static const bool Review=FParse::Param(FCommandLine::Get(),TEXT("TetherReview"));
            if (Review) UE_LOG(LogTemp,Display,TEXT("TETHER_GROUND refusal=%s point=%s rock=%.5f normal=%.4f approach=%.4f fore=%.3f heel=%.3f back=%.3f left=%.3f right=%.3f"),
                Reason,*Hit.ImpactPoint.ToString(),Lip.Bedrock,Lip.NormalZ,Lip.Approach,Lip.Fore,Lip.Heel,Lip.Back,Lip.Left,Lip.Right);
#else
            (void)Reason;
#endif
            return false;
        };
        if (!IsValid(Pawn) || !Pawn->HasAuthority() || Pawn->GetNetMode()!=NM_Standalone ||
            !Pawn->IsPlayerControlled() || !Hit.IsValidBlockingHit() || Hit.ImpactPoint.ContainsNaN() ||
            Hit.TraceStart.ContainsNaN() || Hit.TraceEnd.ContainsNaN() || Hit.ImpactNormal.ContainsNaN() || !Hit.ImpactNormal.IsNormalized())
            return Refuse(TEXT("authority-or-hit"));
#if UE_BUILD_DEVELOPMENT
        auto* PC=Cast<AHorizonController>(Pawn->GetController());
        if (PC && PC->TrainingPier && PC->TrainingPier->Beam.Get()==Hit.GetComponent())
            return PC->GetCharacter()==Pawn && PC->TrainingPier->Resolve(*PC->GetCharacter(),Hit,Out);
#endif
        auto* Island=Cast<AIsland>(Hit.GetActor());
        auto* Ground=Cast<UGenesisTerrain>(Hit.GetComponent());
        if (!IsValid(Island) || !IsValid(Ground) || !Island->HasAuthority() || !Island->Ready ||
            Island->GetWorld()!=Pawn->GetWorld() || Island->Surface.Get()!=Ground ||
            Ground->GetOwner()!=Island || !Ground->IsRegistered() || !Ground->IsQueryCollisionEnabled() ||
            Ground->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
            Ground->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
            !Island->WorldId.IsValid() || !Island->IsWildwood() || Island->IsShowcase() ||
            Island->AuthoredRevision!=1 || Island->Recipe.ForestVersion!=2) return Refuse(TEXT("surface"));
        const auto* Field=Island->ReadyValley();
        const FVector P=Hit.ImpactPoint;
        const FVector Local=Island->GetActorTransform().InverseTransformPosition(P);
        if (!Field || Local.ContainsNaN() || Local.Z<120. ||
            FVector::DistSquared(P,Pawn->GetActorLocation())>2500.*2500.) return Refuse(TEXT("range"));
        const auto Soil=Field->At(Local.X*.01,Local.Y*.01);
        if (!Soil) return Refuse(TEXT("unknown"));
        Lip.Bedrock=Soil->Bedrock;
        Lip.NormalZ=Hit.ImpactNormal.Z;
        if (Lip.Bedrock<.25) return Refuse(TEXT("substrate"));
        if (FMath::Abs(100.*Soil->ElevationM-Local.Z)>1.) return Refuse(TEXT("elevation"));

        const FVector Into=(FVector(Hit.TraceEnd)-FVector(Hit.TraceStart)).GetSafeNormal();
        const FVector Along=Into.GetSafeNormal2D();
        if (Along.IsNearlyZero()) return Refuse(TEXT("vertical"));
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Along);
        const auto* State=Island->GetWorld()->GetGameState();
        const double Clock=State ? State->GetServerWorldTimeSeconds() : Island->GetWorld()->GetTimeSeconds();
        if (!FMath::IsFinite(Clock)) return Refuse(TEXT("clock"));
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
        Lip.Approach=-FVector::DotProduct(Into,Hit.ImpactNormal);
        double Centre;
        if (!Sample(0,0,Centre) || FMath::Abs(Centre)>1. || !Sample(-85,0,Lip.Fore) ||
            !Sample(25,0,Lip.Heel) || !Sample(85,0,Lip.Back) || !Sample(25,-20,Lip.Left) ||
            !Sample(25,20,Lip.Right)) return Refuse(TEXT("dry-floor"));
        if (!Lip.Seats()) return Refuse(TEXT("shape"));

        FHitResult Physical;
        FCollisionQueryParams Test(SCENE_QUERY_STAT(GrappleSeat),true,Pawn);
        Test.bReturnFaceIndex=true;
        if (!Island->GetWorld()->LineTraceSingleByChannel(Physical,P+FVector(0,0,24),P-FVector(0,0,6),
            ECC_Visibility,Test) || !Physical.IsValidBlockingHit() || Physical.GetComponent()!=Ground ||
            !Physical.ImpactPoint.Equals(P,1.) || FVector::DotProduct(Physical.ImpactNormal,Hit.ImpactNormal)<.995)
            return Refuse(TEXT("physical"));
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
