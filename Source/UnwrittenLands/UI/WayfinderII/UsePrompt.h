#pragma once

#include "../WayfinderMenu.h"
#if __has_include("../../Homestead/HomeIntent.h")
#include "../../Homestead/Homestead.h"
#include "../../Driftwood/Dugout.h"
#include "../../Equipment/FieldCamera.h"
#include "GameFramework/Character.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "FieldInk.h"

namespace WayfinderII
{
// Core supplies the approved logical key. A missing builder never starts a
// trial or creates a component. Only the last actually drawn offer can act.
class FUsePrompt
{
    TWeakObjectPtr<UHomeBuilder> Builder;
    TWeakObjectPtr<UDriftwoodInput> Canoe;
    bool BoatShown=false;
    FHomeTarget Seen;
    double SampleAt=0.;
    uint64 Painted=0;
    FString Caption;

    static FString Verb(EHomeVerb Value)
    {
        switch (Value)
        {
        case EHomeVerb::Sit: return TEXT("Sit");
        case EHomeVerb::Stand: return TEXT("Stand");
        case EHomeVerb::Open: return TEXT("Open door");
        case EHomeVerb::Close: return TEXT("Close door");
        case EHomeVerb::TurnOn: return TEXT("Light lantern");
        case EHomeVerb::TurnOff: return TEXT("Extinguish lantern");
        default: return {};
        }
    }

    static UHomeBuilder* Available(FWayfinderSession& Player)
    {
        auto* HUD=Player.HUD.Get();
        auto* PC=Player.PC.Get();
        if (!HUD || !PC || !Player.Preferences.IsValid() || PC->IsPaused() || PC->bShowMouseCursor ||
            !PC->IsLocalController() || !PC->GetCharacter() || HUD->CleanView || HUD->GuideOpen ||
            HUD->IsFieldMenuOpen() || HUD->IsGestureWheelOpen() || HUD->CaptureFrame==GFrameCounter ||
            (FScreenshotRequest::IsScreenshotRequested() && !FScreenshotRequest::ShouldShowUI())) return nullptr;
        auto* B=PC->FindComponentByClass<UHomeBuilder>();
        if (!B || B->View().Open) return nullptr;
        const auto* Kit=PC->GetCharacter()->FindComponentByClass<UFieldCamera>();
        return Kit && (Kit->CameraPhase()!=0 || Kit->ConsumesInspect()) ? nullptr : B;
    }
public:
    void Clear()
    {
        Builder.Reset();
        Canoe.Reset();
        BoatShown=false;
        Seen={};
        Caption.Reset();
        SampleAt=0.;
        Painted=0;
    }

