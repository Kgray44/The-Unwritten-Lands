#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "CollisionShape.h"

namespace LandscapeWalk
{
inline bool Requested(const UWorld* W)
{
    if (!W || W->WorldType!=EWorldType::Game || !W->IsNetMode(NM_Standalone) ||
        FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return false;
    for (const TCHAR* Flag:{TEXT("LandscapeWalk"),TEXT("WaymarkTest"),TEXT("unattended"),
                            TEXT("RenderOffscreen"),TEXT("game"),TEXT("Deterministic"),TEXT("FaceControls")})
        if (!FParse::Param(FCommandLine::Get(),Flag)) return false;
    return true;
}

// Diagnostics in the private walk only. Keep the original Audit and its
// acceptance condition intact. Never move an actor or change collision.
// The source HISM is still present when its visual proxy is hidden.
inline void ProbeTrunks(UWorld* W,int Frame)
{
    using FTreeBatch=UHierarchicalInstancedStaticMeshComponent;
    FTreeBatch* Stock=nullptr;
    int Sources=0;
    for (TActorIterator<AIsland> It(W);It;++It)
    {
        TArray<FTreeBatch*> Groups;
        It->GetComponents(Groups);
        for (auto* Group:Groups)
        {
            if (Group->HasAnyFlags(RF_Transient) && Group->IsRegistered() &&
                Group->GetStaticMesh()==It->Spruce && Group->GetInstanceCount()>=16 &&
                Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
            {
                Stock=Group;
                ++Sources;
            }
        }
    }
    if (Sources!=1 || !Stock)
    {
        UE_LOG(LogTemp,Error,TEXT("LANDSCAPE ambiguous stock sources=%d"),Sources);
        return;
    }
    const auto* Character=Cast<ACharacter>(W->GetFirstPlayerController()->GetPawn());
    const UCapsuleComponent* Walker=Character ? Character->GetCapsuleComponent() : nullptr;
    if (!Walker)
    {
        UE_LOG(LogTemp,Error,TEXT("LANDSCAPE missing walker capsule"));
        return;
    }
    const FCollisionShape Shape=Walker->GetCollisionShape();
    const FCollisionQueryParams Simple(SCENE_QUERY_STAT(LLStem),false);
    const int N=Stock->GetInstanceCount();
    UE_LOG(LogTemp,Display,TEXT("LANDSCAPE source frame=%d count=%d visible=%d visibility=%d pawn=%d"),
           Frame,N,Stock->IsVisible(),Stock->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block,
           Stock->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block);
    bool CheckedMiss=false;
    for (int I=0;I<16;++I)
    {
        const int Target=I*N/16;
        FTransform T;
        if (!Stock->GetInstanceTransform(Target,T,true)) continue;
        const FVector P=T.TransformPosition(FVector(4.,-2.,100.));
        const FVector Across=T.TransformVector(FVector(32.,0.,0.));
        const FVector Wide=T.TransformVector(FVector(180.,0.,0.));
        const auto Classify=[&](const FHitResult& Hit,bool Blocked)
        {
            if (!Blocked) return -2;
            if (Hit.GetComponent()!=Stock) return -3;
            return Hit.Item;
        };
        const auto Ray=[&](ECollisionChannel Channel,const FVector& V,FHitResult& Hit)
        {
            const bool Blocked=W->LineTraceSingleByChannel(Hit,P-V,P+V,Channel);
            return Classify(Hit,Blocked);
        };
        FHitResult WorldHit,PawnHit,WideHit,DirectHit;
        const int Visible=Ray(ECC_Visibility,Across,WorldHit);
        const bool PawnBlock=W->LineTraceSingleByChannel(PawnHit,P-Across,P+Across,ECC_Pawn,Simple);
        const int Pawn=Classify(PawnHit,PawnBlock);
        const int Long=Ray(ECC_Visibility,Wide,WideHit);
        const auto* Body=Stock->GetBodyInstance(NAME_None,false,Target);
        const bool Valid=Body && Body->IsValidBodyInstance();
        const bool Direct=Valid && Body->LineTrace(DirectHit,P-Across,P+Across,false,false);
        // Distinguish complex/default visibility, gameplay collision,
        // indexed body and displacement of the physical pose. The direct
        // sweep is isolated from adjacent terrain and other obstacles.
        FHitResult SimpleHit,OppositeHit,SweepHit;
        const bool SimpleBlock=W->LineTraceSingleByChannel(SimpleHit,P-Across,P+Across,ECC_Visibility,Simple);
        const bool ReverseBlock=W->LineTraceSingleByChannel(OppositeHit,P+Across,P-Across,ECC_Visibility,Simple);
        const FVector Reach=Across.GetSafeNormal()*(Across.Size()+Walker->GetScaledCapsuleRadius()+2.);
        const bool Swept=Valid && Body->Sweep(SweepHit,P-Reach,P+Reach,FQuat::Identity,Shape,false);
        const double Shift=Valid ? FVector::Distance(Body->GetUnrealWorldTransform().GetLocation(),T.GetLocation()) : -1.;
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE stem frame=%d sample=%d simple=%d reverse=%d sweep=%d shift_cm=%.5f complex_default=%d"),
               Frame,I,Classify(SimpleHit,SimpleBlock),Classify(OppositeHit,ReverseBlock),
               int(Swept && !SweepHit.bStartPenetrating),Shift,int(FCollisionQueryParams::DefaultQueryParam.bTraceComplex));
        // Hold centre, half-length, pose and query scene constant. The
        // original local X ray meets the capsule surface almost exactly
        // at its local box face. An oblique diameter has a finite gap
        // between entering that box and reaching the same cylinder.
        // Retain the original measurements above, including every miss.
        int CrossWorld=0,CrossSimple=0,CrossPawn=0,CrossBody=0;
        int CapsuleWorld=0,CapsuleBody=0;
        TArray<FHitResult> Touches;
        FCollisionQueryParams WalkParams(SCENE_QUERY_STAT(LLWalk),false,Character);
        WalkParams.bFindInitialOverlaps=true;
        const FCollisionObjectQueryParams Physical(Stock->GetCollisionObjectType());
        for (int Arm=0;Arm<4;++Arm)
        {
            const double X=Arm<2 ? 4. : -3.;
            const double Y=Arm<2 ? 3. : 4.;
            const FVector Unit=T.TransformVector(FVector(X,Y,0.)).GetSafeNormal()*(Arm%2 ? -1. : 1.);
            const FVector V=Unit*Across.Size();
            const FVector A=P-V,Z=P+V;
            FHitResult CrossHit;
            if (Ray(ECC_Visibility,V,CrossHit)==Target) CrossWorld|=1<<Arm;
            if (W->LineTraceSingleByChannel(CrossHit,A,Z,ECC_Visibility,Simple) &&
                CrossHit.GetComponent()==Stock && CrossHit.Item==Target) CrossSimple|=1<<Arm;
            if (W->LineTraceSingleByChannel(CrossHit,A,Z,ECC_Pawn,Simple) &&
                CrossHit.GetComponent()==Stock && CrossHit.Item==Target) CrossPawn|=1<<Arm;
            if (Valid && Body->LineTrace(CrossHit,A,Z,false,false) &&
                !CrossHit.bStartPenetrating) CrossBody|=1<<Arm;

            // Include the physical stand through the world's scene query,
            // even if the same segment also intersects the ground. These
            // are isolated contact tests, not proof of a navigable route.
            const FVector Travel=Unit*Reach.Size();
            if (Valid && Body->Sweep(CrossHit,P-Travel,P+Travel,FQuat::Identity,Shape,false) &&
                !CrossHit.bStartPenetrating) CapsuleBody|=1<<Arm;
            Touches.Reset();
            W->SweepMultiByObjectType(Touches,P-Travel,P+Travel,FQuat::Identity,Physical,Shape,WalkParams);
            for (const FHitResult& Touch:Touches)
            {
                if (Touch.GetComponent()==Stock && Touch.Item==Target && !Touch.bStartPenetrating)
                    CapsuleWorld|=1<<Arm;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE diameters frame=%d sample=%d world=%d simple=%d pawn=%d direct=%d scene_sweep=%d body_sweep=%d"),
               Frame,I,CrossWorld,CrossSimple,CrossPawn,CrossBody,CapsuleWorld,CapsuleBody);
        // LineTraceComponent traverses all bodies. Limit it to one control
        // and one failed ray in each warmup sample.
        int Component=-4;
        if (!I || (Visible!=Target && !CheckedMiss))
        {
            FHitResult ComponentHit;
            const bool Found=Stock->LineTraceComponent(ComponentHit,P-Across,P+Across,
                                                        FCollisionQueryParams::DefaultQueryParam);
            Component=Classify(ComponentHit,Found);
            CheckedMiss|=Visible!=Target;
        }
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE probe frame=%d sample=%d target=%d world=%d pawn=%d wide=%d component=%d body=%d item=%d start=%d world_cm=%.3f direct_cm=%.3f"),
               Frame,I,Target,Visible,Pawn,Long,Component,Valid ? int(Direct) : -1,
               Direct ? DirectHit.Item : -2,int(WorldHit.bStartPenetrating),WorldHit.Distance,DirectHit.Distance);
    }
}

// Fixed 24 Hz. Controller keys drive all travel. A scripted turn uses
// control rotation, with the normal camera rig and the possessed character.
inline void Advance(UWorld* W,int& Counter,bool Active,bool Ready,bool Transition)
{
    auto* PC=Cast<AHorizonController>(W->GetFirstPlayerController());
    if (!PC || !PC->GetPawn() || !PC->PlayerCameraManager)
    {
        if (W->GetTimeSeconds()>30.) FPlatformMisc::RequestExitWithStatus(false,2);
        return;
    }
    const int Frame=Counter++;
    const bool Timing=FParse::Param(FCommandLine::Get(),TEXT("LandscapeTiming"));
    if (Timing && (Frame==26 || Frame==365)) ProbeTrunks(W,Frame);
    const bool Valley=!Timing && FParse::Param(FCommandLine::Get(),TEXT("LandscapeValley"));
    constexpr int Hold=6*288;
    const int Raw=Frame-432;
    const bool AtFord=Valley && Raw>=159 && Raw<159+Hold;
    if (Valley && Raw>=159+Hold)
    {
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE valley END active=%d ready=%d"),Active,Ready);
        FPlatformMisc::RequestExitWithStatus(false,Active && !Ready ? 2 : 0);
        return;
    }
    const int T=AtFord ? -10000 : Raw;
    if (AtFord && Raw==159)
    {
        // Look upstream from the actual ford. Rotate the ordinary camera
        // without altering the walker, terrain, weather clock or lens.
        TActorIterator<AIsland> It(W);
        if (!It) return;
        const auto Path=It->TraceCreekCourse();
        const FVector Feet=PC->GetPawn()->GetActorLocation();
        int Closest=INDEX_NONE;
        double Limit=1200.;
        for (int I=0;I<Path.Num();++I)
        {
            const double D=FVector::Dist2D(Feet,Path[I]);
            if (D<Limit) { Closest=I; Limit=D; }
        }
        if (Closest==INDEX_NONE)
        {
            UE_LOG(LogTemp,Error,TEXT("LANDSCAPE ford missed"));
        }
        else
        {
            int J=Closest;
            while (J>0 && FVector::Dist2D(Feet,Path[J])<1350.) --J;
            const double Yaw=(Path[J]-Feet).Rotation().Yaw;
            PC->SetControlRotation(FRotator(-6.,Yaw,0.));
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE valley hold=1728 distance_cm=%.2f upstream=%.3f"),Limit,Yaw);
        }
    }
    auto Key=[PC](FKey K,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
    };
    if (T==0 && Active && !Ready)
    {
        UE_LOG(LogTemp,Error,TEXT("LANDSCAPE walk appearance late at %d"),Frame);
    }
    if (T==5) { Key(EKeys::A,true); Key(EKeys::S,true); }
    if (T==53) Key(EKeys::S,false);
    if (T==116) Key(EKeys::A,false);
    if (T==125 || T==126 || T==435 || T==436) Key(EKeys::V,T==125 || T==435);
    if (T>=136 && T<=180)
    {
        const double Yaw=180.*FMath::Min(T-136,180-T)/22.;
        PC->SetControlRotation(FRotator(-12.,Yaw,0.));
    }
    if (T==195) Key(EKeys::D,true);
    if (T==258) Key(EKeys::W,true);
    if (T==306) Key(EKeys::D,false);
    if (T==315) PC->SetControlRotation(FRotator(-4.,0.,0.));
    if (T==337) Key(EKeys::LeftShift,true);
    if (T==678) {Key(EKeys::W,false); Key(EKeys::LeftShift,false);}
    if (T>=693 && T<=717) PC->SetControlRotation(FRotator(-6.,(T-693)*7.5,0.));
    if (T==743) Key(EKeys::W,true);
    if (T==797) Key(EKeys::W,false);
    if (T>=808 && T<=832) PC->SetControlRotation(FRotator(-5.,(T-808)*7.5+180.,0.));
    // Keep the ordinary spawn heading and beach arrival. End the return
    // turn a little to the left so the walker does not mask the sea gate.
    if (T>=833 && T<=841) PC->SetControlRotation(FRotator(-5.,-2.*(T-832),0.));
    const FKey Faces[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    const int Face=AtFord ? Raw-159 : T-850;
    if (Face>=0 && Face<5*288 && Face%288<=1) Key(Faces[Face/288],Face%288==0);
    if (AtFord && (Face==1440 || Face==1441)) Key(EKeys::Two,Face==1440);
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("LandscapeFilm"));
    if (Timing && T>=0)
    {
        // Real wall interval between successive game-thread ticks. The
        // simulation itself advances at 24 Hz regardless of hardware pace.
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE timing frame=%d clock=%.9f"),Frame,FPlatformTime::Seconds());
    }
    const bool Still=Frame==26 || Frame==152 || T==0 || T==48 || T==107 || T==133 ||
        T==159 || T==176 || T==215 || T==252 || T==322 || T==355 || T==372 || T==397 || T==460 || T==520 ||
        T==689 || T==705 || T==738 || T==803 || T==820 || T==843 || (Face>=0 && Face%288==277);
    const bool Motion=Film && ((T>=12 && T<120) || (T>=532 && T<676));
    if (!Active && T<0)
    {
        int Swap=-1;
        if (FParse::Value(FCommandLine::Get(),TEXT("LandscapeSwap="),Swap) && Swap>=4 && Swap<429)
            Transition=Frame>=Swap-4 && Frame<=Swap+3;
    }
    if (Still || Motion || Transition)
    {
        const FVector Pawn=PC->GetPawn()->GetActorLocation();
        auto* Camera=PC->PlayerCameraManager.Get();
        const FVector Eye=Camera->GetCameraLocation();
        const FRotator Angle=Camera->GetCameraRotation();
        TActorIterator<AIsland> It(W);
        if (!It) return;
        const auto S=It->SampleEnvironment(Pawn);
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE shot=%04d ready=%d digest=%08x pawn=%s eye=%s angle=%s fov=%.3f first=%d floor=%.3f face=%s rain=%.5f wind=%.4f valid=%d dt=%.9f seconds=%.6f wx=%.4f wy=%.4f wet=%.5f elevation=%.3f yaw=%.3f light=%.4f"),
            Frame,Ready,It->Digest,*Pawn.ToString(),*Eye.ToString(),*Angle.ToString(),Camera->GetFOVAngle(),
            PC->FirstPersonWalk(),S.FloorZ,*S.Climate.Title,S.Rain,S.Wind.Size(),S.bValid,
            W->GetDeltaSeconds(),S.ServerSeconds,S.Wind.X,S.Wind.Y,S.Wetness,S.Climate.Elevation,
            S.Climate.Yaw,S.Climate.Light);
        if (!Timing)
        {
            const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("LandscapeWalk"));
            IFileManager::Get().MakeDirectory(*Folder,true);
            const FString Path=Folder/FString::Printf(TEXT("%s-%04d.png"),Active ? TEXT("Stand") : TEXT("Stock"),Frame);
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileExists(*Path))
            {
                UE_LOG(LogTemp,Error,TEXT("LANDSCAPE skipped occupied image frame=%d"),Frame);
                return;
            }
            FScreenshotRequest::RequestScreenshot(Path,false,false,false,FIntRect(),true);
        }
    }
    if (!AtFord && Face==1440)
    {
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE walk END active=%d ready=%d"),Active,Ready);
        FPlatformMisc::RequestExitWithStatus(false,Active && !Ready ? 2 : 0);
    }
}
}
#endif
