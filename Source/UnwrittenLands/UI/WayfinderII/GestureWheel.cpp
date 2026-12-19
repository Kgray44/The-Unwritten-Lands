#include "GestureWheel.h"
#include "Bearing.h"
#include "Tide.h"
#include "OverlayAccess.h"
#include "../../Character/ExplorerHands.h"
#include "../../Equipment/FieldCamera.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"

namespace WayfinderII
{
using GKind=EExplorerGesture;
using PKind=EExplorerInvitation;

// Lock the viewed companion before aim is diverted from the camera.
static ACharacter* Companion(AHorizonController* PC)
{
    if (PC->GetNetMode()==NM_Standalone) return nullptr;
    const auto* Game=PC->GetWorld()->GetGameState();
    if (!Game) return nullptr;
    FVector Eye;
    FRotator View;
    PC->GetPlayerViewPoint(Eye,View);
    double Best=.8;
    ACharacter* Found=nullptr;
    for (const auto& Person:Game->PlayerArray)
    {
        auto* Other=IsValid(Person) ? Cast<ACharacter>(Person->GetPawn()) : nullptr;
        if (!Other || Other==PC->GetPawn() || Other->GetDistanceTo(PC->GetPawn())>650.f ||
            !Other->FindComponentByClass<UExplorerHands>()) continue;
        const double Dot=View.Vector().Dot((Other->GetActorLocation()-Eye).GetSafeNormal());
        if (Dot>Best && PC->LineOfSightTo(Other,Eye))
        {
            Best=Dot;
            Found=Other;
        }
    }
    return Found;
}

void SWheel::Construct(const FArguments&,TSharedRef<FWayfinderSession> InSession,FKey Trigger,bool Toggle)
{
    Session=InSession;
    PrepareCues(*Session);
    Opener=Held=Trigger;
    PressMode=Session->PressToOpen();
    // Sample before the viewport flush. Previous camera input cannot choose
    // an action simply because an axis is still deflected on opening.
    Stick=FVector2D(Session->PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX),
        -Session->PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY));
    Pad=Held.IsGamepadKey();
    PadConnected=FSlateApplication::Get().IsGamepadAttached();
    Walker=Session->PC->GetCharacter();
    World=Session->Island()->WorldId;
    Hands=Walker->FindComponentByClass<UExplorerHands>();
    const auto State=FieldActions::Read(Walker.Get());
    Original=State.Gesture;
    Invitation=State.Invitation;
    Ticket=State.Ticket;
    Peer=Original==GKind::Idle ? Companion(Session->PC.Get()) : State.Partner.Get();
    if (Peer.IsValid()) Subject=FieldActions::Name(Peer.Get());
    Latched=Toggle || Original==GKind::Invited;
    UpdateClock();
    Populate();
    SetCanTick(false);
    RegisterActiveTimer(.15f,FWidgetActiveTimerDelegate::CreateSP(this,&SWheel::Refresh));
    FSlateApplication::Get().OnApplicationActivationStateChanged().AddSP(this,&SWheel::Activation);
}

void SWheel::Detach()
{
    Closing=true;
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnApplicationActivationStateChanged().RemoveAll(this);
}

void SWheel::Activation(bool Active)
{
    if (!Active) Finish(false);
}

void SWheel::Populate()
{
    Choices.Reset();
    if (Original!=GKind::Idle)
    {
        if (Original==GKind::Invited)
            Choices.Add({EMark::Accept,TEXT("Accept")});
        if (Original==GKind::Sit && Invitation==PKind::None)
            Choices.Add({EMark::Stand,TEXT("Stand")});
        else Choices.Add({EMark::End,Original==GKind::Invited ? TEXT("Decline") :
            Original==GKind::Offered ? TEXT("Withdraw") : TEXT("Finish")});
    }
    else if (Social)
    {
        auto Offer=[this](EMark Mark,const TCHAR* Title,PKind Kind){
            Choices.Add({Mark,Title,GKind::Idle,Kind,FieldActions::Target(Walker.Get(),Kind)});
        };
        Offer(EMark::Greet,TEXT("Greet"),PKind::Greeting);
        Offer(EMark::Five,TEXT("High five"),PKind::HighFive);
        Offer(EMark::Handshake,TEXT("Shake hands"),PKind::Handshake);
        Offer(EMark::Portrait,TEXT("Pose together"),PKind::Portrait);
        Offer(EMark::Share,TEXT("Share view"),PKind::SharedView);
    }
    else
    {
        Choices={{EMark::Wave,TEXT("Wave"),GKind::Wave},{EMark::Point,TEXT("Point"),GKind::Point},
            {EMark::View,TEXT("Admire"),GKind::Look},{EMark::Sit,TEXT("Sit"),GKind::Sit},
            {EMark::Rest,TEXT("Rest"),GKind::Rest},{EMark::Pose,TEXT("Pose"),GKind::Portrait}};
    }
    Pointer=FVector2D::ZeroVector;
    UsingStick=false;
    WaitForStick=Stick.SizeSquared()>=.09;
    Select(INDEX_NONE);
}

