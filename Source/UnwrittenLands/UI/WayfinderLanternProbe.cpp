#if UE_BUILD_DEVELOPMENT
#include "WayfinderHUD.h"
#include "WayfinderMenu.h"
#include "../Verdant/Biosphere/Woodland.h"
#include "../Verdant/LanternRules.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "Misc/App.h"

bool AWayfinderHUD::ProbeLanternCommand(const FString& Command)
{
    const TCHAR* Cmd=FCommandLine::Get();
    FString Dir;
    if (!FApp::IsUnattended() || !FParse::Param(Cmd,TEXT("GenesisPackageSmoke")) ||
        !FParse::Param(Cmd,TEXT("LanternTwinSmoke")) || !FParse::Param(Cmd,TEXT("RenderOffscreen")) ||
        !FParse::Param(Cmd,TEXT("SaveToUserDir")) || !FParse::Value(Cmd,TEXT("UserDir="),Dir) ||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-Lantern")) ||
        !Session || !Session->PC.IsValid() || GetNetMode()!=NM_Standalone) return false;
    auto* PC=Session->PC.Get();
    if (Command==TEXT("LanternOpen")) { if (!Menu) OpenFieldMenu(); return Menu.IsValid(); }
    const bool Motion=Command.StartsWith(TEXT("LanternMotion"));
    if (!Command.StartsWith(TEXT("LanternSite")) && !Motion)
    {
        const TCHAR* Label=Command==TEXT("LanternValleys") ? TEXT("Explore Verdant Valleys") :
            Command==TEXT("LanternTwin") ? TEXT("Wildwood \u2014 Lantern Hollow") : Command==TEXT("LanternControl") ? TEXT("Wildwood") :
            Command==TEXT("LanternResume") ? TEXT("Return to the world") : Command==TEXT("LanternReturn") ? TEXT("Return to Windward") :
            Command==TEXT("LanternLeave") ? TEXT("Leave Wildwood") : nullptr;
        if (!Label || !Menu) return false;
        const int32 Index=Menu->Rows.IndexOfByPredicate([&](const FFieldRow& Row){return Row.Label==Label && !!Row.Execute;});
        if (Index==INDEX_NONE) return false;
        Menu->FocusRow(Index); Menu->Choose(Index); return true;
    }
    auto* Island=Session->Island(); auto* Walker=PC->GetCharacter();
    if (!Island || !Walker || Menu || !Island->Ready || !Verdant::Lantern::Rules::Control(Island->Recipe.Seed,Island->Digest,Island->Recipe.ForestVersion,Island->Recipe.BankEdition)) return false;
    const auto* Grid=Island->ReadyValley(); const auto* Stand=Island->ReadyCanopy();
    if (!Grid || !Stand || !Verdant::Lantern::Rules::Control(Island->Recipe.Seed,Island->Digest,Island->Recipe.ForestVersion,Island->Recipe.BankEdition,Grid->Producer)) return false;
    if (Motion)
    {
        const FString Phase=Command.RightChop(13);
        if (Phase!=TEXT("Start") && Phase!=TEXT("Walk") && Phase!=TEXT("Run") && Phase!=TEXT("Look")) return false;
        if (Phase==TEXT("Look")) PC->SetControlRotation(PC->GetControlRotation()+FRotator(-8.,45.,0.));
        const FVector P=Walker->GetActorLocation();
        UE_LOG(LogTemp,Display,TEXT("LANTERN_MOTION phase=%s xyz=%.3f,%.3f,%.3f speed=%.3f yaw=%.3f"),*Phase,P.X,P.Y,P.Z,Walker->GetVelocity().Size2D(),PC->GetControlRotation().Yaw);
        return true;
    }
    const FString Name=Command.RightChop(11);
    FVector Best=Walker->GetActorLocation(); double BestScore=-1.e30; bool Found=Name==TEXT("Spawn") || Name==TEXT("Ground");
    double Yaw=Name==TEXT("High") ? 145. : Name==TEXT("Bank") ? 30. : -23.;
    const double Pitch=Name==TEXT("Ground") ? -57. : Name==TEXT("High") ? -9. : 0.;
    if (!Found)
    {
        const auto* Capsule=Walker->GetCapsuleComponent(); FCollisionQueryParams Params; Params.AddIgnoredActor(Walker);
        const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
        const auto Origin=Island->GetActorTransform();
        const bool RockPair=Name==TEXT("RockLow") || Name==TEXT("RockHigh");
        if (RockPair)
        {
            TArray<UHierarchicalInstancedStaticMeshComponent*> Groups; Island->GetComponents(Groups);
            FVector WinningLow,WinningHigh,WinningCenter; FHitResult WinningHit; bool Safe=false;
            for (auto* B:Groups)
            {
                if (!B || B->GetStaticMesh()!=Island->Boulder || !B->IsQueryCollisionEnabled() || B->ComponentHasTag(TEXT("LanternVisual"))) continue;
                const auto Bounds=B->GetStaticMesh()->GetBoundingBox();
                for (int K=0;K<B->GetInstanceCount();++K)
                {
                    FTransform Pose; if (!B->GetInstanceTransform(K,Pose,true)) continue;
                    const FVector Center=Pose.TransformPosition(Bounds.GetCenter());
                    const FVector Local=Origin.InverseTransformPosition(Center);
                    const auto Site=Grid->At(Local.X*.01,Local.Y*.01);
                    if (!Site || Site->ElevationM<4. || Site->SlopeRad<.08 || Site->SlopeRad>.42) continue;
                    const double Score=Site->Bedrock+Site->SlopeRad;
                    if (Score<=BestScore) continue;
                    const FVector Direction=Origin.TransformVectorNoScale(FVector(Site->NormalX,Site->NormalY,0.)).GetSafeNormal();
                    if (Direction.IsNearlyZero()) continue;
                    const double Radius=Bounds.GetExtent().Size2D()*Pose.GetMaximumAxisScale()+160.;
                    auto Foot=[&](FVector P,FVector& Out){
                        double Z; if (!Island->FloorAt(P,Z)) return false;
                        P.Z=Z+Capsule->GetScaledCapsuleHalfHeight()+4.;
                        const auto E=Island->SampleEnvironment(P);
                        if (!E.bValid || E.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,Shape,Params)) return false;
                        Out=P; return true;
                    };
                    FVector A,Z; if (!Foot(Center+Direction*Radius,A) || !Foot(Center-Direction*Radius,Z)) continue;
                    if (A.Z>Z.Z) Swap(A,Z);
                    FHitResult Hit;
                    if (Z.Z-A.Z<35. || !B->LineTraceComponent(Hit,A+FVector(0,0,35),Center,Params) || Hit.Item!=K) continue;
                    WinningLow=A; WinningHigh=Z; WinningCenter=Center; WinningHit=Hit; BestScore=Score; Safe=true;
                }
            }
            if (!Safe) return false;
            Best=Name==TEXT("RockLow") ? WinningLow : WinningHigh;
            Yaw=(WinningCenter-Best).Rotation().Yaw; Found=true;
            UE_LOG(LogTemp,Display,TEXT("LANTERN_ROCK_CONTACT name=%s item=%d low=%.3f,%.3f,%.3f high=%.3f,%.3f,%.3f hit=%.3f,%.3f,%.3f normal=%.6f,%.6f,%.6f"),
                *Name,WinningHit.Item,WinningLow.X,WinningLow.Y,WinningLow.Z,WinningHigh.X,WinningHigh.Y,WinningHigh.Z,
                WinningHit.ImpactPoint.X,WinningHit.ImpactPoint.Y,WinningHit.ImpactPoint.Z,WinningHit.ImpactNormal.X,WinningHit.ImpactNormal.Y,WinningHit.ImpactNormal.Z);
        }
        if (!RockPair) for (int X=-456;X<=456;X+=8) for (int Y=-456;Y<=456;Y+=8)
        {
            if (X*X+Y*Y>456*456 || X*X+Y*Y<2500) continue;
            const auto Site=Grid->At(X,Y); const auto Shade=Stand->At(*Grid,X,Y);
            if (!Site || !Shade || Site->SlopeRad>.50 || Site->ElevationM<3.) continue;
            double Score=-1.e30;
            if (Name==TEXT("Dense")) Score=Shade->Shade*5.+Site->Moisture-.001*(FMath::Abs(X-96)+FMath::Abs(Y-64));
            else if (Name==TEXT("Edge")) Score=1.-FMath::Abs(Shade->Shade-.36)-.0006*(FMath::Abs(X-128)+FMath::Abs(Y+64));
            else if (Name==TEXT("Clearing")) Score=1.-Shade->Shade+.30*Site->Soil-.0007*(FMath::Abs(X+96)+FMath::Abs(Y-96));
            else if (Name==TEXT("Rock")) Score=Site->Bedrock+Site->SlopeRad-.0005*(FMath::Abs(X-160)+FMath::Abs(Y+96));
            else if (Name==TEXT("Bank") || Name==TEXT("Bend")) Score=-(FMath::Abs(Site->ChannelM-6.)+.005*(FMath::Abs(X-(Name==TEXT("Bend") ? 52 : -160))+FMath::Abs(Y-64)));
            else if (Name==TEXT("High")) Score=Site->ElevationM+.1*Site->Exposure;
            else if (Name==TEXT("Offtrail")) Score=-(FMath::Abs(X+280)+FMath::Abs(Y+232));
            else return false;
            if (Score<=BestScore) continue;
            FVector Candidate=Origin.TransformPosition(FVector(X*100.,Y*100.,0.)); double Z;
            if (!Island->FloorAt(Candidate,Z)) continue;
            Candidate.Z=Z+Capsule->GetScaledCapsuleHalfHeight()+4.;
            const auto Environment=Island->SampleEnvironment(Candidate);
            if (!Environment.bValid || Environment.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,Shape,Params)) continue;
            if (Name==TEXT("Offtrail"))
            {
                bool Clear=true;
                for (int M=1;M<=24;++M)
                {
                    FVector Step=Candidate+FRotator(0,Yaw,0).Vector()*(M*100.); double Floor;
                    if (!Island->FloorAt(Step,Floor)) { Clear=false; break; }
                    Step.Z=Floor+Capsule->GetScaledCapsuleHalfHeight()+4.;
                    const auto E=Island->SampleEnvironment(Step);
                    if (!E.bValid || E.Water.Valid || FMath::Abs(Step.Z-Candidate.Z)>1000. || GetWorld()->OverlapBlockingTestByChannel(Step,FQuat::Identity,ECC_Pawn,Shape,Params)) { Clear=false; break; }
                }
                if (!Clear) continue;
            }
            Best=Candidate; BestScore=Score; Found=true;
        }
        if (!Found || !Walker->TeleportTo(Best,FRotator(0,Yaw,0))) return false;
        Walker->GetCharacterMovement()->StopMovementImmediately();
        Best=Walker->GetActorLocation();
    }
    PC->SetControlRotation(FRotator(Pitch,Yaw,0));
    UE_LOG(LogTemp,Display,TEXT("LANTERN_SITE name=%s twin=%d xyz=%.3f,%.3f,%.3f camera=%.3f,%.3f FOV=%.3f"),*Name,int(Island->LanternComparison),Best.X,Best.Y,Best.Z,Pitch,Yaw,PC->PlayerCameraManager ? PC->PlayerCameraManager->GetFOVAngle() : 0.f);
    return true;
}
#endif
