#include "WayfinderMenu.h"
#include "../Equipment/FieldAccess.h"
#include "WayfinderII/GestureWheel.h"
#include "WayfinderII/GestureOutcome.h"
#include "WayfinderII/Tide.h"
#include "WayfinderII/OverlayAccess.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerInput.h"
#include "TimerManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#if __has_include("../Wildlife/LivingWilds.h")
#include "../Wildlife/LivingWilds.h"
#include "Camera/PlayerCameraManager.h"
#endif
#include "../Character/ExplorerExpression.h"
#include "../Character/ExplorerHands.h"
#include "../Equipment/FieldCamera.h"
#include "../Kestrel/KestrelPractice.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Widgets/Text/STextBlock.h"

namespace FieldActions
{
using Gesture = EExplorerGesture;
using Pair = EExplorerInvitation;

// The original finder only refocuses on a press. Advertise the newer
// controls when the installed camera explicitly supports them.
template<typename CameraType>
static constexpr bool HasFocusLock()
{
    if constexpr (requires { CameraType::SupportsFocusLock; })
        return CameraType::SupportsFocusLock;
    else
        return false;
}

static FString Shortcut(const AHorizonController* PC)
{
    return AHorizonController::Bindings().ContainsByPredicate([](const FExplorerKey& Key){ return Key.Original==EKeys::G; })
        ? PC->KeyLabel(EKeys::G) : TEXT("F10");
}

FString Name(ACharacter* Other)
{
    if (IsValid(Other))
        if (const auto* Player = Other->GetPlayerState())
        {
            FString Label = Player->GetPlayerName().Left(24);
            Label.ReplaceInline(TEXT("\n"),TEXT(" "));
            Label.ReplaceInline(TEXT("\r"),TEXT(" "));
            if (!Label.IsEmpty()) return Label;
        }
    return TEXT("Explorer");
}

FString Activity(Pair Kind)
{
    switch (Kind)
    {
    case Pair::Greeting: return TEXT("Exchange greetings");
    case Pair::SharedView: return TEXT("Share the view");
    case Pair::Portrait: return TEXT("Pose together");
    case Pair::HighFive: return TEXT("High five");
    case Pair::Handshake: return TEXT("Shake hands");
    default: return TEXT("Invitation");
    }
}

FVector Target(ACharacter* Walker, Pair Kind)
{
    if (Kind!=Pair::Portrait && Kind!=Pair::SharedView) return FVector::ZeroVector;
    FVector Eye;
    FRotator Aim;
    Walker->GetActorEyesViewPoint(Eye,Aim);
    return Eye + Aim.Vector() * (Kind==Pair::Portrait ? 420. : 1800.);
}

FExplorerGestureState Read(ACharacter* Walker)
{
    if (IsValid(Walker))
        if (const auto* Expression=Walker->FindComponentByClass<UExplorerExpression>())
            return Expression->Expression;
    return {};
}
}

void AWayfinderHUD::OpenFieldActions()
{
    if (Menu || !Session || Session->FrontDoor || !Session->IsReady() || Session->PC->LocalWalkState().bShowcase) return;
    if (FFieldAccess::Read(*Session->PC.Get()).BlocksNewInteraction()) return;
    CancelDevice();
    if (LegacyActions()) { OpenBook(true); return; }
    OpenGestureWheel(Session->PC->BoundKey(EKeys::G),false);
}

bool AWayfinderHUD::LegacyActions() const
{
#if WITH_EDITOR
    // Preserve the existing isolated book regressions as book tests.
    if (FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        (FParse::Param(FCommandLine::Get(),TEXT("WayfinderReview")) ||
         FParse::Param(FCommandLine::Get(),TEXT("WayfinderPair")))) return true;
#endif
    return FParse::Param(FCommandLine::Get(),TEXT("LegacyFieldActions"));
}

void AWayfinderHUD::PadActions()
{
    if (!LegacyActions()) OpenGestureWheel(EKeys::Gamepad_Special_Left,false);
}

