#pragma once

#include "UsePrompt.h"
#include "BuildCatalog.h"
#include "BuildIntent.h"
#include "Widgets/SViewport.h"
#include "OverlayAccess.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerInput.h"
#include "Framework/Application/SlateApplication.h"

namespace WayfinderII
{
// Core owns physical bindings. Only expose glyphs supplied by that binding
// context. A missing context never activates the private builder.
enum class EBuildControl : uint8 { Place, Cancel, RotateLeft, RotateRight, Align, Move, Remove, Count };
struct FBuildKeys
{
    FKey Use;
    FKey Commands[int(EBuildControl::Count)];
    bool Complete() const
    {
        for (auto K:Commands) if (!K.IsValid()) return false;
        return true;
    }
};

class FPlacement : public TSharedFromThis<FPlacement>
{
    TWeakObjectPtr<UHomeBuilder> Owner;
    TWeakObjectPtr<APawn> Walker;
    TWeakPtr<FWayfinderSession> Session;
    TSharedPtr<Workshop::SCatalog> Catalog;
    TArray<EHomeKind> Recent;
    FUsePrompt Prompt;
    FHomePreview Shown;
    FHomeTarget Focus;
    Workshop::RemovalChoice<FHomeTarget> Removal;
    bool TargetDrawn=false;
    FString Refusal;
    double RefusalUntil=0.;
    FBuildKeys Keys;
    bool Building=false;
    uint64 Painted=0,CatalogFrame=0;
    FString Line,Controls,MoveKey,RemoveKey;
    double EditAt=0.;
    EMouseLockMode Lock=EMouseLockMode::LockOnCapture;
    EMouseCaptureMode Capture=EMouseCaptureMode::CapturePermanently;