bool SWheel::Current() const
{
    auto* PC=Session->PC.Get();
    if (Closing || LostFocus || !PC || PressMode!=Session->PressToOpen() ||
        (Opener.IsValid() && !Opener.IsGamepadKey() && PC->BoundKey(EKeys::E)!=Opener) ||
        !Session->HUD.IsValid() || !Session->Preferences.IsValid() ||
        !Walker.IsValid() || !Hands.IsValid() || PC->GetPawn()!=Walker.Get() || !PC->IsLocalController() ||
        PC->GetViewTarget()!=Walker.Get() || PC->IsPaused() || Session->HUD->CleanView || Session->HUD->CaptureFrame==GFrameCounter) return false;
    auto* Island=Session->Island();
    if (!Island || !Island->Ready || Island->WorldId!=World || Island->IsShowcase()) return false;
    auto* View=Session->HUD->Viewport.Get();
    if (!View || !View->IgnoreInput() || View->GetMouseCaptureMode()!=EMouseCaptureMode::NoCapture ||
        View->GetMouseLockMode()!=EMouseLockMode::LockAlways || PC->bShowMouseCursor ||
        !Session->HUD->GestureAccess || !Session->HUD->GestureAccess->Current()) return false;
    const auto* Camera=Walker->FindComponentByClass<UFieldCamera>();
    if (Camera && (Camera->CameraPhase()!=0 || Camera->ConsumesInspect())) return false;
    const auto* Expression=Walker->FindComponentByClass<UExplorerExpression>();
    if (!Expression) return false;
    const auto& State=Expression->Expression;
    if (State.Gesture!=Original || State.Ticket!=Ticket || State.Invitation!=Invitation) return false;
    if (Original==GKind::Idle) return !Social || (Peer.IsValid() && Companion(PC)==Peer.Get());
    const auto* Game=PC->GetWorld()->GetGameState();
    return Ticket.IsValid() && Game && State.EndSeconds>Game->GetServerWorldTimeSeconds() &&
        (Invitation==PKind::None || (Peer.IsValid() && Peer.Get()==State.Partner.Get()));
}

template<class Provider>
static bool ResponseAvailable(const Provider& Hands,EMark Mark,PKind Invitation,ACharacter* Peer,FGuid Ticket)
{
    if constexpr (requires { Hands.CanAgreePair(Invitation,Peer,Ticket); })
        if (Mark==EMark::Accept) return Hands.CanAgreePair(Invitation,Peer,Ticket);
    if constexpr (requires { Hands.CanRequestStand(Ticket); })
        if (Mark==EMark::Stand) return Hands.CanRequestStand(Ticket);
    if constexpr (requires { Hands.CanEndExpression(Ticket); })
        if (Mark==EMark::End) return Hands.CanEndExpression(Ticket);
    // Original engine adapters validate again in the request itself.
    return true;
}

FText SWheel::Issue(const FIntent& Item) const
{
    if (Item.Pair!=PKind::None) return Hands->PairIssue(Item.Pair,Peer.Get(),Item.Aim);
    if (Item.Solo!=GKind::Idle) return Hands->GestureIssue(Item.Solo);
    if (!ResponseAvailable(*Hands.Get(),Item.Mark,Invitation,Peer.Get(),Ticket))
        return FText::FromString(TEXT("This action is no longer available."));
    return FText::GetEmpty();
}