void AWayfinderHUD::OpenGestureWheel(FKey Key,bool Toggle)
{
    if (Workshop || ConstructionActive() || Wheel || Menu || !Session || Session->FrontDoor || !Session->IsReady() ||
        !Player.IsValid() || !Viewport.IsValid() || CleanView || CaptureFrame==GFrameCounter) return;
    auto* PC=Session->PC.Get();
    auto* Body=PC->GetCharacter();
    const auto Walk=PC->LocalWalkState();
    if (!Body || PC->IsPaused() || Walk.bShowcase || PC->GetViewTarget()!=Body ||
        PC->GetGameInstance()->GetLocalPlayers().Num()!=1) return;
    if (FFieldAccess::Read(*PC).BlocksNewInteraction()) return;
    CancelDevice();
    if (Viewport->IgnoreInput() || PC->bShowMouseCursor || (!Toggle && PC->WasInputKeyJustReleased(
        Key.IsGamepadKey() ? Key : EKeys::G))) return;
    const auto ViewWidget=Viewport->GetGameViewportWidget();
    if (!ViewWidget || !FSlateApplication::IsInitialized()) return;
#if WITH_EDITOR
    if (Toggle && FParse::Param(FCommandLine::Get(),TEXT("WheelReview")))
        UE_LOG(LogTemp,Display,TEXT("WII menu handoff focus=%d capture=%d active=%d lock=%d cameraBusy=%d"),
            ViewWidget->HasKeyboardFocus(),ViewWidget->HasMouseCapture(),FSlateApplication::Get().IsActive(),
            int(Viewport->GetMouseLockMode()),WayfinderII::CameraBusy(*PC));
#endif
    if (!ViewWidget->HasKeyboardFocus() || !ViewWidget->HasMouseCapture() ||
        !FSlateApplication::Get().IsActive() || Viewport->GetMouseLockMode()!=EMouseLockMode::LockOnCapture) return;
    PriorCapture=Viewport->GetMouseCaptureMode();
    PriorLock=Viewport->GetMouseLockMode();
    if (PriorCapture!=EMouseCaptureMode::CapturePermanently &&
        PriorCapture!=EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown) return;
    if (WayfinderII::CameraBusy(*PC)) return;
    if (!Body->FindComponentByClass<UExplorerHands>() || !Body->FindComponentByClass<UExplorerExpression>())
    {
        OpenBook(true);
        return;
    }
    auto Gate=MakeShared<WayfinderII::FOverlayAccess>();
    if (!Gate->Begin(this,PC,UFreeGazeCamera::Find(PC),Walk.bSprinting)) return;
    GestureAccess=Gate;
    HadCursor=PC->bShowMouseCursor;
    GuideOpen=false;
    SAssignNew(Wheel,WayfinderII::SWheel,Session.ToSharedRef(),Key,Toggle || Session->PressToOpen());
    // ReleaseMenuSprint enters the camera modal. The wheel never takes that path.
    if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
    Viewport->AddViewportWidgetForPlayer(Player.Get(),Wheel.ToSharedRef(),120);
    PC->SetShowMouseCursor(false);
    PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Wheel).SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways));
}

void AWayfinderHUD::CloseGestureWheel(bool Book,bool Restore)
{
    if (!Wheel) return;
    // Losing Slate focus to a successor is a transfer, not a request to
    // recapture the mouse on behalf of the game.
    auto Focused=FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetKeyboardFocusedWidget() : TSharedPtr<SWidget>();
    if (Focused && !Wheel->HasAnyUserFocus().IsSet() &&
        (!Viewport.IsValid() || Focused.Get()!=Viewport->GetGameViewportWidget().Get())) Restore=false;
    Wheel->Detach();
    GestureAccess.Reset();
    if (Viewport.IsValid() && Player.IsValid())
        Viewport->RemoveViewportWidgetForPlayer(Player.Get(),Wheel.ToSharedRef());
    Wheel.Reset();
    if (!Session || !Session->PC.IsValid()) return;
    auto* PC=Session->PC.Get();
    if (!Restore || !Viewport.IsValid() || !Viewport->IgnoreInput() ||
        Viewport->GetMouseCaptureMode()!=EMouseCaptureMode::NoCapture ||
        Viewport->GetMouseLockMode()!=EMouseLockMode::LockAlways) return;
    PC->SetShowMouseCursor(HadCursor);
    if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
    PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(PriorCapture==EMouseCaptureMode::CapturePermanently));
    Viewport->SetMouseLockMode(PriorLock);
    if (Book) OpenBook(true);
}

