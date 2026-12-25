#include "WayfinderHUD.h"
#include "WayfinderMenu.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "../WildwoodStudio/ForestArtNative.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/App.h"

void AWayfinderHUD::StartStudioArrivalCurtain()
{
    if(!WildwoodStudio::Visiting(GetWorld())||!Session||!Session->PC.IsValid()||StudioCurtainActive)return;
    const TCHAR* Args=FCommandLine::Get();
    // Explicit unattended cold/settled inspection is deliberately allowed to
    // observe raw scene loading. Ordinary player launches never use this bypass.
    const bool Diagnostic=FApp::IsUnattended()&&(FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage")));
    if(Diagnostic&&!FParse::Param(Args,TEXT("WildwoodStudioCurtainReview")))return;
    auto* PC=Session->PC.Get();
    StudioCurtainActive=true;StudioCurtainStarted=FPlatformTime::Seconds();
    StudioCurtainLastProbe=0.;StudioCurtainReveal=0.;StudioCurtainResidentFrame=0;
    StudioCurtainCompleted=0;StudioCurtainReadyStreak=0;StudioCurtainTexturesReady=false;
    StudioCurtainWitness=MakeShared<WildwoodStudio::ForestArt::FStudioVisualReadiness,ESPMode::ThreadSafe>();
    PC->ReleaseMenuSprint();if(PC->PlayerInput)PC->PlayerInput->FlushPressedKeys();
    // Stack one owned move/look lock, not a global reset. Release exactly our
    // own lock on reveal, menu travel or EndPlay.
    PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);StudioCurtainOwnInput=true;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CURTAIN started frame=%llu"),static_cast<unsigned long long>(GFrameCounter));
}

void AWayfinderHUD::ReleaseStudioArrivalCurtain()
{
    if(StudioCurtainOwnInput&&Session&&Session->PC.IsValid()){
        auto* PC=Session->PC.Get();PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);
        if(PC->PlayerInput)PC->PlayerInput->FlushPressedKeys();
    }
    StudioCurtainOwnInput=false;StudioCurtainActive=false;StudioCurtainWitness.Reset();
}

