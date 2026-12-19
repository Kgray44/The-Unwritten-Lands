#pragma once

#include "../WayfinderMenu.h"
#include "Bearing.h"
#include "../../Character/ExplorerExpression.h"
#include "Widgets/SLeafWidget.h"

class UExplorerHands;

namespace FieldActions
{
FString Name(ACharacter* Other);
FString Activity(EExplorerInvitation Kind);
FVector Target(ACharacter* Walker,EExplorerInvitation Kind);
FExplorerGestureState Read(ACharacter* Walker);
}

namespace WayfinderII
{
enum class EMark : uint8 { Wave,Point,View,Sit,Rest,Pose,Greet,Share,Portrait,Five,Handshake,Stand,End,Accept };
struct FIntent
{
    EMark Mark;
    FString Label;
    EExplorerGesture Solo=EExplorerGesture::Idle;
    EExplorerInvitation Pair=EExplorerInvitation::None;
    FVector Aim=FVector::ZeroVector;
};

struct FSubmittedGesture
{
    FGuid World,Ticket;
    EExplorerGesture Previous,Solo;
    EExplorerInvitation Offer,Answer;
    TWeakObjectPtr<ACharacter> Partner;
};

class SWheel final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SWheel) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&, TSharedRef<FWayfinderSession> InSession,FKey Trigger,bool Toggle);
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(580,580); }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnFocusReceived(const FGeometry&,const FFocusEvent&) override
    {
        return FReply::Handled().UseHighPrecisionMouseMovement(SharedThis(this));
    }
    void OnFocusLost(const FFocusEvent&) override
    {
        // A new focus path cannot inherit a pending release from this one.
        LostFocus=true;
        Press={};
    }
    FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override
    {
        return FCursorReply::Cursor(EMouseCursor::None);
    }
    FReply OnKeyDown(const FGeometry&,const FKeyEvent&) override;
    FReply OnKeyUp(const FGeometry&,const FKeyEvent&) override;
    FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent&) override;
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,
        const FWidgetStyle&,bool) const override;
    void Detach();
#if WITH_EDITOR
    int32 Selection() const { return Selected; }
    mutable double FirstPaint=0.;
#endif
private:
    TSharedPtr<FWayfinderSession> Session;
    TWeakObjectPtr<ACharacter> Walker, Peer;
    TWeakObjectPtr<UExplorerHands> Hands;
    FGuid Ticket,World;
    EExplorerGesture Original=EExplorerGesture::Idle;
    EExplorerInvitation Invitation=EExplorerInvitation::None;
    FKey Opener,Held,Decision;
    bool LostFocus=false,WaitForStick=false,PressMode=false;
    ConfirmPress Press;
    int32 SecondsLeft=0;
    bool Confirming=false,BookOnRelease=false,PadConnected=false;
    void UpdateClock();
    void Arm(FKey Key,bool Accept,bool Book=false);
    TArray<FIntent> Choices;
    int32 Selected=INDEX_NONE;
    bool Latched=false,Social=false,Pad=false,UsingStick=false,Closing=false;
    FVector2D Pointer=FVector2D::ZeroVector,Stick=FVector2D::ZeroVector;
    FString Subject,Reason;
    double Changed=0.;
    void Populate();
    bool Current() const;
    FText Issue(const FIntent&) const;
    void Select(int32 Index);
    void Finish(bool Confirm,bool Book=false);
    void Release(FKey Key);
    void Activation(bool Active);
    EActiveTimerReturnType Refresh(double,float);
};
}