    bool Live(AHorizonController* PC) const
    {
        return PC && Owner.IsValid() && Walker.IsValid() && Walker.Get()==PC->GetPawn() &&
            Owner->GetOwner()==PC && PC->GetViewTarget()==Walker.Get();
    }
    void Selected(EHomeKind K)
    {
        const auto Player=Session.Pin();
        if (!Catalog || !Player || !Player->PC.IsValid()) { Cancel(); return; }
        auto* PC=Player->PC.Get();
        const bool Allowed=K!=EHomeKind::Count && Live(PC) && Catalog->HasAnyUserFocus().IsSet() &&
            FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive() &&
            Owner->CatalogAccess()==EHomeBlock::None;
        CloseCatalog();
        if (!Allowed || !Player->HUD.IsValid() || !Live(PC) || CameraBusy(*PC)) return;
        const auto Result=Owner->BeginPlacement(K);
        Building=Result==EHomeBlock::None;
        if (!Building) Player->HUD->Notify(TEXT("Cannot start building here."));
        else
        {
            EditAt=0.;
            Refusal.Reset();
            Focus={};
            TargetDrawn=false;
            Removal.Clear();
            Recent.Remove(K);
            Recent.Insert(K,0);
            if (Recent.Num()>4) Recent.Pop();
        }
    }
    void CloseCatalog()
    {
        if (!Catalog) return;
        const auto Player=Session.Pin();
        auto* PC=Player ? Player->PC.Get() : nullptr;
        if (PC && PC->GetLocalPlayer() && PC->GetWorld() && PC->GetWorld()->GetGameViewport())
        {
            auto* View=PC->GetWorld()->GetGameViewport();
            const bool Restore=FSlateApplication::IsInitialized() &&
                (Catalog->HasAnyUserFocusOrFocusedDescendants() || !FSlateApplication::Get().GetKeyboardFocusedWidget());
            View->RemoveViewportWidgetForPlayer(PC->GetLocalPlayer(),Catalog.ToSharedRef());
            if (Restore && View->IgnoreInput() && View->GetMouseCaptureMode()==EMouseCaptureMode::NoCapture &&
                View->GetMouseLockMode()==EMouseLockMode::DoNotLock)
            {
                PC->SetShowMouseCursor(false);
                PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(Capture==EMouseCaptureMode::CapturePermanently));
                View->SetMouseLockMode(Lock);
            }
        }
        Catalog.Reset();
    }
public:
    explicit FPlacement(FBuildKeys Bindings): Keys(Bindings) {}
    bool Active() const { return Building || Catalog.IsValid(); }
    void Cancel()
    {
        CloseCatalog();
        if (Building && Owner.IsValid()) Owner->Cancel();
        Building=false;
        TargetDrawn=false;
        Removal.Clear();
        Refusal.Reset();
        Focus={};
        Shown={};
        Painted=0;
        Prompt.Clear();
        Owner.Reset();
        Walker.Reset();
    }
    void Use(FWayfinderSession& Player)
    {
        if (!Active() && Player.PC.IsValid() && !CameraBusy(*Player.PC.Get())) Prompt.Use(Player);
    }
    void Open(TSharedRef<FWayfinderSession> Player)
    {
        auto* PC=Player->PC.Get();
        if (Active() || !PC || !Keys.Complete() || !Player->HUD.IsValid() ||
            Player->HUD->IsFieldMenuOpen() || Player->HUD->IsGestureWheelOpen() ||
            Player->HUD->CleanView || Player->HUD->GuideOpen || PC->IsPaused() ||
            PC->bShowMouseCursor || !PC->GetLocalPlayer() || !PC->GetGameInstance() ||
            PC->GetGameInstance()->GetLocalPlayers().Num()!=1 || CameraBusy(*PC)) return;
        auto* B=PC->FindComponentByClass<UHomeBuilder>();
        auto* View=PC->GetWorld()->GetGameViewport();
        if (!View || View->IgnoreInput() || !B || B->View().Open || B->CatalogAccess()!=EHomeBlock::None) return;
        const auto Widget=View->GetGameViewportWidget();
        const auto Mode=View->GetMouseCaptureMode();
        if (FParse::Param(FCommandLine::Get(),TEXT("unattended")) && Widget && FSlateApplication::IsInitialized())
            UE_LOG(LogTemp,Display,TEXT("BUILD_WINDOW focus=%d captured=%d active=%d lock=%d mode=%d"),
                int(Widget->HasKeyboardFocus()),int(Widget->HasMouseCapture()),int(FSlateApplication::Get().IsActive()),
                int(View->GetMouseLockMode()),int(Mode));
        if (!Widget || !Widget->HasKeyboardFocus() || !Widget->HasMouseCapture() ||
            !FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive() ||
            View->GetMouseLockMode()!=EMouseLockMode::LockOnCapture ||
            (Mode!=EMouseCaptureMode::CapturePermanently && Mode!=EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown)) return;
        Session=Player;
        Owner=B;
        Walker=PC->GetPawn();
        Prompt.Clear();
        Capture=View->GetMouseCaptureMode();
        Lock=View->GetMouseLockMode();
        auto Callback=TFunction<void(EHomeKind)>([Weak=AsWeak()](EHomeKind K){
            if (const auto P=Weak.Pin()) P->Selected(K);
        });
        PC->ReleaseMenuSprint();
        if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
        CatalogFrame=GFrameCounter;
        SAssignNew(Catalog,Workshop::SCatalog,Player,Recent,MoveTemp(Callback));
        View->AddViewportWidgetForPlayer(PC->GetLocalPlayer(),Catalog.ToSharedRef(),120);
        PC->SetShowMouseCursor(true);
        PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Catalog).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    }
    void Command(EBuildControl Action)
    {
        if (Action==EBuildControl::Cancel) { Cancel(); return; }
        const auto Player=Session.Pin();
        auto* PC=Player ? Player->PC.Get() : nullptr;
        if (!Building || !Live(PC) || !Player->HUD.IsValid() || PC->IsPaused() ||
            Player->HUD->CleanView || Player->HUD->GuideOpen || Player->HUD->CaptureFrame==GFrameCounter ||
            Player->HUD->IsFieldMenuOpen() || Player->HUD->IsGestureWheelOpen() || PC->bShowMouseCursor)
        { Cancel(); return; }
        if (!Painted || GFrameCounter-Painted>1) { Removal.Clear(); return; }
        Painted=0;
        if (Action!=EBuildControl::Remove) Removal.Clear();
        Refusal.Reset();
        auto Result=EHomeBlock::None;
        FHomeReply Reply;
        switch (Action)
        {
        case EBuildControl::Place:
            Reply=Owner->ConfirmPlacement(Shown);
            if (Reply.Outcome==EHomeOutcome::Accepted) { Building=false; Cancel(); return; }
            Result=Reply.Block;
            break;
        case EBuildControl::RotateLeft: case EBuildControl::RotateRight:
            Result=Owner->Adjust(Shown,Shown.Alignment,Action==EBuildControl::RotateLeft ? -1 : 1);
            break;
        case EBuildControl::Align:
            for (int Step=1;Step<3;++Step)
            {
                const auto Mode=EHomeAlignment((int(Shown.Alignment)+Step)%3);
                if (!UHomeBuilder::Allows(Shown.Kind,Mode)) continue;
                Result=Owner->Adjust(Shown,Mode,0);
                break;
            }
            break;
        case EBuildControl::Move:
            if (!TargetDrawn || Focus.EditBlock!=EHomeBlock::None) return;
            Result=Owner->BeginMove(Focus);
            break;
        case EBuildControl::Remove:
            if (!TargetDrawn || Focus.EditBlock!=EHomeBlock::None) { Removal.Clear(); return; }
            Reply=Owner->Remove(Focus,Removal.Consume(Focus,TargetDrawn));
            if (Reply.Outcome==EHomeOutcome::ConfirmRemoval)
            {
                if (!Removal.Begin(Focus,Owner->Inspect())) Result=EHomeBlock::Stale;
            }
            else if (Reply.Outcome==EHomeOutcome::Accepted) { Building=false; Cancel(); return; }
            else Result=Reply.Block;
            break;
        default: return;
        }
        EditAt=0.;
        if (Result!=EHomeBlock::None)
        {
            // The ordinary HUD is hidden while placing. Keep rejections in this mode.
            Refusal=!Reply.Reason.IsEmpty() ? Reply.Reason :
                Result==EHomeBlock::Stale ? TEXT("The piece moved. Check its position.") :
                Result==EHomeBlock::Protected ? TEXT("This piece supports another part or is protected.") :
                Result==EHomeBlock::Obstructed ? TEXT("Move into clear view of the piece.") :
                Result==EHomeBlock::TooFar ? TEXT("Move closer to the piece.") : TEXT("Cannot change this piece here.");
            RefusalUntil=FPlatformTime::Seconds()+1.8;
        }
    }

    void Draw(FWayfinderSession& Player,UCanvas* Canvas)
    {
        auto* PC=Player.PC.Get();
        if (!Canvas || !PC || !Player.HUD.IsValid() || !Player.Preferences.IsValid() ||
            Player.HUD->IsFieldMenuOpen() || Player.HUD->IsGestureWheelOpen() ||
            Player.HUD->CleanView || Player.HUD->GuideOpen || PC->IsPaused() ||
            Player.HUD->CaptureFrame==GFrameCounter || (Active() && !Live(PC)))
        { Cancel(); return; }
        if (Catalog)
        {
            if ((!Catalog->HasAnyUserFocus().IsSet() && GFrameCounter>CatalogFrame) || Owner->CatalogAccess()!=EHomeBlock::None) Cancel();
            return;
        }
        if (!Building) { Prompt.Draw(Player,Canvas,Keys.Use); return; }
        if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive()) { Cancel(); return; }
        if (FScreenshotRequest::IsScreenshotRequested() && !FScreenshotRequest::ShouldShowUI())
        { Painted=0; Removal.Clear(); return; }
        Shown=Owner->Placement();
        if (Shown.Block!=EHomeBlock::None && Shown.Block!=EHomeBlock::InvalidPlacement) { Cancel(); return; }
        const auto Now=FPlatformTime::Seconds();
        const bool Due=Now>=EditAt || Focus.Session!=Shown.Session || Focus.Serial!=Shown.Serial;
        // When armed, update the actual local hit every displayed frame.
        // Remove also rechecks the live target and deadline on receipt.
        if (Due || Removal.Armed()) Focus=Owner->Inspect();
        if (Due)
        {
            EditAt=Now+.1;
            auto Key=[&](EBuildControl Id){ return PC->KeyLabel(Keys.Commands[int(Id)]); };
            MoveKey=Key(EBuildControl::Move);
            RemoveKey=Key(EBuildControl::Remove);
            Controls=Key(EBuildControl::Place)+TEXT("  Place     ")+Key(EBuildControl::RotateLeft)+TEXT(" / ")+
                Key(EBuildControl::RotateRight)+TEXT("  Rotate     ")+Key(EBuildControl::Cancel)+TEXT("  Cancel");
            if (UHomeBuilder::Allows(Shown.Kind,EHomeAlignment::Free) && UHomeBuilder::Allows(Shown.Kind,EHomeAlignment::Socket))
                Controls+=TEXT("     ")+Key(EBuildControl::Align)+TEXT("  Align");
        }
        const bool Valid=Shown.HasGhost && Shown.Block==EHomeBlock::None;
        const FFieldInk Ink(Player);
        const float S=FMath::Min3(Canvas->ClipX/960.f,Canvas->ClipY/580.f,Ink.Scale*1.4f);
        const FVector2D Centre(Canvas->ClipX*.5,Canvas->ClipY-81*S);
        auto* HUD=Player.HUD.Get();
        // A structural edge or bearing supplied by the current ghost only.
        // Never project the piece's origin as a fictitious connector.
        auto Bearing=[&]<class Preview>(const Preview& P){
            if constexpr (requires { P.SupportPoint.IsSet(); })
            {
                if (!Valid || !P.Snapped || !P.SupportPoint.IsSet()) return;
                FVector2D At;
                if (!PC->ProjectWorldLocationToScreen(P.SupportPoint.GetValue(),At,true) ||
                    At.X<16*S || At.X>Canvas->ClipX-16*S || At.Y<16*S || At.Y>Centre.Y-(TargetDrawn ? 88 : 51)*S) return;
                const FVector2D X(10*S,0),Y(0,10*S);
                const FVector2D Rim[]={At-X,At-Y,At+X,At+Y,At-X};
                for (int I=1;I<5;++I)
                {
                    const auto A=Rim[I-1],B=Rim[I];
                    HUD->DrawLine(A.X,A.Y,B.X,B.Y,Ink.Deep,5.f*S);
                    HUD->DrawLine(A.X,A.Y,B.X,B.Y,Ink.Brass,2.5f*S);
                }
                HUD->DrawRect(Ink.Ivory,At.X-2*S,At.Y-2*S,4*S,4*S);
            }
        };
        FVector2D Anchor;
        TargetDrawn=Focus.EditBlock==EHomeBlock::None && Focus.Id.IsValid() && Focus.World==Shown.World &&
            Focus.Serial==Shown.Serial && Focus.Session==Shown.Session && Focus.Walker==Shown.Walker &&
            PC->ProjectWorldLocationToScreen(Focus.Anchor,Anchor,true) && Anchor.X>24*S && Anchor.X<Canvas->ClipX-24*S &&
            Anchor.Y>24*S && Anchor.Y<Centre.Y-105*S;
        Bearing(Shown);
        const bool Armed=Removal.Observe(Focus,TargetDrawn);
        if (TargetDrawn)
        {
            // Corner marks identify the actual hit. A structural socket uses
            // a diamond, so removing the support cannot look like placing a ghost.
            for (int X:{-1,1}) for (int Y:{-1,1})
            {
                const FVector2D A=Anchor+FVector2D(X*17*S,Y*17*S);
                for (auto B:{A-FVector2D(X*9*S,0),A-FVector2D(0,Y*9*S)})
                {
                    HUD->DrawLine(A.X,A.Y,B.X,B.Y,Ink.Deep,5*S);
                    HUD->DrawLine(A.X,A.Y,B.X,B.Y,Armed ? Ink.Brass : Ink.Ivory,2*S);
                }
            }
        }
        HUD->DrawRect(Ink.Deep,Centre.X-450*S,Centre.Y-35*S,900*S,70*S);
        auto Label=[&](const FString& Text,float Y,FLinearColor Tint){
            FCanvasTextItem Item(Centre+FVector2D(0,Y*S),FText::FromString(Text),
                GEngine->GetMediumFont(),Tint);
            Item.Scale=FVector2D(S,S);
            Item.bCentreX=Item.bCentreY=true;
            Canvas->DrawItem(Item);
        };
        if (TargetDrawn)
        {
            const FString Piece=UHomestead::NameOf(Focus.Kind);
            HUD->DrawRect(Ink.Deep,Centre.X-300*S,Centre.Y-72*S,600*S,33*S);
            Label(Armed ? RemoveKey+TEXT("   Confirm removal of ")+Piece+TEXT("      Aim away to cancel") :
                Piece+TEXT("     /     ")+MoveKey+TEXT("  Move     ")+RemoveKey+TEXT("  Remove"),-56,Armed ? Ink.Brass : Ink.Ivory);
        }
        Line=Shown.Moving.IsValid() ? FString(TEXT("Moving   ")) : FString();
        Line+=UHomestead::NameOf(Shown.Kind);
        if (Valid)
        {
            Line+=FString::Printf(TEXT("    ·    %d°    ·    "),int32(FMath::RoundToInt(FRotator::ClampAxis(Shown.Transform.Rotator().Yaw))%360));
            Line+=Shown.Snapped ? FString::Printf(TEXT("Socket %d"),int(Shown.Socket)) :
                Shown.Alignment==EHomeAlignment::Free ? TEXT("Free") : TEXT("Surface");
            Line+=TEXT("    ·    Ready to place");
        }
        else Line+=TEXT("    ·    Blocked    ")+Shown.Reason;
        const bool Warn=!Refusal.IsEmpty() && Now<RefusalUntil;
        Label(Warn ? Refusal : Line,-13,Valid && !Warn ? Ink.Ivory : Ink.Brass);
        Label(Controls,13,Ink.Mist);
        Painted=GFrameCounter;
    }
};
}
