#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../WildwoodStudio/StudioVendorGrassTrialNative.h"
#include "../WildwoodStudio/StudioCaptureReadiness.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace WildwoodStudio
{
// Private disposable real world diagnostic: no hidden source geometry, no world
// weather writes, no fabricated player/position injection into the material.
struct FStudioClovirenLifecycleWitness
{
    bool Step(AIsland& Site,APlayerController& PC)
    {
        const double Now=FPlatformTime::Seconds();if(!Started)Started=Now;
        if(Now-Started>180.)return Finish(PC,false,TEXT("bounded_actual_lifecycle_deadline"));
        if(!Camera.IsValid()){
            auto* C=Cast<ACharacter>(PC.GetPawn());if(!C||!Grounded(Site,*C))return true;
            const FVector Local=Site.GetActorTransform().InverseTransformPosition(C->GetActorLocation())*.01;
            FStudioVendorInteractionPatch P;if(!Site.StudioVendorInteractionPatch(FVector2D(Local.X,Local.Y),0,P))return true;
            if(!SelectSeat(Site,*C,P))return true; // no alternative synthetic patch
            Pawn=C;Original=C->GetActorTransform();Patch=P;OriginalView=PC.GetViewTarget();
            auto* Cam=Site.GetWorld()->SpawnActor<ACameraActor>();if(!Cam)return Finish(PC,false,TEXT("actual_camera_unavailable"));Camera=Cam;
            Cam->SetActorLocationAndRotation(Eye,Aim);Cam->GetCameraComponent()->SetFieldOfView(45.f);PC.SetViewTarget(Cam);
            if(!C->TeleportTo(NearSeat,C->GetActorRotation(),false,false))return Finish(PC,false,TEXT("actual_near_seat_refused"));
            Directory=FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("StudioClovirenLifecycle");
            if(IFileManager::Get().DirectoryExists(*Directory)||!IFileManager::Get().MakeDirectory(*Directory,true))return Finish(PC,false,TEXT("fresh_capture_directory_required"));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_LIFECYCLE_BEGIN id=%016llx source=%016llx local=%.6f,%.6f near_world=%.6f,%.6f,%.6f far_world=%.6f,%.6f,%.6f physical_seats=1 source_registered=1 diagnostic_relocation=1 no_locomotion_claim=1"),Patch.Id,Patch.Source,Patch.LocalM.X,Patch.LocalM.Y,NearSeat.X,NearSeat.Y,NearSeat.Z,FarSeat.X,FarSeat.Y,FarSeat.Z);
            ReadyAt=Now+1.5;return true;
        }
        auto* C=Pawn.Get();auto* Cam=Camera.Get();if(!C||!Cam||!PC.IsLocalController())return Finish(PC,false,TEXT("original_actual_player_lost"));
        if(!Pending.IsEmpty()){
            if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=RequestFrame||IFileManager::Get().FileSize(*Pending)<8192)return true;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_LIFECYCLE_COMMIT stage=%d repeat=%d frame=%llu bytes=%lld"),Stage,Repeat,GFrameCounter,IFileManager::Get().FileSize(*Pending));Pending.Reset();
            if(++Repeat==2){Repeat=0;if(++Stage==5)return Finish(PC,true,TEXT("real_rasters_pending_independent_optical"));
                switch(Stage){
                case 1:if(PC.GetPawn()!=C)return Finish(PC,false,TEXT("actual_unpossess_owner_mismatch"));PC.UnPossess();break;
                case 2:if(PC.GetPawn())return Finish(PC,false,TEXT("free_camera_has_pawn"));PC.Possess(C);break;
                case 3:if(PC.GetPawn()!=C||!C->TeleportTo(FarSeat,C->GetActorRotation(),false,false))return Finish(PC,false,TEXT("actual_depart_seat_refused"));break;
                case 4:if(PC.GetPawn()!=C||!C->TeleportTo(NearSeat,C->GetActorRotation(),false,false))return Finish(PC,false,TEXT("actual_reenter_seat_refused"));break;
                default:return Finish(PC,false,TEXT("invalid_lifecycle_stage"));}
                PC.SetViewTarget(Cam);
            }
            ReadyAt=Now+1.5;return true;
        }
        if(Now<ReadyAt)return true;
        const bool NoPawn=Stage==1;if(NoPawn?PC.GetPawn()!=nullptr:PC.GetPawn()!=C)return Finish(PC,false,TEXT("actual_possession_state_mismatch"));
        if(!NoPawn&&!Grounded(Site,*C))return true;
        const FVector Desired=Stage==3?FarSeat:NearSeat;if(FVector::Dist2D(C->GetActorLocation(),Desired)>5.)return Finish(PC,false,TEXT("actual_character_displaced"));
        FStudioVendorInteractionPatch P;if(!Site.StudioVendorInteractionPatch(Patch.LocalM,Patch.Id,P))return Finish(PC,false,TEXT("exact_registered_patch_missing"));
        if(P.Id!=Patch.Id||P.Source!=Patch.Source||!P.Actual.Equals(Patch.Actual,.001)||P.Grounded==NoPawn)return Finish(PC,false,TEXT("actual_patch_identity_or_grounded_endpoint_changed"));
        // Hold means actual shared owner/readback remains within predeclared
        // calm tolerance, not change a material nor manufacture a weather state.
        if(!WindBound){if(P.OwnerWind.Size()>.1||P.Amplitude>.05)return Finish(PC,false,TEXT("actual_shared_owner_not_calm"));Wind=P.OwnerWind;Direction=P.Direction;Amplitude=P.Amplitude;WindBound=true;}
        if(FVector2D::Distance(P.OwnerWind,Wind)>.05||FMath::Abs(FMath::FindDeltaAngleDegrees(P.Direction,Direction))>2.||FMath::Abs(P.Amplitude-Amplitude)>.01)return Finish(PC,false,TEXT("actual_shared_wind_not_held"));
        const FVector Player(P.Player.R,P.Player.G,P.Player.B);if(NoPawn){if(Player.Size()<1000000.)return Finish(PC,false,TEXT("actual_no_character_not_neutral"));}
        else{const auto* Capsule=C->GetCapsuleComponent();if(!Capsule)return Finish(PC,false,TEXT("actual_capsule_missing"));const FVector Foot=Capsule->GetComponentLocation()-FVector(0,0,Capsule->GetScaledCapsuleHalfHeight());if(FVector::Dist(Foot,Player)>.1)return true;
            const double Radius=FVector::Dist2D(Player,Patch.WorldCenter);if(Stage==3?Radius<150.:Radius>95.)return Finish(PC,false,TEXT("actual_player_outside_expected_influence"));}
        auto* Lens=PC.PlayerCameraManager.Get();if(!Lens||PC.GetViewTarget()!=Cam||!Lens->GetCameraLocation().Equals(Eye,.01)||!Lens->GetCameraRotation().Equals(Aim,.01))return true;
        const FString Name=FString::Printf(TEXT("ClovirenLifecycle-%d-%d"),Stage,Repeat);if(!CaptureReady.Poll(Name))return true;
        FVector2D Min(1.e9,1.e9),Max(-1.e9,-1.e9);for(int32 J=0;J<8;++J){const FVector Corner(J&1?P.Bounds.Max.X:P.Bounds.Min.X,J&2?P.Bounds.Max.Y:P.Bounds.Min.Y,J&4?P.Bounds.Max.Z:P.Bounds.Min.Z);FVector2D Q;if(!PC.ProjectWorldLocationToScreen(Corner,Q,false))return Finish(PC,false,TEXT("actual_projected_source_roi_missing"));Min.X=FMath::Min(Min.X,Q.X);Min.Y=FMath::Min(Min.Y,Q.Y);Max.X=FMath::Max(Max.X,Q.X);Max.Y=FMath::Max(Max.Y,Q.Y);}
        if(Max.X-Min.X<25.||Max.Y-Min.Y<25.)return Finish(PC,false,TEXT("actual_projected_source_too_small"));
        const FBox Body=C->GetComponentsBoundingBox(true);FVector2D BodyMin(1.e9,1.e9),BodyMax(-1.e9,-1.e9);bool BodyVisible=false;
        for(int32 J=0;J<8;++J){const FVector Corner(J&1?Body.Max.X:Body.Min.X,J&2?Body.Max.Y:Body.Min.Y,J&4?Body.Max.Z:Body.Min.Z);FVector2D Q;if(PC.ProjectWorldLocationToScreen(Corner,Q,false)){BodyVisible=true;BodyMin.X=FMath::Min(BodyMin.X,Q.X);BodyMin.Y=FMath::Min(BodyMin.Y,Q.Y);BodyMax.X=FMath::Max(BodyMax.X,Q.X);BodyMax.Y=FMath::Max(BodyMax.Y,Q.Y);}}
        // Negative control excludes the true projected 100cm authored influence
        // plus the source blade envelope at BOTH near/depart seats, and the actual body.
        FVector2D InfluenceMin(1.e9,1.e9),InfluenceMax(-1.e9,-1.e9);
        const double HalfHeight=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        for(const FVector Position:{NearSeat,FarSeat})for(int32 J=0;J<8;++J){const FVector Corner=Position+FVector(J&1?150.:-150.,J&2?150.:-150.,-HalfHeight+(J&4?35.:0.));FVector2D Q;if(PC.ProjectWorldLocationToScreen(Corner,Q,false)){InfluenceMin.X=FMath::Min(InfluenceMin.X,Q.X);InfluenceMin.Y=FMath::Min(InfluenceMin.Y,Q.Y);InfluenceMax.X=FMath::Max(InfluenceMax.X,Q.X);InfluenceMax.Y=FMath::Max(InfluenceMax.Y,Q.Y);}}
        if(InfluenceMin.X>=InfluenceMax.X||InfluenceMin.Y>=InfluenceMax.Y)return Finish(PC,false,TEXT("actual_influence_roi_missing"));
        Pending=Directory/(Name+TEXT(".png"));if(IFileManager::Get().FileExists(*Pending)||FScreenshotRequest::IsScreenshotRequested())return Finish(PC,false,TEXT("fresh_actual_screenshot_unavailable"));
        RequestFrame=GFrameCounter;UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_LIFECYCLE_FRAME stage=%d repeat=%d id=%016llx source=%016llx pawn=%d grounded=%d actual_player=%.6f,%.6f,%.6f owner_wind=%.6f,%.6f amplitude=%.6f direction=%.6f eye=%.6f,%.6f,%.6f aim=%.6f,%.6f,%.6f roi=%.3f,%.3f,%.3f,%.3f body_visible=%d body=%.3f,%.3f,%.3f,%.3f influence=%.3f,%.3f,%.3f,%.3f frame=%llu actual_mpc=1 same_registered_pose=1 optical_contact=0"),Stage,Repeat,P.Id,P.Source,int32(!NoPawn),int32(P.Grounded),Player.X,Player.Y,Player.Z,P.OwnerWind.X,P.OwnerWind.Y,P.Amplitude,P.Direction,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,Min.X,Min.Y,Max.X,Max.Y,int32(BodyVisible),BodyMin.X,BodyMin.Y,BodyMax.X,BodyMax.Y,InfluenceMin.X,InfluenceMin.Y,InfluenceMax.X,InfluenceMax.Y,RequestFrame);
        FScreenshotRequest::RequestScreenshot(Pending,false,false);return true;
    }
private:
    static bool Grounded(AIsland& Site,ACharacter& C){const auto Read=Site.SampleEnvironment(C.GetActorLocation());return C.GetCharacterMovement()&&C.GetCharacterMovement()->IsMovingOnGround()&&Read.bValid&&!Read.Water.Valid;}
    bool SelectSeat(AIsland& Site,ACharacter& C,const FStudioVendorInteractionPatch& P)
    {
        for(const FVector2D Bearing:{FVector2D(1,0),FVector2D(0,1),FVector2D(-1,0),FVector2D(0,-1)}){
            const FVector2D Near=P.LocalM+Bearing*.70,Far=P.LocalM+Bearing*2.5;FVector N,F;
            if(!Site.StudioCoverageSeat(Near,&C,N)||!Site.StudioCoverageSeat(Far,&C,F)||FVector::Dist2D(N,F)>400.)continue;
            const FVector SeatDirection=Site.GetActorTransform().TransformVectorNoScale(FVector(Bearing.X,Bearing.Y,0.)).GetSafeNormal();
            const FVector Target=P.WorldCenter+FVector(0,0,8),Candidate=Target-SeatDirection*245.+FVector(0,0,175.);
            FCollisionQueryParams Params(SCENE_QUERY_STAT(ClovirenLifecycleCamera),true,&C);FHitResult Hit;
            if(Site.GetWorld()->LineTraceSingleByChannel(Hit,Candidate,Target,ECC_Visibility,Params)&&FVector::Dist(Hit.ImpactPoint,Target)>15.)continue;
            NearSeat=N;FarSeat=F;Eye=Candidate;Aim=(Target-Eye).Rotation();return true;
        }return false;
    }
    bool Finish(APlayerController& PC,bool Ok,const TCHAR* Why)
    {
        bool Restored=false;if(auto* C=Pawn.Get()){if(!PC.GetPawn())PC.Possess(C);if(PC.GetPawn()==C){Restored=C->TeleportTo(Original.GetLocation(),Original.Rotator(),false,false);PC.SetViewTarget(OriginalView.IsValid()?OriginalView.Get():C);}}
        if(Ok&&!Restored){Ok=false;Why=TEXT("original_actual_player_restore_failed");}
        if(auto* Cam=Camera.Get())Cam->Destroy();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_LIFECYCLE_END code=%d reason=%s frames=%d original_player_restored=%d native_optical_qualified=0 release=0"),Ok?0:1,Why,Stage*2+Repeat,int32(Restored));FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);return false;
    }
    FStudioVendorInteractionPatch Patch;TWeakObjectPtr<ACharacter> Pawn;TWeakObjectPtr<ACameraActor> Camera;TWeakObjectPtr<AActor> OriginalView;FTransform Original;
    FVector NearSeat,FarSeat,Eye;FRotator Aim;FVector2D Wind;float Direction=0.f,Amplitude=0.f;bool WindBound=false;
    double Started=0.,ReadyAt=0.;int32 Stage=0,Repeat=0;uint64 RequestFrame=0;FString Directory,Pending;FStudioCaptureReadiness CaptureReady;
};
}
#endif