void AWayfinderHUD::TrackGesture(ACharacter* Walker,const WayfinderII::FSubmittedGesture& Request)
{
    using WayfinderII::EObserved;
    GetWorldTimerManager().ClearTimer(GestureTimer);
    const auto Subject=TWeakObjectPtr<ACharacter>(Walker);
    const FString Waiting=TEXT("Waiting for a response\u2026");
    DismissNotification(Waiting);
    const double Start=GetWorld()->GetTimeSeconds();
    auto Observe=[this,Subject,Request,Start,Waiting,PressMode=Session->PressToOpen(),Shown=false]() mutable {
        const auto* Island=Session && Session->PC.IsValid() ? Session->Island() : nullptr;
        const auto* State=Subject.IsValid() ? Subject->FindComponentByClass<UExplorerExpression>() : nullptr;
        const bool Same=State && Island && Island->WorldId==Request.World && Session->PressToOpen()==PressMode &&
            Session->PC->GetCharacter()==Subject.Get() && Session->IsReady();
        EObserved Result=EObserved::Replaced;
        if (Same)
        {
            const auto& Now=State->Expression;
            const auto* Game=GetWorld()->GetGameState();
            if (!Now.Ticket.IsValid() || (Game && Now.EndSeconds>Game->GetServerWorldTimeSeconds()))
                Result=WayfinderII::ObserveGesture(Request.Previous,Request.Solo,Request.Offer,Request.Answer,
                    Now.Gesture,Now.Invitation,Now.Ticket==Request.Ticket,Now.Ticket.IsValid(),
                    Request.Partner.IsValid() && Now.Partner.Get()==Request.Partner.Get(),Subject->HasAuthority());
        }
        const double Age=GetWorld()->GetTimeSeconds()-Start;
        const bool Visible=Same && !CleanView && !Menu && !Wheel && CaptureFrame!=GFrameCounter;
        if (Result!=EObserved::Waiting || Age>=2.)
        {
            DismissNotification(Waiting);
            if (Visible && Result==EObserved::Matched) WayfinderII::Cue(*Session,true);
            if (Visible && Result==EObserved::Unavailable) Notify(TEXT("Action unavailable. Try again."));
            if (Visible && Result==EObserved::Waiting) Notify(TEXT("No confirmation yet."));
            GetWorldTimerManager().ClearTimer(GestureTimer);
            return;
        }
        if (!Shown && Age>=.3 && Visible)
        {
            Shown=true;
            Notify(Waiting);
        }
    };
    // The local authority runs these commands synchronously. Remote requests
    // only produce a confirmation cue after the matching state arrives.
    if (Walker->HasAuthority())
    {
        GestureTimer=GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,MoveTemp(Observe)));
        return;
    }
    GetWorldTimerManager().SetTimer(GestureTimer,FTimerDelegate::CreateWeakLambda(this,MoveTemp(Observe)),.1f,true);
}

void AWayfinderHUD::CheckInvitation()
{
    if (!Session->PC.IsValid() || Session->PC->GetNetMode()==NM_Standalone || GuideOpen) return;
    const double Now=FPlatformTime::Seconds();
    // Poll sparingly for new offers. Retire a visible prompt on the first
    // frame after the server closes its ticket, including on menu return.
    if (InvitationNotice.IsEmpty() && Now<NextInvitation) return;
    NextInvitation=Now+.35;
    auto* Walker=Session->PC->GetCharacter();
    const auto State=FieldActions::Read(Walker);
    const bool Sent=State.Gesture==EExplorerGesture::Offered;
    const auto* Game=GetWorld()->GetGameState();
    const bool Active=(Sent || State.Gesture==EExplorerGesture::Invited) &&
        State.Ticket.IsValid() && IsValid(State.Partner) && Game &&
        State.EndSeconds>Game->GetServerWorldTimeSeconds();
    if (!InvitationNotice.IsEmpty() && (!Active || State.Ticket!=LastInvitation))
    {
        DismissNotification(InvitationNotice);
        InvitationNotice.Reset();
    }
    if (!Active || State.Ticket==LastInvitation) return;
    const auto* Equipment=Walker->FindComponentByClass<UFieldCamera>();
    if (Equipment && Equipment->ConsumesInspect()) return;
    LastInvitation=State.Ticket;
    const FString Who=FieldActions::Name(State.Partner);
    InvitationNotice=(Sent ? TEXT("Invited ") + Who : Who + TEXT(" invited you")) +
        TEXT("   ·   ") + FieldActions::Activity(State.Invitation) + TEXT("\n") +
        FieldActions::Shortcut(Session->PC.Get()) + (Sent ? TEXT("   Field actions to withdraw") : TEXT("   Field actions to respond"));
    Notify(InvitationNotice);
}