void SWheel::Select(int32 Index)
{
    if (Index!=Selected && Index!=INDEX_NONE) Cue(*Session,false);
    Selected=Index;
    Changed=FPlatformTime::Seconds();
    Reason=Choices.IsValidIndex(Index) && Current() ? Issue(Choices[Index]).ToString() : FString();
    Press.Observe(Selected,Reason.IsEmpty());
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SWheel::UpdateClock()
{
    if (Original!=GKind::Invited && Original!=GKind::Offered) return;
    const auto* Game=Walker.IsValid() ? Walker->GetWorld()->GetGameState() : nullptr;
    if (!Game) return;
    const auto State=FieldActions::Read(Walker.Get());
    if (State.Ticket!=Ticket) return;
    const int32 Left=FMath::Max(0,FMath::CeilToInt(State.EndSeconds-Game->GetServerWorldTimeSeconds()));
    if (SecondsLeft!=Left)
    {
        SecondsLeft=Left;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
}

EActiveTimerReturnType SWheel::Refresh(double,float)
{
    if (!Current() || !HasAnyUserFocus().IsSet() ||
        (PadConnected && (Pad || Opener.IsGamepadKey() || Decision.IsGamepadKey()) &&
            !FSlateApplication::Get().IsGamepadAttached()))
    {
        Finish(false);
        return EActiveTimerReturnType::Stop;
    }
    UpdateClock();
    if (Choices.IsValidIndex(Selected))
    {
        FString Next=Issue(Choices[Selected]).ToString();
        Press.Observe(Selected,Next.IsEmpty());
        if (Next!=Reason) { Reason=MoveTemp(Next); Invalidate(EInvalidateWidgetReason::Paint); }
    }
    return EActiveTimerReturnType::Continue;
}

void SWheel::Finish(bool Confirm,bool Book)
{
    if (Closing || !Session->HUD.IsValid()) return;
    const auto KeepAlive=SharedThis(this);
    auto* HUD=Session->HUD.Get();
    FString Feedback;
    if (Confirm && HasAnyUserFocus().IsSet() && Choices.IsValidIndex(Selected))
    {
        const auto& Item=Choices[Selected];
        if (!Current() || CameraBusy(*Session->PC.Get())) Feedback=TEXT("The situation changed. Choose again.");
        else if (const auto Problem=Issue(Item); !Problem.IsEmpty()) Feedback=Problem.ToString();
        else
        {
            bool Submitted=false;
            if (Item.Pair!=PKind::None) Submitted=Hands->RequestPair(Item.Pair,Peer.Get(),Item.Aim);
            else if (Item.Solo!=GKind::Idle) Submitted=Hands->RequestGesture(Item.Solo);
            else if (Item.Mark==EMark::Accept && Original==GKind::Invited)
                Submitted=Hands->AgreePair(Invitation,Peer.Get(),Ticket);
            else if (Item.Mark==EMark::Stand) Submitted=Hands->RequestStand(Ticket);
            else if (Item.Mark==EMark::End) Submitted=Hands->EndExpression(Ticket);
            if (!Submitted) Feedback=TEXT("Action unavailable. Try again.");
            else HUD->TrackGesture(Walker.Get(),{World,Ticket,Original,Item.Solo,Item.Pair,
                Item.Mark==EMark::Accept ? Invitation : PKind::None,Peer});
        }
    }
    HUD->CloseGestureWheel(Book && Current());
    if (!Feedback.IsEmpty()) HUD->Notify(Feedback);
}

void SWheel::Arm(FKey Key,bool Accept,bool Book)
{
    // Retain input until the matching physical up. Never turn a cancel
    // into an action if the player releases the wheel trigger first.
    Decision=Key;
    Confirming=Accept;
    BookOnRelease=Book;
    // A blocked press stays blocked even if the next authority sample clears it.
    const bool Eligible=Accept && Choices.IsValidIndex(Selected) && Reason.IsEmpty() &&
        HasAnyUserFocus().IsSet() && Current() && Issue(Choices[Selected]).IsEmpty();
    Press.Begin(Selected,Eligible);
}

void SWheel::Release(FKey Key)
{
    if (Decision.IsValid())
    {
        if (Key==Decision)
        {
            const bool Submit=Confirming && Press.Matches(Selected);
            if (Latched && Confirming && !Submit && Current())
            {
                Decision=EKeys::Invalid;
                Confirming=false;
                Press={};
                return;
            }
            Finish(Submit,BookOnRelease);
        }
        else if (Key==Held) Held=EKeys::Invalid;
        return;
    }
    if (Held!=Key) return;
    Held=EKeys::Invalid;
    if (!Latched) Finish(true);
}

FReply SWheel::OnKeyDown(const FGeometry&,const FKeyEvent& Event)
{
    const auto Key=Event.GetKey();
    if (Event.IsRepeat() || Key==Held || Closing) return FReply::Handled();
    Pad=Key.IsGamepadKey();
    const bool Up=Key==EKeys::Up || Key==EKeys::Gamepad_DPad_Up;
    const bool Down=Key==EKeys::Down || Key==EKeys::Gamepad_DPad_Down;
    const bool Backward=Up || Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left;
    const bool Forward=Down || Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right;
    if ((Latched && Key==Opener) || Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right || Key==EKeys::F10 ||
        Key==EKeys::Gamepad_Special_Right || Key==EKeys::Gamepad_Special_Left) Arm(Key,false);
    // Navigation while holding confirm must reach Select so moving away
    // cancels that press, even when the player returns to the same slice.
    else if ((Backward || Forward) && (!Decision.IsValid() || Confirming))
    {
        Pointer=FVector2D::ZeroVector;
        UsingStick=false;
        Select(Up ? 0 : Down ? Sector(0,1,Choices.Num()) : Step(Selected,Backward ? -1 : 1,Choices.Num()));
    }
    else if (Decision.IsValid()) return FReply::Handled();
    else if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom) Arm(Key,true);
    else if (Key==EKeys::Tab || Key==EKeys::F1 || Key==EKeys::Gamepad_FaceButton_Left) Arm(Key,false,true);
    else if ((Key==EKeys::Q || Key==EKeys::F2 || Key==EKeys::Gamepad_FaceButton_Top) && Peer.IsValid() && Original==GKind::Idle && Current())
    {
        Social=!Social;
        Populate();
    }
    return FReply::Handled();
}

FReply SWheel::OnKeyUp(const FGeometry&,const FKeyEvent& Event)
{
    Release(Event.GetKey());
    return FReply::Handled();
}

FReply SWheel::OnMouseMove(const FGeometry& Geo,const FPointerEvent& Event)
{
    const FVector2D Delta=Event.GetCursorDelta();
    if (Delta.IsNearlyZero()) return FReply::Handled();
    Pad=UsingStick=false;
    Pointer=(Pointer+Delta/FMath::Clamp(Geo.GetLocalSize().Y*.13,60.,150.)).GetClampedToMaxSize(1.);
    const int Next=Sector(Pointer.X,Pointer.Y,Choices.Num(),Selected);
    if (Next!=Selected) Select(Next);
    return FReply::Handled();
}

FReply SWheel::OnMouseButtonDown(const FGeometry&,const FPointerEvent& Event)
{
    const auto Key=Event.GetEffectingButton();
    if (Key!=Held && (Key==EKeys::RightMouseButton || (Latched && Key==Opener))) Arm(Key,false);
    else if (!Decision.IsValid() && Key!=Held && Key==EKeys::LeftMouseButton) Arm(Key,true);
    return FReply::Handled();
}

FReply SWheel::OnMouseButtonUp(const FGeometry&,const FPointerEvent& Event)
{
    Release(Event.GetEffectingButton());
    return FReply::Handled();
}

FReply SWheel::OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& Event)
{
    if (Event.GetKey()==EKeys::Gamepad_RightX) Stick.X=Event.GetAnalogValue();
    else if (Event.GetKey()==EKeys::Gamepad_RightY) Stick.Y=-Event.GetAnalogValue();
    else return FReply::Handled();
    if (WaitForStick)
    {
        if (Stick.SizeSquared()<.09) WaitForStick=false;
        return FReply::Handled();
    }
    if (Stick.SizeSquared()>=.09) Pad=UsingStick=true;
    if (UsingStick)
    {
        Pointer=FVector2D::ZeroVector;
        const int Next=Sector(Stick.X,Stick.Y,Choices.Num(),Selected);
        if (Selected!=Next) Select(Next);
        if (Next==INDEX_NONE) UsingStick=false;
    }
    return FReply::Handled();
}
}
