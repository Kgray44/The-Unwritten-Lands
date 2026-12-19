#pragma once

#include "../WayfinderMenu.h"
#if __has_include("../../Homestead/HomeIntent.h")
#include "../../Homestead/Homestead.h"
#include "../../Equipment/FieldCamera.h"
#include "GameFramework/Character.h"
#include "Engine/Canvas.h"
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
        Seen={};
        Caption.Reset();
        SampleAt=0.;
        Painted=0;
    }

    void Draw(FWayfinderSession& Player,UCanvas* Canvas,FKey Logical)
    {
        auto* B=Available(Player);
        if (!B || !Canvas || !GEngine || !Logical.IsValid()) { Clear(); return; }
        const double Now=FPlatformTime::Seconds();
        if (B!=Builder.Get() || Now>=SampleAt)
        {
            Builder=B;
            SampleAt=Now+.10;
            Seen=B->Inspect();
            Caption=Seen.UseBlock==EHomeBlock::None ? Verb(Seen.Verb) : FString();
            if (!Caption.IsEmpty()) Caption=Player.PC->KeyLabel(Logical)+TEXT("    ")+Caption;
        }
        if (Caption.IsEmpty() || Seen.Walker.Get()!=Player.PC->GetCharacter()) { Painted=0; return; }
        const FFieldInk Ink(Player);
        const float S=FMath::Min3(Canvas->ClipY/800.f,Canvas->ClipX/480.f,1.8f)*Ink.Scale;
        const float X=Canvas->ClipX*.5f, Y=Canvas->ClipY*.64f;
        const auto Face=FCoreStyle::GetDefaultFontStyle("Bold",FMath::Max(9,FMath::RoundToInt(12*S)));
        FCanvasTextItem Text(FVector2D(X,Y),FText::FromString(Caption),Face,Ink.Ivory);
        Text.bCentreX=Text.bCentreY=true;
        Player.HUD->DrawRect(Ink.Deep,X-132*S,Y-19*S,264*S,38*S);
        Player.HUD->DrawRect(Ink.Brass,X-132*S,Y-19*S,3*S,38*S);
        Canvas->DrawItem(Text);
        Painted=GFrameCounter;
    }

    void Use(FWayfinderSession& Player)
    {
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