void SWayfinderMenu::OfferActions()
{
    auto* PC=Session->PC.Get();
    auto* Walker=PC->GetCharacter();
    if (!Session->FrontDoor && Session->IsReady() && !PC->LocalWalkState().bShowcase && Walker &&
        (Walker->FindComponentByClass<UExplorerHands>() || Walker->FindComponentByClass<UFieldCamera>()))
    {
        const auto State=FieldActions::Read(Walker);
        const bool Invited=State.Gesture==EExplorerGesture::Invited;
        if (PC->GetNetMode()!=NM_Standalone)
        {
            ActionGesture=uint8(State.Gesture);
            ActionTicket=State.Ticket;
            RegisterActiveTimer(.35f,FWidgetActiveTimerDelegate::CreateSP(this,&SWayfinderMenu::RefreshAction,Generation));
        }
        if (!Session->HUD->LegacyActions() && Page==EFieldPage::Home)
        {
            Add(TEXT("Gestures"),[this]{
                // A ticker registered by another ticker may run immediately.
                // Give Slate a frame to process GameOnly before testing capture.
                const auto Owner=Session->HUD;
                const auto Controller=Session->PC;
                if (!Owner.IsValid() || !Controller.IsValid() || !Session->Island()) return;
                const auto Subject=TWeakObjectPtr<ACharacter>(Controller->GetCharacter());
                const auto Level=TWeakObjectPtr<UWorld>(Controller->GetWorld());
                const auto WorldId=Session->Island()->WorldId;
                const uint64 ClosedFrame=GFrameCounter;
                const double Until=FPlatformTime::Seconds()+.4;
                Owner->CloseFieldMenu();
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
                    [Owner,Controller,Subject,Level,WorldId,ClosedFrame,Until](float){
                    auto* HUD=Owner.Get();
                    auto* Local=Controller.Get();
                    if (!HUD || !Local || Local->GetHUD()!=HUD || !HUD->Session ||
                        HUD->Session->PC.Get()!=Local || !Subject.IsValid() || Local->GetPawn()!=Subject.Get() ||
                        !Level.IsValid() || Local->GetWorld()!=Level.Get() || FPlatformTime::Seconds()>Until ||
                        !HUD->Session->Island() || HUD->Session->Island()->WorldId!=WorldId ||
                        HUD->IsFieldMenuOpen() || HUD->IsGestureWheelOpen() || HUD->ConstructionActive() ||
                        !FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive()) return false;
                    if (GFrameCounter==ClosedFrame) return true;
                    // Never revive a stale request or wait for a later focus change.
                    if (GFrameCounter!=ClosedFrame+1) return false;
#if WITH_EDITOR
                    if (FParse::Param(FCommandLine::Get(),TEXT("WheelReview")))
                        UE_LOG(LogTemp,Display,TEXT("WII pause return next frame"));
#endif
                    HUD->OpenGestureWheel(EKeys::Invalid,true);
                    if (!HUD->IsGestureWheelOpen() && !HUD->IsFieldMenuOpen())
                        HUD->Notify(TEXT("Gestures unavailable. Try again from the field."));
                    return false;
                }));
            },Invited ? FString(TEXT("Invitation")) : FieldActions::Shortcut(PC));
            Rows.Last().Hint=TEXT("Choose without holding. Aim or use arrows, then confirm with Enter or A.");
            return;
        }
        Add(TEXT("Field actions"),[this]{ BeginActions(); },
            Invited ? FString(TEXT("Invitation")) : FieldActions::Shortcut(PC));
        Rows.Last().Hint=Invited ? TEXT("An explorer is waiting. Open Field actions to accept or decline.")
            : PC->GetNetMode()==NM_Standalone ? TEXT("Try a gesture or sit down. Time resumes while you choose.")
            : TEXT("Gesture, sit down or invite another explorer. The world keeps moving.");
    }
}