bool AWayfinderHUD::DrawStudioArrivalCurtain()
{
    if(!StudioCurtainActive)return false;
    if(!WildwoodStudio::Visiting(GetWorld())||!Session||!Session->PC.IsValid()){ReleaseStudioArrivalCurtain();return false;}
    const double Now=FPlatformTime::Seconds();auto* PC=Session->PC.Get();auto* Site=Session->Island();
    int32 Near=0,Canopy=0;
    const bool OwnerReady=Site&&Site->StudioWorld&&Site->Ready&&Session->IsReady()&&PC->GetPawn();
    const bool Surroundings=OwnerReady&&Site->StudioArrivalResident(Near,Canopy);
    if(OwnerReady&&Now-StudioCurtainLastProbe>=.20){
        StudioCurtainLastProbe=Now;
        StudioCurtainTexturesReady=Site->StudioGroundTextureReadback(TEXT("PlayerCurtain"),false);
        if(StudioCurtainWitness&&PC->PlayerCameraManager)
            WildwoodStudio::ForestArt::RequestStudioVisualReadiness(*Site,PC->PlayerCameraManager->GetCameraLocation(),PC->PlayerCameraManager->GetCameraRotation().Vector(),StudioCurtainWitness.ToSharedRef());
    }
    int32 NativeSources=0,NativeReady=0;
    if(StudioCurtainWitness){
        const int32 Completed=StudioCurtainWitness->Completed.Load();
        NativeSources=StudioCurtainWitness->Sources.Load();NativeReady=StudioCurtainWitness->ReadySources.Load();
        if(Completed!=StudioCurtainCompleted){
            StudioCurtainCompleted=Completed;
            if(WildwoodStudio::HanamiAttendedPreviewEnabled(GetWorld())){
                // Same actual resource roster in two completed render observations;
                // missing data or unready manager cannot release the curtain.
                const int32 ActualStreak=StudioCurtainWitness->InvalidCandidates.Load()==0?StudioCurtainWitness->ConsecutiveReady.Load():0;
                StudioCurtainReadyStreak=ActualStreak>0?FMath::Min(StudioCurtainReadyStreak+1,ActualStreak):0;
                if(Completed%5==1)UE_LOG(LogTemp,Display,TEXT("STUDIO_CURTAIN_ATTENDED_HUD frame=%llu owner_ready=%d surroundings=%d ground_ready=%d near=%d canopy=%d render_completed=%d sources=%d ready=%d missing=%d same_roster_render_streak=%d hud_streak=%d pawn_view=%d menu=%d paused=%d resident_frame=%llu"),
                    static_cast<unsigned long long>(GFrameCounter),int32(OwnerReady),int32(Surroundings),int32(StudioCurtainTexturesReady),Near,Canopy,Completed,NativeSources,NativeReady,StudioCurtainWitness->InvalidCandidates.Load(),ActualStreak,StudioCurtainReadyStreak,int32(PC->GetViewTarget()==PC->GetPawn()),int32(bool(Menu)),int32(PC->IsPaused()),static_cast<unsigned long long>(StudioCurtainResidentFrame));
            }else if(NativeSources>0&&NativeReady==NativeSources)++StudioCurtainReadyStreak;else StudioCurtainReadyStreak=0;
        }
    }
    if(!Surroundings||!StudioCurtainTexturesReady){StudioCurtainResidentFrame=0;StudioCurtainReadyStreak=0;}
    else if(!StudioCurtainResidentFrame)StudioCurtainResidentFrame=GFrameCounter;
    if(!StudioCurtainReveal&&Surroundings&&StudioCurtainTexturesReady&&StudioCurtainResidentFrame&&
       GFrameCounter>=StudioCurtainResidentFrame+180&&StudioCurtainReadyStreak>=2){
        StudioCurtainReveal=Now;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CURTAIN_READY resident_frame=%llu frame=%llu near=%d canopy=%d native_sources=%d native_ready=%d ground_ready=1 streak=%d seconds=%.3f"),
            static_cast<unsigned long long>(StudioCurtainResidentFrame),static_cast<unsigned long long>(GFrameCounter),Near,Canopy,NativeSources,NativeReady,StudioCurtainReadyStreak,Now-StudioCurtainStarted);
    }
    const float Alpha=StudioCurtainReveal?float(FMath::Clamp(1.-(Now-StudioCurtainReveal)/.45,0.,1.)):1.f;
    if(Alpha<=0.f){ReleaseStudioArrivalCurtain();UE_LOG(LogTemp,Display,TEXT("STUDIO_CURTAIN_RELEASED frame=%llu"),static_cast<unsigned long long>(GFrameCounter));return false;}
    if(!Canvas)return true;
    // Canvas overlays are drawn after the live world view, preserving normal
    // Nanite/texture requests while the player sees a purposeful loading card.
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    FLinearColor Back=SlateSea;Back.A=Alpha;DrawRect(Back,0.f,0.f,W,H);
    const auto Tint=[&](FLinearColor C){C.A*=Alpha;return C;};
    const float PanelW=FMath::Min(W*.82f,650.f),PanelH=188.f;
    const float Left=(W-PanelW)*.5f,Top=FMath::Max(10.f,(H-PanelH)*.5f);
    DrawRect(Tint(Paper),Left,Top,PanelW,PanelH);
    DrawRect(Tint(Brass),Left+24.f,Top+50.f,PanelW-48.f,2.f);
    UFont* Large=GEngine?GEngine->GetLargeFont():nullptr;UFont* Medium=GEngine?GEngine->GetMediumFont():nullptr;
    const auto Center=[&](const FString& Text,float Y,UFont* Font,float Scale,FLinearColor Color){float TW=0.f,TH=0.f;GetTextSize(Text,TW,TH,Font,Scale);DrawText(Text,Tint(Color),(W-TW)*.5f,Y,Font,Scale);};
    Center(TEXT("Wildwood Studio"),Top+12.f,Large,1.f,SlateSea);
    const bool Failed=Site&&Site->StudioWorld&&!Site->Ready&&GetWorld()->HasBegunPlay();
    const TCHAR* State=Failed?TEXT("The forest could not be prepared."):!OwnerReady?TEXT("Preparing terrain and arrival..."):!Surroundings?TEXT("Revealing the surrounding forest..."):!StudioCurtainTexturesReady?TEXT("Preparing scanned ground materials..."):TEXT("Settling detailed trees and the forest floor...");
    Center(State,Top+66.f,Medium,1.f,SlateSea);
    Center(FString::Printf(TEXT("Nearby detail %d   /   Forest tiles %d"),Near,Canopy),Top+92.f,Medium,.9f,SlateSea);
    Center((Failed||Now-StudioCurtainStarted>180.)?TEXT("F10 or Esc: return to Windward, or keep waiting."):TEXT("F10 or Esc: return to Windward"),Top+129.f,Medium,.85f,SlateSea);
    // This is real phase progress, not a guessed percentage of loading time.
    const float Phase=(OwnerReady?.2f:0.f)+(Surroundings?.4f:0.f)+(StudioCurtainTexturesReady?.2f:0.f)+(StudioCurtainReadyStreak>=2?.2f:0.f);
    DrawRect(Tint(FLinearColor(.45f,.40f,.30f,.35f)),Left+32.f,Top+158.f,PanelW-64.f,4.f);
    DrawRect(Tint(Brass),Left+32.f,Top+158.f,(PanelW-64.f)*Phase,4.f);
    return true;
}