    void Draw(FWayfinderSession& Player,UCanvas* Canvas,FKey Logical)
    {
        auto* B=Available(Player);
        if (!Canvas || !GEngine || !Logical.IsValid() || !Player.PC.IsValid() || !Player.HUD.IsValid())
        { Clear(); return; }
        Canoe.Reset();
        BoatShown=false;
        if (!B) Clear();
        const double Now=FPlatformTime::Seconds();
        if (B && (B!=Builder.Get() || Now>=SampleAt))
        {
            Builder=B;
            SampleAt=Now+.10;
            Seen=B->Inspect();
            Caption=Seen.UseBlock==EHomeBlock::None ? Verb(Seen.Verb) : FString();
            if (!Caption.IsEmpty()) Caption=Player.PC->KeyLabel(Logical)+TEXT("    ")+Caption;
        }
        if (!Caption.IsEmpty() && Seen.Walker.Get()!=Player.PC->GetCharacter()) { Clear(); return; }
        FString Label=Caption;
        if (Label.IsEmpty() && Logical==EKeys::E)
        {
            // Only this existing prompt is reached after device and placement arbitration.
            if (auto* Orders=Player.PC->FindComponentByClass<UDriftwoodInput>())
            {
                Label=Orders->Offer();
                if (!Label.IsEmpty()) { Canoe=Orders; BoatShown=true; }
            }
        }
        if (Label.IsEmpty())
        {
            Painted=0;
            auto* PC=Player.PC.Get();
            auto* Port=PC->GetWorld()->GetSubsystem<UDriftwoodTrial>();
            if (!B || !Port || !Port->Guiding() || !PC->PlayerCameraManager || PC->GrappleInHand() ||
                PC->GetViewTarget()!=PC->GetPawn() || Canvas->ClipX<320 || Canvas->ClipY<240) return;
            const ADugout* Hull=Port->Moored();
            if (!Hull) return;
            const FVector Delta=Hull->MooringPoint()-PC->GetCharacter()->GetActorLocation();
            const double Turn=FMath::FindDeltaAngleDegrees(PC->PlayerCameraManager->GetCameraRotation().Yaw,Delta.Rotation().Yaw);
            const int M=FMath::Max(1,FMath::RoundToInt(Delta.Size2D()*.01));
            const FString Bearing=FMath::Abs(Turn)<4. ? FString(TEXT("ahead")) :
                FString::Printf(TEXT("%d° %s"),int(FMath::RoundToInt(FMath::Abs(Turn))),Turn<0. ? TEXT("left"):TEXT("right"));
            const FString Line=Delta.Size2D()<70. ? FString(TEXT("At the canoe landing")) :
                FString::Printf(TEXT("Canoe    %d m    %s"),M,*Bearing);
            const FFieldInk Colour(Player);
            auto* Font=GEngine->GetMediumFont();
            float Width=0.f,Height=0.f;
            Canvas->StrLen(Font,Line,Width,Height);
            const float Zoom=FMath::Min(FMath::Clamp(Canvas->ClipY/800.f,.8f,1.7f)*Colour.Scale,
                                         (Canvas->ClipX-24.f)/(Width+36.f));
            const float Half=(Width*.5f+14.f)*Zoom;
            const float CX=Canvas->ClipX*.5f,CY=Canvas->ClipY*.15f;
            Player.HUD->DrawRect(Colour.Deep,CX-Half,CY-17.f*Zoom,2.f*Half,34.f*Zoom);
            Player.HUD->DrawRect(Colour.Brass,CX-Half,CY-17.f*Zoom,3.f*Zoom,34.f*Zoom);
            FCanvasTextItem Tip(FVector2D(CX,CY),FText::FromString(Line),Font,Colour.Ivory);
            Tip.bCentreX=Tip.bCentreY=true;
            Tip.Scale=FVector2D(Zoom,Zoom);
            Canvas->DrawItem(Tip);
            return;
        }
        const FFieldInk Ink(Player);
        const float S=FMath::Min3(Canvas->ClipY/800.f,Canvas->ClipX/480.f,1.8f)*Ink.Scale;
        const float X=Canvas->ClipX*.5f, Y=Canvas->ClipY*.64f;
        FCanvasTextItem Text(FVector2D(X,Y),FText::FromString(Label),GEngine->GetMediumFont(),Ink.Ivory);
        Text.Scale=FVector2D(S,S);
        Text.bCentreX=Text.bCentreY=true;
        Player.HUD->DrawRect(Ink.Deep,X-132*S,Y-19*S,264*S,38*S);
        Player.HUD->DrawRect(Ink.Brass,X-132*S,Y-19*S,3*S,38*S);
        Canvas->DrawItem(Text);
        Painted=GFrameCounter;
    }

    void Use(FWayfinderSession& Player)
    {
        if (BoatShown)
        {
            if (Canoe.IsValid() && Painted && GFrameCounter-Painted<=1 && Player.PC.IsValid() && Canoe->GetOwner()==Player.PC.Get())
                Canoe->PressOffer();
            Clear();
            return;
        }
        if (!Painted || GFrameCounter-Painted>1 || !Builder.IsValid() ||
            Builder.Get()!=Available(Player)) { Clear(); return; }
        const auto Target=Seen;
        auto* B=Builder.Get();
        Clear();
        const auto Result=B->Interact(Target);
        if (Result.Outcome==EHomeOutcome::Accepted || !Player.HUD.IsValid()) return;
        if (!Result.Reason.IsEmpty()) { Player.HUD->Notify(Result.Reason); return; }
        const TCHAR* Problem=TEXT("No longer available");
        switch (Result.Block)
        {
        case EHomeBlock::TooFar: Problem=TEXT("Move closer"); break;
        case EHomeBlock::Obstructed: Problem=TEXT("Move into clear view"); break;
        case EHomeBlock::Occupied: Problem=TEXT("Something is in the way"); break;
        case EHomeBlock::Stale: Problem=TEXT("The target changed. Aim again."); break;
        case EHomeBlock::Busy: Problem=TEXT("Wait a moment"); break;
        case EHomeBlock::Protected: Problem=TEXT("This home is private"); break;
        case EHomeBlock::AlignSeat: Problem=TEXT("Line up with the seat"); break;
        default: break;
        }
        Player.HUD->Notify(Problem);
    }
};
}
#endif