void SWayfinderMenu::BeginActions()
{
    DirectActions=false;
    ActionParent=Page;
    ParentRow=Focus;
    // Let a moving explorer settle naturally before checking the ground.
    Session->HUD->SetActionBook(true);
    Show(EFieldPage::Actions);
}

void AWayfinderHUD::SetActionBook(bool Active)
{
    if (!Session || !Session->PC.IsValid()) return;
    auto* PC=Session->PC.Get();
    if (Active && OwnPause)
    {
        if (PC->SetPause(false)) OwnPause=false;
    }
    else if (!Active && !Session->FrontDoor && PC->GetNetMode()==NM_Standalone && !PC->IsPaused())
        OwnPause=PC->SetPause(true);
}

void SWayfinderMenu::ActionResult(bool Sent)
{
    if (Sent)
    {
        Session->HUD->GuideOpen=false;
        Session->HUD->CloseFieldMenu();
    }
    else
    {
        Show(EFieldPage::Actions);
        Description->SetText(FText::FromString(TEXT("That action is no longer available. Check your footing and try again.")));
    }
}

void SWayfinderMenu::ActionHint()
{
    if (!Rows.IsValidIndex(Focus) || !Description || !Session->PC.IsValid()) return;
    const auto& Row=Rows[Focus];
    const FText Issue=Row.Check ? Row.Check() : FText::GetEmpty();
    const FText Text=Issue.IsEmpty() ? FText::FromString(Row.Hint.IsEmpty() ? Detail : Row.Hint) : Issue;
    if (!Description->GetText().EqualTo(Text)) Description->SetText(Text);
}

EActiveTimerReturnType SWayfinderMenu::RefreshAction(double,float,uint32 Revision)
{
    if (Revision!=Generation || !Session->PC.IsValid() || !Session->HUD.IsValid() ||
        !Session->HUD->IsFieldMenuOpen()) return EActiveTimerReturnType::Stop;
    const auto Current=FieldActions::Read(Session->PC->GetCharacter());
    // A Slate active timer can replace the child tree between measurement
    // and paint. Measure the new scale boxes before this frame arranges them.
    auto RebuildForPaint=[this](EFieldPage Next,int32 Preferred){
        const float Scale=GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale();
        Show(Next,Preferred);
        SlatePrepass(Scale>0.f ? Scale : 1.f);
    };
    if (Page==EFieldPage::Home || Page==EFieldPage::Together)
    {
        const bool Invited=Current.Gesture==EExplorerGesture::Invited;
        if (Invited!=(ActionGesture==uint8(EExplorerGesture::Invited)) || (Invited && ActionTicket!=Current.Ticket))
        {
            // A new invitation may update a hint, never jump into a reply.
            RebuildForPaint(Page,Focus);
            return EActiveTimerReturnType::Stop;
        }
        return EActiveTimerReturnType::Continue;
    }
    if (ActionTicket!=Current.Ticket || ActionGesture!=uint8(Current.Gesture) || ActionPartner.Get()!=Current.Partner.Get() ||
        (Page==EFieldPage::Invite && !Companion.IsValid()))
    {
        // Never replace a focused gesture with a live consent button.
        RebuildForPaint(EFieldPage::Actions,INDEX_NONE);
        FocusRow(Rows.Num()-1);
        return EActiveTimerReturnType::Stop;
    }
    ActionHint();
    return EActiveTimerReturnType::Continue;
}

void SWayfinderMenu::OfferObservation()
{
#if __has_include("../Wildlife/LivingWilds.h")
    auto* PC=Session->PC.Get();
    auto* Island=Session->Island();
    auto* Walker=PC ? PC->GetCharacter() : nullptr;
    if (!Walker || !Island || !Island->Ready || !Island->WorldId.IsValid() || !PC->PlayerCameraManager) return;
    const auto* Camera=Walker->FindComponentByClass<UFieldCamera>();
    if (Camera && Camera->CameraPhase()!=0) return;
    FWildSubject Seen{};
    const auto* Wildlife=PC->GetWorld()->GetSubsystem<UWildlifeWorld>();
    const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
    if (Wildlife && Wildlife->Observe(View.Location,View.Rotation.Vector(),Seen) &&
        Seen.World==Island->WorldId && !Seen.Species.IsNone())
    {
        ObservedSubject=Seen.Id;
        ObservedWorld=Seen.World;
        ObservedBy=Walker;
        // A gull may have crossed the view before Enter. The observation
        // belongs to the instant E was pressed and grants no world action.
        const FVector ToSubject=Seen.Center-View.Location;
        const int32 Bearing=FMath::RoundToInt(FRotator::ClampAxis(ToSubject.Rotation().Yaw))%360;
        const FString Sighting=FString::Printf(TEXT("%s   ·   %03d°   ·   %.1f m"),*Seen.Species.ToString(),Bearing,ToSubject.Size()*.01);
        Add(TEXT("Observe wildlife"),[this,Sighting,World=Seen.World,Observer=TWeakObjectPtr<ACharacter>(Walker)]{
            const auto* Current=Session->Island();
            if (!Observer.IsValid() || !Session->PC.IsValid() || Session->PC->GetCharacter()!=Observer.Get() ||
                !Current || !Current->Ready || Current->WorldId!=World)
            {
                Description->SetText(FText::FromString(TEXT("Your journey changed. Reopen Field actions to observe again.")));
                return;
            }
            DraftNote=Sighting;
            NoteError.Reset();
            Show(EFieldPage::Write);
            Choose(0);
        },Seen.Species.ToString());
        Rows.Last().Hint=TEXT("Start a field note with the observed species, bearing and sighting distance.");
    }
#endif
}

void SWayfinderMenu::ActionsPage()
{
    using namespace FieldActions;
    auto* PC=Session->PC.Get();
    auto* Walker=PC->GetCharacter();
    Kicker=TEXT("EXPLORER     /     IN THE FIELD");
    Title=TEXT("Field actions");
    Detail=TEXT("Actions happen in real time. Return here to stop a gesture.");
    if (Page==EFieldPage::Equipment)
    {
        Title=TEXT("Field camera");
        const auto* Camera=Walker ? Walker->FindComponentByClass<UFieldCamera>() : nullptr;
        const auto* Controls=Camera ? Camera->Definition.Get() : nullptr;
        auto Line=[this,PC](const TCHAR* Label,FKey Key){ Add(Label,nullptr,PC->KeyLabel(Key)); };
        Line(TEXT("Equip or stow"),EKeys::B);
        Line(Controls && !Controls->bToggleRaise ? TEXT("Hold to raise") : TEXT("Raise / lower"),EKeys::RightMouseButton);
        Line(TEXT("Take photograph"),EKeys::LeftMouseButton);
        if (Controls && Controls->bAllowAutofocus)
            Line(HasFocusLock<UFieldCamera>() ? TEXT("Autofocus  ·  hold to lock") : TEXT("Autofocus"),EKeys::F);
        const FString NearFar=PC->KeyLabel(EKeys::Z)+TEXT(" / ")+PC->KeyLabel(EKeys::X);
        Add(TEXT("Focus nearer / farther"),nullptr,NearFar);
        Line(TEXT("Finder guides"),EKeys::Tab);
        Line(TEXT("Composition grid"),EKeys::Insert);
        Line(TEXT("Review last photograph"),EKeys::PageUp);
        Line(TEXT("Histogram & detail"),EKeys::I);
        Detail=HasFocusLock<UFieldCamera>()
            ? FString::Printf(TEXT("Hold Left Ctrl with %s for fine focus. Find your photographs in the Explorer’s Journal."),*NearFar)
            : FString(TEXT("Use these controls in the world. Find your photographs in the Explorer’s Journal."));
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    const auto State=Read(Walker);
    ActionTicket=State.Ticket;
    ActionPartner=State.Partner;
    ActionGesture=uint8(State.Gesture);
    RegisterActiveTimer(.35f,FWidgetActiveTimerDelegate::CreateSP(this,&SWayfinderMenu::RefreshAction,Generation));
    TWeakObjectPtr<UExplorerHands> Hands = Walker ? Walker->FindComponentByClass<UExplorerHands>() : nullptr;
    if (Hands.IsValid() && State.Gesture!=Gesture::Idle)
    {
        const bool Incoming=State.Gesture==Gesture::Invited;
        const bool Outgoing=State.Gesture==Gesture::Offered;
        const auto Kind=State.Invitation;
        const auto Peer=ActionPartner;
        const auto Ticket=State.Ticket;
        if (State.Gesture==Gesture::Sit)
            Detail=TEXT("Stand to walk again or go back to stay seated.");
        if (Kind!=Pair::None)
        {
            Title=Activity(Kind);
            Detail=Name(Peer.Get()) + (Incoming ? TEXT(" has invited you. Only accept if you want to join.")
                : Outgoing ? TEXT(" has yet to respond. You can withdraw your invitation.") : TEXT(" is with you."));
        }
        if (Incoming && Peer.IsValid() && Ticket.IsValid())
        {
            Add(TEXT("Accept invitation"),[this,Hands,Kind,Peer,Ticket]{
                ActionResult(Hands.IsValid() && Peer.IsValid() && Hands->AgreePair(Kind,Peer.Get(),Ticket));
            });
            Rows.Last().RequiresConsent=true;
        }
        if (Ticket.IsValid())
            Add(Incoming ? TEXT("Decline") : Outgoing ? TEXT("Withdraw invitation") :
                State.Gesture==Gesture::Sit ? TEXT("Stand up") : TEXT("End gesture"),[this,Hands,Ticket]{
                    ActionResult(Hands.IsValid() && Hands->EndExpression(Ticket));
                });
    }
    else if (Hands.IsValid() && Page==EFieldPage::Invite && Companion.IsValid())
    {
        const auto Peer=Companion;
        Title=Name(Peer.Get());
        Kicker=TEXT("TOGETHER     /     INVITE");
        for (Pair Kind : {Pair::Greeting,Pair::SharedView,Pair::Portrait,Pair::HighFive,Pair::Handshake})
        {
            const FVector Point=Target(Walker,Kind);
            Add(Activity(Kind),[this,Hands,Peer,Kind,Point]{
                if (Hands.IsValid() && Peer.IsValid())
                {
                    const FText Issue=Hands->PairIssue(Kind,Peer.Get(),Point);
                    if (!Issue.IsEmpty()) { Description->SetText(Issue); return; }
                }
                ActionResult(Hands.IsValid() && Peer.IsValid() && Hands->RequestPair(Kind,Peer.Get(),Point));
            },TEXT("Invite"));
            Rows.Last().Check=[Hands,Peer,Kind,Point]{
                return Hands.IsValid() && Peer.IsValid() ? Hands->PairIssue(Kind,Peer.Get(),Point)
                    : FText::FromString(TEXT("Your companion has moved on."));
            };
            Rows.Last().Hint=Kind==Pair::Portrait ? TEXT("Invite your companion to face an imagined lens four metres ahead.")
                : Kind==Pair::SharedView ? TEXT("Invite your companion to look where you aimed, eighteen metres ahead.")
                : TEXT("Your companion can accept or decline. You can withdraw at any time.");
        }
    }
    else if (Hands.IsValid())
    {
        if (Page==EFieldPage::Actions) OfferObservation();
        auto Solo=[this,Hands](Gesture Kind,const TCHAR* Label,const TCHAR* Help){
            Add(Label,[this,Hands,Kind]{
                if (Hands.IsValid())
                {
                    const FText Issue=Hands->GestureIssue(Kind);
                    if (!Issue.IsEmpty()) { Description->SetText(Issue); return; }
                }
                ActionResult(Hands.IsValid() && Hands->RequestGesture(Kind));
            });
            Rows.Last().Check=[Hands,Kind]{ return Hands.IsValid() ? Hands->GestureIssue(Kind)
                : FText::FromString(TEXT("Return to your explorer.")); };
            Rows.Last().Hint=Help;
        };
        const FString WaveHelp=PC->LocalWalkState().bFirstPerson
            ? FString::Printf(TEXT("Raise a hand in greeting. Press %s in the world to see your explorer in third person."),*PC->KeyLabel(EKeys::V))
            : FString(TEXT("Raise a hand in greeting. Your explorer lowers it after a moment."));
        Solo(Gesture::Wave,TEXT("Wave"),*WaveHelp);
        Solo(Gesture::Point,TEXT("Point"),TEXT("Point in the direction you were looking."));
        Solo(Gesture::Look,TEXT("Take in the view"),TEXT("Pause for a moment and look into the distance."));
        Solo(Gesture::Sit,TEXT("Sit down"),TEXT("Settle on dry ground. Reopen Field actions to stand."));
        Solo(Gesture::Rest,TEXT("Rest"),TEXT("Relax your stance for a moment."));
        Solo(Gesture::Portrait,TEXT("Portrait pose"),TEXT("Hold still for a photograph."));
        if (PC->GetNetMode()!=NM_Standalone)
        {
            if (const auto* Game=PC->GetWorld()->GetGameState())
                for (const auto& Person : Game->PlayerArray)
                {
                    auto* Other=IsValid(Person) ? Cast<ACharacter>(Person->GetPawn()) : nullptr;
                    if (!Other || Other==Walker || !Other->FindComponentByClass<UExplorerHands>()) continue;
                    Add(Name(Other),[this,Peer=TWeakObjectPtr<ACharacter>(Other)]{
                        if (Peer.IsValid()) { Companion=Peer; ActionRow=Focus; Show(EFieldPage::Invite); }
                        else Show(Page);
                    },TEXT("Together"));
                    Rows.Last().Hint=TEXT("Choose an activity to invite this explorer. Nothing starts without agreement.");
                }
        }
    }
    else Detail=TEXT("Return to your explorer to use gestures.");
    if (Page==EFieldPage::Actions && Walker && Walker->FindComponentByClass<UFieldCamera>())
    {
        Add(TEXT("Camera controls"),[this]{ ActionRow=Focus; Show(EFieldPage::Equipment); },PC->KeyLabel(EKeys::B));
        Rows.Last().Hint=State.Gesture==Gesture::Sit ? TEXT("Stand up before equipping your camera. You can still review its controls here.")
            : State.Gesture!=Gesture::Idle ? TEXT("Finish this action before equipping your camera. Review its controls here.")
            : TEXT("See how to equip, focus, take a photograph and review it.");
    }
    if(Page==EFieldPage::Actions&&Walker&&Session->Solo()){
        const auto* Wing=Walker->FindComponentByClass<UKestrelPractice>();
        Add(Wing&&Wing->Armed()?TEXT("Stow Sparrow glider"):TEXT("Equip Sparrow glider"),[this]{
            auto* Explorer=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr;
            if(Explorer&&UKestrelPractice::ToggleEquipment(*Explorer,Session->Island())){Session->HUD->CloseFieldMenu();return;}
            Detail=TEXT("Stand on stable ground, fold the wing and stow the camera or winch first.");Show(Page,Focus);
        },PC->KeyLabel(EKeys::F3));
        Rows.Last().Hint=FString::Printf(TEXT("%s or left click arms your next jump/deploys or folds. W/S flaps, A/D bank, hold S near ground to flare. Customize both keys in Settings > Keybinds > Glider."),*PC->KeyLabel(EKeys::F4));
        Add(TEXT("Glider settings"),[this]{OpenCompassManual(TEXT("Flight"));},TEXT("Field Manual"));
        Rows.Last().Hint=TEXT("Open Compass at flight handling; Back returns to these equipment actions.");
    }
    Add(TEXT("Back"),[this]{ Back(); });
}
