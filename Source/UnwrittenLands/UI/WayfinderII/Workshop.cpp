#include "../WayfinderMenu.h"
#if __has_include("../../Engineering/WindwardWorkshop.h")
#include "../../Engineering/WindwardWorkshop.h"
#include "WorkshopView.h"
#include "LeadRoute.h"
#include "WinchGuide.h"
#include "MeterContact.h"
#include "CableSectionPanel.h"
#include "../../Engineering/FieldDevices.h"
#include "ReelRefit.h"
#if __has_include("../../Equipment/ReelHost.h") && __has_include("../../Tether/RefitTable.h")
#define WII_HAS_REFIT 1
#else
#define WII_HAS_REFIT 0
#endif
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerInput.h"
#if WITH_EDITOR
#include "InputKeyEventArgs.h"
#endif
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SViewport.h"

namespace WayfinderII
{
namespace Bench=Jig::Model;

class SWorkshop final : public SLeafWidget
{
    enum class Tool { Inspect, Part, Lead, Rim, Remove };
    enum class Action { None, Starter, Lead, Rim, Crank, Undo, Remove, Confirm, Leave,
        Cancel, Lift, Pick, Back, Next, Rotate, Reverse, Adjust, RefitReel, Dismantle, Snap, Grid, Redo, Grab,
        TraceWire, NextWire, CutWire, Shorten, Lengthen, Unbelt, UndoRim, Thinner, Thicker, Guide, CableSection, GroundRig };
    struct Target
    {
        Action Op=Action::None;
        Bench::Id Item=0;
        int Index=-1;
        Bench::Token Shown{};
        bool operator==(const Target&) const=default;
    };
    TWeakObjectPtr<AWayfinderHUD> Owner;
    TWeakObjectPtr<UWindwardWorkshop> Host;
    TWeakObjectPtr<APawn> Walker;
    Bench::Serial Binding=0;
    Bench::Stamp Painted{},Pressed{};
    FVector2D PressPoint=FVector2D::ZeroVector;
#if WITH_EDITOR
    bool FollowGrip=false;
    TArray<Ingenuity::Forge::Wire> BeforeRemoval;
    Bench::Id RemovedSwitch=0,ReviewLamp=0;
    Bench::Id ReviewFirst=0,ReviewSecond=0;
    Bench::Token LastFit{};
    Jig::Vec LampHome{};
    TOptional<FTransform> FrontView;
#endif
#if WII_HAS_REFIT
    FReelRefit RefitPanel;
#endif
    Jig::PartsTray Tray;
    Jig::CarriedPart Hand;
    Jig::RimRoute Rims;
    Bench::Id DetachWheel=0,DetachPath=0;
    Bench::Stamp DetachSeen{};
    int PickedRims=0;
    Jig::LeadRoute Leads;
    Jig::TrayLayout Bar{};
    Tool Mode=Tool::Inspect;
    Jig::Adjustment Axis=Jig::Adjustment::Yaw;
    Target Hover{},Down{};
    int WireCycle=0;
    Bench::Id SelectedWire=0;
    static bool GaugeEdit(Action Op) { return Op==Action::Thinner || Op==Action::Thicker; }
    static bool OnWire(Action Op)
    {
        return Op==Action::TraceWire || Op==Action::NextWire || Op==Action::CutWire ||
            Op==Action::Shorten || Op==Action::Lengthen || GaugeEdit(Op);
    }
    Jig::PointerPull Pull;
    std::optional<Jig::Grip> GripPoint;
    std::optional<Jig::Sight> DropRay;
    Bench::Id DropPost=0;
    int DropPin=-1;
    bool LooseLead=false,DropFree=false;
    double DropAt=0.;
    struct TerminalMark { FVector2D Pixel; Bench::Id Item; int Pin; };
    TArray<TerminalMark,TInlineAllocator<16>> Marks;
    Bench::Token Shown{};
    FKey HeldKey;
    FVector2D Pointer=FVector2D::ZeroVector,Stick=FVector2D::ZeroVector,Extent=FVector2D::ZeroVector;
    FVector2D LastPointer=FVector2D::ZeroVector;
    double LastTime=0.,Until=0.;
    FString Note,PlacementFailure;
    bool Lost=false,Pad=false,HadPad=false,Ready=false;
    FKey ViewButton;
    FVector2D ViewTravel=FVector2D::ZeroVector;
    FVector2D OrbitDelta=FVector2D::ZeroVector,PanDelta=FVector2D::ZeroVector;
    double ZoomSteps=0.;
    FCableSectionPanel SectionPanel;
    bool Guiding=false,GroundRequested=false;
    static constexpr double GroundX=-262.;
    bool DragView=false,ResetView=false;
    bool ViewPending() const
    {
        return ResetView || ZoomSteps!=0. || !OrbitDelta.IsNearlyZero() || !PanDelta.IsNearlyZero();
    }
    void ClearMotion()
    {
        ResetView=false;
        OrbitDelta=PanDelta=FVector2D::ZeroVector;
        ZoomSteps=0.;
    }
#include "WorkshopMeter.inl"
    bool CanMoveView() const
    {
        if (Measuring || SectionPanel.Active()) return false;
#if WII_HAS_REFIT
        if (RefitPanel.Active()) return false;
#endif
#if WITH_EDITOR
        if (FrontView.IsSet()) return false;
#endif
        return !Pull.Held() && !HeldKey.IsValid() && HasMouseCapture() && Current() && Jig::InView(*Owner.Get());
    }
    // Consume one batch after the current frame's picks. The following
    // camera update and HUD paint must agree before a click can commit.
    void MoveView(const Jig::Sight& Ray)
    {
        if (!ViewPending()) return;
        const double Width=FMath::Max(1.,double(Extent.X));
        const double Scale=1.2988151864/Width; // 2*tan(66 degrees / 2)
        const auto Aim=Ray.AtDepth(0.).value_or(Jig::Vec{0.,0.,140.});
        if (CanMoveView())
        {
            const FVector2D Pan(-PanDelta.X*Scale,PanDelta.Y*Scale);
            if (!Host->AdjustView(Binding,OrbitDelta*(3.1/Width),Pan,ZoomSteps,Aim,ResetView))
                Say(TEXT("View obstructed. Try another angle or press Home."));
            SelectedWire=0;
            WireCycle=0;
            Hover={};
            Ready=false;
        }
        ClearMotion();
    }
    const uint64 AttachedFrame=GFrameCounter;
    static constexpr int Buttons=8;
    static constexpr double ToolWidth=110.;
    float Unit=1.f;
    void Activation(bool Active) { if (!Active) Lost=true; }
    bool Current() const
    {
        auto* HUD=Owner.Get();
        auto* PC=HUD ? HUD->GetOwningPlayerController() : nullptr;
        return !Lost && PC && Walker.IsValid() && Walker.Get()==PC->GetPawn() && PC->GetHUD()==HUD &&
            FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive() &&
            HasAnyUserFocus().IsSet() && (!Pad || !HadPad || FSlateApplication::Get().IsGamepadAttached()) &&
            Host.IsValid() && Host->Active(*PC) && Binding && Host->Read().Seen.Binding==Binding;
    }
    void ResetTools()
    {
        SectionPanel.Close();
        EndMeter();
        if (Host.IsValid())
        {
            Hand.Cancel(*Host.Get());
            Leads.Cancel(*Host.Get());
            Rims.Cancel(*Host.Get());
            if ((Mode==Tool::Part || Mode==Tool::Lead || Mode==Tool::Rim) && Pressed.Binding==Binding)
                Host->ClearRejected(Pressed);
        }
        ViewButton=EKeys::Invalid;
        ClearMotion();
        PlacementFailure.Reset();
        DetachPath=DetachWheel=0;
        PickedRims=0;
        Tray.Cancel();
        WireCycle=0;
        SelectedWire=0;
        Pull.Cancel();
        GripPoint.reset();
        DropRay.reset();
        DropPost=0;
        DropPin=-1;
        LooseLead=DropFree=false;
        Mode=Tool::Inspect;
        Shown={};
        Down={};
        HeldKey=EKeys::Invalid;
        Ready=false;
        Until=0.;
    }
    void Say(const FString& Line)
    {
        Note=Line;
        Until=FPlatformTime::Seconds()+2.8;
    }
    void Report(Bench::Reply Answer)
    {
        if (Answer.Status==Bench::Result::Committed) ResetTools();
        Say(UTF8_TO_TCHAR(Answer.Detail));
    }
    // Match Train::Build's default input. Hitting a second shaft or
    // another crank must never start the primary drive.
    static Bench::Id DriveHandle(const Bench::Snapshot& View)
    {
        for (int I=0;I<View.Installed.Count;++I)
            if (View.Installed.Parts[I].Type==Jig::Kind::Crank) return View.Installed.Parts[I].Id;
        return 0;
    }
    bool IdleTool() const
    {
        return Mode==Tool::Inspect || (Mode==Tool::Lead && !Leads.Started());
    }
    // The rail, Enter and X use the exact preview or installed route.
    Target FitTarget() const
    {
        if (Mode==Tool::Rim && DetachPath) return {Action::Unbelt,DetachPath};
        return {Action::Confirm,0,-1,Shown};
    }
    Target AtPointer() const
    {
        if (Pointer.Y<48*Unit)
        {
            const int Button=FMath::FloorToInt((Pointer.X-Extent.X*.5)/(ToolWidth*Unit)+Buttons*.5);
            if (Button>=0 && Button<Buttons)
            {
                const auto Choice=Action(int(Action::Starter)+Button);
                if (Choice==Action::Confirm && IdleTool())
#if WII_HAS_REFIT
                    return {Action::RefitReel};
#else
                    return {Action::Lift,0,Tray.Selection()};
#endif
                // A brake press must not become a restart if the flywheel
                // stops between press and release.
                if (Choice==Action::Crank) return {Choice,0,int(Host->Read().Turning)};
                if (Choice==Action::Confirm) return FitTarget();
                return {Choice};
            }
            return {};
        }
        if (Mode==Tool::Inspect && Pointer.Y>=51*Unit && Pointer.Y<77*Unit &&
            FMath::Abs(Pointer.X-Extent.X*.5-390.*Unit)<60.*Unit)
            return {Action::Guide,0,int(Guiding)};
        if (Mode==Tool::Inspect && Pointer.Y>=51*Unit && Pointer.Y<77*Unit &&
            FMath::Abs(Pointer.X-Extent.X*.5+390.*Unit)<60.*Unit) return {Action::CableSection};
        if (Mode==Tool::Inspect && Pointer.Y>=51*Unit && Pointer.Y<77*Unit &&
            FMath::Abs(Pointer.X-Extent.X*.5-GroundX*Unit)<60.*Unit) return {Action::GroundRig};
        if (Pointer.Y<80*Unit) return {};
        if (Mode==Tool::Inspect)
        {
            const int Index=Bar.Hit(Pointer.X,Pointer.Y);
            if (Index>=0 && Jig::PartsTray::Available(Host->Read())) return {Action::Lift,0,Index};
            if (Bar.Cell && Pointer.Y>=Bar.Top) return {};
        }
        else if ((Mode==Tool::Rim || Mode==Tool::Part) && Pointer.Y>Extent.Y-98*Unit) return {};
        if (Mode==Tool::Part || (Mode==Tool::Lead && Leads.Paired()))
            return {Action::Confirm,0,-1,Shown};
        auto Ray=Jig::AimAt(*Owner.Get(),Host->Frame(),Pointer);
        if (!Ray) return {};
        int Pin=-1;
        const auto Id=Host->Hit(Ray->Eye,Ray->Direction,Pin);
        if (!Id && (Mode==Tool::Inspect || Mode==Tool::Remove) && Host->Read().Installed.Wires)
        {
            int Hits=0;
            const auto Cable=Host->LeadHit(Ray->Eye,Ray->Direction,WireCycle,&Hits);
            if (Cable && Hits>0)
                return {Mode==Tool::Remove ? Action::CutWire : Action::TraceWire,Cable,Hits};
        }
        if (Mode==Tool::Remove) return {Action::Dismantle,Id};
        if (Mode==Tool::Lead && Pin<0 && (!Id || Id!=DriveHandle(Host->Read())))
        {
            // Use the same visible targets painted this frame. Exact hits
            // win. Otherwise accept the nearest exposed post in the halo.
            double Best=FMath::Square(10.*Unit);
            Target NearPost;
            for (const auto& Mark:Marks)
            {
                if (Id && Id!=Mark.Item) continue;
                const double D=(Pointer-Mark.Pixel).SizeSquared();
                if (D<Best) {Best=D; NearPost={Action::Pick,Mark.Item,Mark.Pin};}
            }
            if (NearPost.Item) return NearPost;
        }
        if ((Mode==Tool::Inspect || (Mode==Tool::Lead && !Leads.Started())) &&
            Id && Id==DriveHandle(Host->Read()))
            return {Action::Crank,Id,int(Host->Read().Turning)};
        if (Mode==Tool::Rim)
        {
            // Only extend an exposed rim into empty space. A click away
            // from a target must never confirm a belt or remove one.
            if (Id) return {Action::Pick,Id};
            double Best=FMath::Square(13.*Unit);
            Bench::Id Nearby=0;
            for (const auto& Mark:Marks)
            {
                const auto D=(Pointer-Mark.Pixel).SizeSquared();
                if (D<Best) { Best=D; Nearby=Mark.Item; }
            }
            if (Nearby && Host->Visible(Nearby)) return {Action::Pick,Nearby};
            return {};
        }
        return {Action::Pick,Id,Pin};
    }
    Target Resolve(FKey Key,const FModifierKeysState* Modifiers=nullptr) const
    {
        if (Key==EKeys::LeftMouseButton || Key==EKeys::Gamepad_FaceButton_Bottom)
        {
            auto Hit=AtPointer();
            if (Hit.Op==Action::Confirm) Hit.Shown=Shown;
            return Hit;
        }
        if (OnWire(Hover.Op) && (Key==EKeys::Tab || Key==EKeys::Delete ||
            Key==EKeys::LeftBracket || Key==EKeys::RightBracket ||
            Key==EKeys::Gamepad_LeftShoulder || Key==EKeys::Gamepad_RightShoulder ||
            Key==EKeys::Gamepad_FaceButton_Top))
        {
            auto Hit=AtPointer();
            if (Hit!=Hover) return {};
            if (Key==EKeys::Delete) Hit.Op=Action::CutWire;
            else if (Key==EKeys::Tab || Key==EKeys::Gamepad_FaceButton_Top) Hit.Op=Action::NextWire;
            else if (Mode==Tool::Remove) return {};
            else
            {
                const bool Bracket=Key==EKeys::LeftBracket || Key==EKeys::RightBracket;
                const bool Less=Key==EKeys::LeftBracket || Key==EKeys::Gamepad_LeftShoulder;
                if (Bracket && Modifiers && Modifiers->IsShiftDown())
                {
                    if (Mode!=Tool::Inspect || Modifiers->IsAltDown() ||
                        Modifiers->IsControlDown() || Modifiers->IsCommandDown()) return {};
                    Hit.Op=Less ? Action::Thinner : Action::Thicker;
                }
                else Hit.Op=Less ? Action::Shorten : Action::Lengthen;
            }
            return Hit;
        }
        if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Left)
            return Mode==Tool::Inspect ? Target{Action::Lift,0,Tray.Selection()} : FitTarget();
        if (Mode==Tool::Rim && (Key==EKeys::BackSpace || Key==EKeys::Gamepad_FaceButton_Top))
            return {Action::UndoRim};
#if WII_HAS_REFIT
        if (IdleTool() && Key==EKeys::F) return {Action::RefitReel};
#endif
        if (Key==EKeys::S) return {Action::Starter};
        if (Key==EKeys::W) return {Action::Lead};
        if (Key==EKeys::R) return {Action::Rim};
        if (Key==EKeys::U) return {Action::Undo};
        if (Key==EKeys::Gamepad_RightThumbstick)
        {
            // The right stick also aims. A click during pointer motion,
            // another tool, or a stale edit must never accept history.
            const auto State=Modifiers ? *Modifiers : FSlateApplication::Get().GetModifierKeys();
            if (Mode!=Tool::Inspect || Measuring || Pull.Held() || ViewPending() || ViewButton.IsValid() ||
                !HasMouseCapture() || Stick.SizeSquared()>.09 || State.IsShiftDown() || State.IsAltDown() ||
                State.IsControlDown() || State.IsCommandDown()) return {};
            const auto& Live=Host->Read();
            if (Live.Seen!=Painted || Live.Write.Status!=Bench::Result::Available ||
                Host->CanRedo(Live.Seen).Status!=Bench::Result::Available) return {};
            return {Action::Redo};
        }
        const auto Mods=Modifiers ? *Modifiers : FSlateApplication::Get().GetModifierKeys();
        if (Mods.IsControlDown() && (Key==EKeys::Z || Key==EKeys::Y))
            return {Key==EKeys::Y || Mods.IsShiftDown() ? Action::Redo : Action::Undo};
        if (IdleTool() && (Key==EKeys::Gamepad_FaceButton_Top || Key==EKeys::V))
        {
            const auto Hit=AtPointer();
            if ((Hit.Op==Action::Pick || Hit.Op==Action::Crank) && Hit.Item)
                return {Action::Grab,Hit.Item};
        }
        if (Key==EKeys::C) return {Action::Crank,0,int(Host->Read().Turning)};
        if (Key==EKeys::Delete)
        {
            if (Mode==Tool::Rim) return DetachPath ? FitTarget() : Target{Action::UndoRim};
            const auto Aim=AtPointer();
            if (OnWire(Aim.Op) || (Aim.Item && Aim!=Hover)) return {};
            if (Mode==Tool::Lead && !Leads.Started() && Aim.Item)
            {
                // Magnetic post assistance is for wiring only. Require a
                // direct, independently verified body hit for deletion.
                const auto Ray=Jig::AimAt(*Owner.Get(),Host->Frame(),Pointer);
                int Pin=-1;
                if (Ray && Host->Hit(Ray->Eye,Ray->Direction,Pin)==Aim.Item)
                    return {Action::Dismantle,Aim.Item};
            }
            if ((Mode==Tool::Inspect || Mode==Tool::Remove) && Aim.Item &&
                (Aim.Op==Action::Pick || Aim.Op==Action::Crank || Aim.Op==Action::Dismantle))
                return {Action::Dismantle,Aim.Item};
            return {Action::Remove};
        }
        if (Mode==Tool::Part && Key==EKeys::M) return {Action::Snap};
        if (Mode==Tool::Part && Key==EKeys::G) return {Action::Grid};
        if (Key==EKeys::Tab || Key==EKeys::Gamepad_FaceButton_Top) return {Action::Adjust};
        if (Key==EKeys::Gamepad_LeftShoulder || Key==EKeys::Q)
            return {Mode==Tool::Inspect ? Action::Back : Action::Reverse};
        if (Key==EKeys::Gamepad_RightShoulder || Key==EKeys::E)
            return {Mode==Tool::Inspect ? Action::Next : Action::Rotate};
        return {};
    }
    bool Fresh(Bench::Stamp A,Bench::Stamp B) const
    {
        return A.Binding==B.Binding && A.Installation==B.Installation &&
            A.Revision==B.Revision && A.Geometry==B.Geometry;
    }
    // Keep the existing high precision Slate capture. Arm only visible,
    // pressed subjects. A crossed threshold can never fall back to a click.
    void BeginPull(Target Hit)
    {
        if (!IdleTool() || !HasMouseCapture()) return;
        if (Hit.Op!=Action::Lift && !((Hit.Op==Action::Pick || Hit.Op==Action::Crank) && Hit.Item)) return;
        Pull.Begin(Extent.X,Extent.Y);
        const auto Ray=Jig::AimAt(*Owner.Get(),Host->Frame(),Pointer);
        if (Ray && Hit.Item && !(Hit.Op==Action::Pick && Hit.Index>=0))
            GripPoint=Jig::Grip::Take(Host->Read(),Hit.Item,*Ray);
    }
    void UpdatePull()
    {
        if (!Pull.Held() || Pull.Released()) return;
        const auto D=Pointer-PressPoint;
        Pull.Motion(D.X,D.Y);
        if (!Pull.StartMove()) return;
        if (!Current() || !HasMouseCapture() || !Jig::InView(*Owner.Get()) ||
            Host->Read().Seen!=Pressed || Host->Read().Write.Status!=Bench::Result::Available)
        { ResetTools(); Say(TEXT("Stop the drive before moving parts")); return; }
        auto& H=*Host.Get();
        const auto& S=H.Read();
        Until=0.;
        if (Down.Op==Action::Pick && Down.Index>=0)
        {
            const auto Answer=Leads.Pick(S,H,Down.Item,Down.Index);
            if (Answer.Status!=Bench::Result::Available)
            { ResetTools(); Report(Answer); return; }
            Mode=Tool::Lead;
        }
        else
        {
            const bool Lifted=Down.Op==Action::Lift ? LiftStock(S,H) :
                GripPoint && Hand.Take(S,H,*GripPoint);
            if (!Lifted) { ResetTools(); Say(TEXT("Choose an available part")); return; }
            Mode=Tool::Part;
            Axis=Jig::FirstAxis(Hand.Settings().Raw.Type);
        }
        Shown={};
    }
    void FinishPull(Bench::Token Displayed)
    {
        auto& H=*Host.Get();
        const auto& S=H.Read();
        // Only the proposal actually painted under the captured release
        // can commit. A stale token, missing ghost or rejected end cancels.
        const auto Key=Shown;
        const bool Wire=Mode==Tool::Lead;
        const auto Moving=Hand.Moving();
        if (!Key.Sequence || Key.Seen!=Pressed || S.Seen!=Pressed ||
            (Wire && (!DropPost || DropPin<0 || !Leads.EndsAt(DropPost,DropPin))) ||
            (Moving && !H.Visible(Moving)) || (!Wire && Mode!=Tool::Part))
        {
            const FString Problem=PlacementFailure.IsEmpty() ? FString(TEXT("Placement cancelled")) : PlacementFailure;
            ResetTools();
            Say(Wire ? FString(TEXT("No connection made")) : Problem);
            return;
        }
        // A final input sample can change the snap or endpoint before
        // the paint pass catches up. Let the player see and confirm it.
        if (Key!=Displayed)
        {
            Pull.Cancel();
            GripPoint.reset();
            DropRay.reset();
            Down={};
            LooseLead=Wire;
            Say(Wire ? TEXT("Endpoint changed. Click to connect or Esc to cancel.") :
                TEXT("Preview changed. Click to place or Esc to cancel."));
            return;
        }
        const auto Answer=Wire ? Leads.Confirm(S,H,Key) : Hand.Confirm(S,H,Key);
        if (Answer.Status!=Bench::Result::Committed && Answer.Status!=Bench::Result::Pending)
            H.Cancel(Key);
        ResetTools();
        Report(Answer);
    }
    // Read only the currently pointed-at conductor. The host supplies
    // the moving curve and signed measurements, in A-to-B order.
    bool DrawConductor(AWayfinderHUD& HUD,UCanvas& Surface,const FFieldInk& Ink,
        const FTransform& Frame,const Bench::Snapshot& S,FString& Help) const
    {
        const auto Cable=Host->TraceLead(S.Seen,Hover.Item);
        if (Cable.State.Status!=Bench::Result::Available || Cable.Item!=Hover.Item) return false;
        const auto& W=Cable.Connection;
        const int IA=S.Installed.Index(W.A),IB=S.Installed.Index(W.B);
        if (IA<0 || IB<0 || W.Id!=Hover.Item || Hover.Index<1) return false;
        auto* PC=HUD.GetOwningPlayerController();
        const bool Cut=Hover.Op==Action::CutWire;
        const auto Tint=Cut ? FLinearColor(1.f,.34f,.16f) : Ink.Brass;
        FVector2D Last=FVector2D::ZeroVector;
        for (int I=0;I<int(Cable.PointsCm.size());++I)
        {
            const auto P=Cable.PointsCm[I];
            FVector2D Here;
            if (!PC->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(P.X,P.Y,P.Z)),Here,true))
                return false;
            if (I)
            {
                HUD.DrawLine(Last.X,Last.Y,Here.X,Here.Y,Ink.Deep,5*Unit);
                HUD.DrawLine(Last.X,Last.Y,Here.X,Here.Y,Tint,2*Unit);
            }
            if (!I || I+1==int(Cable.PointsCm.size()))
            {
                Jig::Stud(HUD,Here.X,Here.Y,6*Unit,Tint);
                const double X=Here.X+(I ? 15. : -15.)*Unit;
                HUD.DrawRect(Ink.Deep,X-9*Unit,Here.Y-11*Unit,18*Unit,22*Unit);
                FCanvasTextItem Badge(FVector2D(X,Here.Y),FText::FromString(I ? TEXT("B") : TEXT("A")),
                    GEngine->GetMediumFont(),Ink.Ivory);
                Badge.bCentreX=Badge.bCentreY=true;
                Surface.DrawItem(Badge);
            }
            Last=Here;
        }
        const FString From=UTF8_TO_TCHAR(Jig::Name(S.Installed.Parts[IA].Type));
        const FString To=UTF8_TO_TCHAR(Jig::Name(S.Installed.Parts[IB].Type));
        FString Ends=FString::Printf(TEXT("A  %s %s     to     B  %s %s       %.1f cm     Slack %.1f cm"),
            *From,W.From ? TEXT("-") : TEXT("+"),*To,W.To ? TEXT("-") : TEXT("+"),Cable.CutCm,Cable.SlackCm);
        if (Hover.Index>1)
            Ends+=FString::Printf(TEXT("     %d / %d"),1+WireCycle%Hover.Index,Hover.Index);
        const auto Number=[](const std::optional<double>& Value)
        {
            return Value && FMath::IsFinite(*Value) ? FString::Printf(TEXT("%.3f"),*Value) : FString(TEXT("--"));
        };
        const auto Heat=Cable.LossW && FMath::IsFinite(*Cable.LossW) && *Cable.LossW>=0. ?
            (*Cable.LossW<1. ? FString::Printf(TEXT("%.2f mW"),*Cable.LossW*1000.) :
                FString::Printf(TEXT("%.3f W"),*Cable.LossW)) : FString(TEXT("--"));
        const auto Meter=FString::Printf(TEXT("A to B    %s A      Drop %s V      Loss %s      %.4f ohm"),
            *Number(Cable.Amps),*Number(Cable.DropV),*Heat,Cable.Ohms);
        FString Stock=FString::Printf(TEXT("Copper   %.2f mm²       Jacket   %.1f mm outside"),
            Cable.AreaMM2,Cable.DiameterMM);
        if (!Cut && !Pad && S.Write.Status==Bench::Result::Available)
            Stock+=TEXT("       Shift + [ / ]   Thinner / thicker");
        const double Mid=Extent.X*.5;
        const double Edge=Bar.Cell ? Bar.Top : Extent.Y;
        const double Top=Pointer.Y<.5*Edge ? Edge-85*Unit : 84*Unit;
        Jig::Inlay(HUD,Ink,Mid,Top,353*Unit,74*Unit,Unit);
        auto Line=[&](const FString& Text,double Row,FLinearColor Colour)
        {
            float X=0.f,Y=0.f;
            HUD.GetTextSize(Text,X,Y,GEngine->GetMediumFont(),1.f);
            const float Scale=FMath::Min3(1.25f,680.f*Unit/FMath::Max(1.f,X),21.f*Unit/FMath::Max(1.f,Y));
            FCanvasTextItem TextItem(FVector2D(Mid,Top+Row*Unit),FText::FromString(Text),GEngine->GetMediumFont(),Colour);
            TextItem.bCentreX=TextItem.bCentreY=true;
            TextItem.Scale=FVector2D(Scale,Scale);
            Surface.DrawItem(TextItem);
        };
        Line(Ends,14.,Tint);
        Line(Stock,37.,Ink.Ivory);
        Line(Meter,60.,Ink.Mist);
        if (S.Write.Status!=Bench::Result::Available) Help=Jig::BatterySupplying(S) ?
            TEXT("Open the load switch before editing this wire") : TEXT("Brake before editing this wire");
        else if (Cut) Help=Pad ? TEXT("A   Remove this wire") : TEXT("Click to remove this wire");
        else Help=Pad ? TEXT("LB / RB   Slack - / + 5 cm      Remove tool   Cut wire") :
            TEXT("[ / ]   Slack - / + 5 cm      Del   Remove wire");
        if (Hover.Index>1) Help+=Pad ? TEXT("     Y   Next wire") : TEXT("     Tab   Next wire");
        return true;
    }
    bool LiftStock(const Bench::Snapshot& View,UWindwardWorkshop& Station)
    {
        const int Slot=Tray.Selection();
        if (Slot<0 || Slot>=Jig::TrayLayout::Count) return false;
        const auto Blank=Jig::WinchBlank(View,Guiding,Bench::Catalog[Slot]);
        if (!Hand.Lift(View,Station,Tray,Blank)) return false;
        // Once a new blank is in hand the previous fit is no longer the
        // active instruction. Keep failures until a new lift succeeds.
        Until=0.;
        return true;
    }
    void WheelAdjust(int Step,bool Depth,bool Fine)
    {
        auto& H=*Host.Get();
        const auto Which=Depth ? Jig::Adjustment::Depth : Axis;
        const auto R=Hand.Adjust(H.Read(),H,Which,Step,Fine);
        Shown={};
        if (R.Status==Bench::Result::Rejected) Say(UTF8_TO_TCHAR(R.Detail));
    }
    void Press(FKey Key,const FModifierKeysState* Modifiers=nullptr)
    {
        if (HeldKey.IsValid() && Down.Op==Action::Leave) return;
        if (SectionPanel.Active())
        {
            if (Key==EKeys::F10 || Key==EKeys::Gamepad_Special_Right) SectionPanel.Close();
            else
            {
                if (Current() && HasMouseCapture() && Jig::InView(*Owner.Get())) SectionPanel.Press(Key,Pointer);
                else ResetTools();
                return;
            }
        }
#if WII_HAS_REFIT
        if (RefitPanel.Active())
        {
            if (Key==EKeys::F10 || Key==EKeys::Gamepad_Special_Right) RefitPanel.Close();
            else
            {
                if (Current() && Jig::InView(*Owner.Get())) RefitPanel.Press(Key,Pointer);
                return;
            }
        }
#endif
        if (MeterPress(Key)) return;
        if (Key==EKeys::F10 || Key==EKeys::Gamepad_Special_Right ||
            Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right || Key==EKeys::RightMouseButton)
        {
            const bool Quit=Key==EKeys::F10 || Key==EKeys::Gamepad_Special_Right || (Mode==Tool::Inspect && !Pull.Held());
            ResetTools();
            HeldKey=Key;
            Down={Quit ? Action::Leave : Action::Cancel};
            return;
        }
        if (Pull.Dragging() && Mode==Tool::Part && !Pull.Released() &&
            (Key==EKeys::M || Key==EKeys::G || Key==EKeys::Tab))
        {
            if (Current() && HasMouseCapture() && Jig::InView(*Owner.Get()))
            {
                Shown={};
                Execute(Resolve(Key));
            }
            return;
        }
        if (Pull.Held()) return;
        if (!Current() || !Ready || HeldKey.IsValid() || Pointer!=LastPointer ||
            !Fresh(Painted,Host->Read().Seen) || !Jig::InView(*Owner.Get())) return;
        if (Key==EKeys::LeftMouseButton && !HasMouseCapture()) return;
        if (SelectedWire && !OnWire(Hover.Op) &&
            (Key==EKeys::Delete || Key==EKeys::V || Key==EKeys::Gamepad_FaceButton_Top)) return;
        const Target Hit=Resolve(Key,Modifiers);
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview")))
            UE_LOG(LogTemp,Display,TEXT("BENCH_PRESS action=%d target=%llu handle=%llu hover=%d"),
                int(Hit.Op),uint64(Hit.Item),uint64(DriveHandle(Host->Read())),int(Hit==Hover));
#endif
        if (Hit.Op==Action::None || ((Key==EKeys::LeftMouseButton || Key==EKeys::Gamepad_FaceButton_Bottom)
            && Hit!=Hover)) return;
        HeldKey=Key;
        Pressed=Painted;
        PressPoint=Pointer;
        Down=Hit;
        if (Key==EKeys::LeftMouseButton) BeginPull(Hit);
        if (Hit.Op==Action::Lift)
        {
            Tray.Select(Hit.Index);
            Tray.Press(Host->Read());
        }
    }
    bool SameTarget(FKey Key) const
    {
        if (Key==EKeys::Gamepad_RightThumbstick)
            return Down.Op==Action::Redo && Pointer==PressPoint && Host->Read().Seen==Pressed &&
                Resolve(Key)==Down;
        if (OnWire(Down.Op) && (Pointer!=PressPoint || Hover.Item!=Down.Item ||
            !OnWire(Hover.Op) || Hover.Index!=Down.Index)) return false;
        // Key-down fixes gauge versus slack. Shift can come up first.
        // Re-pick the original lead without resolving a different command.
        if ((Key==EKeys::LeftBracket || Key==EKeys::RightBracket) &&
            (GaugeEdit(Down.Op) || Down.Op==Action::Shorten || Down.Op==Action::Lengthen))
            return Mode==Tool::Inspect && Hover.Op==Action::TraceWire && AtPointer()==Hover;
        if ((Key==EKeys::Z || Key==EKeys::Y) &&
            (Down.Op==Action::Undo || Down.Op==Action::Redo)) return true;
        if (Mode==Tool::Part && Down.Op==Action::Confirm &&
            Hand.Unguided()!=FSlateApplication::Get().GetModifierKeys().IsControlDown()) return false;
        if (LooseLead && Down.Op==Action::Confirm)
        {
            const auto Ray=Jig::AimAt(*Owner.Get(),Host->Frame(),Pointer);
            if (!Ray || Pointer.Y<80*Unit) return false;
            int Pin=-1;
            const auto Id=Host->Hit(Ray->Eye,Ray->Direction,Pin);
            if (!Leads.EndsAt(Id,Pin)) return false;
        }
        // A rotating handle moves out from under the pointer during a
        // normal click. Keep the original brake target only while the
        // same visible drive is still turning under an unmoved pointer.
        if (Down.Op==Action::Crank && Down.Item && Down.Index==1)
            return Pointer==PressPoint && Mode==Tool::Inspect && Host->Read().Turning &&
                DriveHandle(Host->Read())==Down.Item && Host->Visible(Down.Item);
        return Resolve(Key)==Down;
    }
    void Release(FKey Key)
    {
        if (SectionPanel.Active())
        {
            if (Current() && HasMouseCapture() && Jig::InView(*Owner.Get()) &&
                Fresh(Painted,Host->Read().Seen) && Host->Read().Write.Status==Bench::Result::Available)
                SectionPanel.Release(Key,Pointer,Host->Read().Seen.Binding,
                    [this](bool Bundle,const Section::Recipe& Recipe,Section::Grade Grade){
                        auto* PC=Owner->GetOwningPlayerController();
                        if (!PC || Host->Read().Turning) return false;
                        const bool Accepted=Bundle ? FFieldDevices::PrepareCable(*PC,Recipe) :
                            FFieldDevices::PrepareWire(*PC,Grade);
                        // Use the ordinary Workshop leave path on the next HUD paint.
                        if (Accepted) Lost=true;
                        return Accepted;
                    });
            else SectionPanel.Close();
            if (!SectionPanel.Active()) ResetTools();
            return;
        }
        if (Measuring) { MeterRelease(Key); return; }
#if WII_HAS_REFIT
        if (RefitPanel.Active())
        {
            if (Current() && Jig::InView(*Owner.Get())) RefitPanel.Release(Key,Pointer);
            else RefitPanel.Close();
            if (!RefitPanel.Active()) ResetTools();
            return;
        }
#endif
        if (Key!=HeldKey) return;
        if (Key==EKeys::LeftMouseButton && !HasMouseCapture()) {ResetTools();return;}
        if (Pull.Dragging())
        {
            if (Pull.Released()) return;
            if (!Current() || !HasMouseCapture() || !Jig::InView(*Owner.Get()) ||
                Host->Read().Seen!=Pressed || !Pull.Drop())
            { ResetTools(); return; }
            // Latch the final pointer sample even when move and up share
            // an input pass. Draw validates that exact frozen drop once.
            DropRay=Jig::AimAt(*Owner.Get(),Host->Frame(),Pointer);
            if (DropRay && Mode==Tool::Lead)
                DropPost=Host->Hit(DropRay->Eye,DropRay->Direction,DropPin);
            DropAt=FPlatformTime::Seconds();
            DropFree=FSlateApplication::Get().GetModifierKeys().IsControlDown();
            HeldKey=EKeys::Invalid;
            return;
        }
        Pull.Cancel();
        GripPoint.reset();
        HeldKey=EKeys::Invalid;
        if (Down.Op==Action::Leave) { Lost=true; return; }
        if (Down.Op==Action::Cancel) return;
        if (!Current() || !Ready || !Jig::InView(*Owner.Get()) || !Fresh(Pressed,Host->Read().Seen) ||
            (Pointer!=LastPointer && (Key!=EKeys::LeftMouseButton || Down.Op==Action::Confirm)) || !SameTarget(Key))
        { Tray.Cancel(); Say(TEXT("Selection changed. Try again.")); return; }
        const auto Choice=Down;
        Down={};
        Ready=false;
        Execute(Choice);
    }
    static int LeadCount(const Bench::Snapshot& View,Bench::Id Id)
    {
        int Count=0;
        for (int I=0;I<View.Installed.Wires;++I)
        {
            const auto& W=View.Installed.Cables[I];
            Count+=int(W.A==Id || W.B==Id);
        }
        return Count;
    }
    // Use a visible point on the actual rim. The hub can be behind
    // a crank or generator. Both the cue and the editor route use this.
    bool RimPoint(const Jig::Part& Part,const FTransform& Frame,Jig::Vec Eye,FVector2D& Pixel) const
    {
        for (const auto Offset:{Part.Up(),Part.Side(),Part.Up()*-1.,Part.Side()*-1.})
        {
            const auto Point=Part.Pos+Offset*(.94*Part.Radius);
            int Pin=-1;
            const auto Direction=Point-Eye;
            const double Length=Direction.Norm();
            if (!(Length>0.) || Host->Hit(Eye,Direction*(1./Length),Pin)!=Part.Id) continue;
            const auto World=Frame.TransformPosition(FVector(Point.X,Point.Y,Point.Z));
            if (Owner->GetOwningPlayerController()->ProjectWorldLocationToScreen(World,Pixel,true) &&
                Pixel.X>14*Unit && Pixel.X<Extent.X-14*Unit && Pixel.Y>94*Unit && Pixel.Y<Extent.Y-112*Unit)
                return true;
        }
        return false;
    }
    static FString Attachments(const Bench::Snapshot& View,Bench::Id Id)
    {
        FString Result;
        const int Count=LeadCount(View,Id);
        if (Count) Result=FString::Printf(TEXT(" + %d %s"),Count,Count==1 ? TEXT("wire") : TEXT("wires"));
        const int I=View.Installed.Index(Id);
        if (I>=0 && Bench::LoopOn(View.Installed,Id))
            Result+=View.Installed.Parts[I].Type==Jig::Kind::Pulley ? TEXT(" + belt") : TEXT(" + chain");
        return Result;
    }
    bool DetachCurrent(const Bench::Snapshot& S) const
    {
        return Mode==Tool::Rim && DetachPath && DetachSeen==S.Seen &&
            S.Write.Status==Bench::Result::Available && Bench::LoopOn(S.Installed,DetachWheel)==DetachPath &&
            Host->Visible(DetachWheel);
    }
    void RouteReply(Bench::Reply Answer)
    {
        Shown={};
        if (Answer.Status==Bench::Result::Available || Answer.Status==Bench::Result::Preview) Until=0.;
        else Report(Answer);
    }
    void Execute(Target Choice)
    {
        auto& H=*Host.Get();
        const auto& S=H.Read();
        const auto Seen=S.Seen;
        const auto Id=Choice.Item;
        auto Run=[this](Bench::Reply Gate,auto Send){
            Report(Gate.Status==Bench::Result::Available ? Send() : Gate);
        };
        switch (Choice.Op)
        {
#if WII_HAS_REFIT
        case Action::RefitReel:
        {
            if (!IdleTool() || S.Turning || S.Write.Status!=Bench::Result::Available)
            { Say(TEXT("Brake and let the bench come to rest before refitting.")); return; }
            ResetTools();
            FString Reason;
            if (!H.AdjustView(Binding,{0.,0.},{0.,0.},0.,{},true))
            { Say(TEXT("Clear the front view before refitting.")); return; }
            if (!RefitPanel.Begin(*Owner->GetOwningPlayerController(),Binding,Reason))
                Say(Reason.IsEmpty() ? FString(TEXT("Reel refit unavailable")) : Reason);
            return;
        }
#endif
        case Action::GroundRig:
            if (Mode!=Tool::Inspect || S.Turning || S.Write.Status!=Bench::Result::Available)
            { Say(TEXT("Stop the drive before placing a ground rig.")); return; }
            GroundRequested=true;
            return;
        case Action::CableSection:
            if (Mode!=Tool::Inspect || S.Turning || S.Write.Status!=Bench::Result::Available)
            { Say(TEXT("Stop the drive before designing cable.")); return; }
            ResetTools();
            SectionPanel.Open(Binding);
            return;
        case Action::Guide:
            if (Mode==Tool::Inspect && Choice.Index==int(Guiding)) Guiding=!Guiding;
            return;
        case Action::Starter: case Action::Undo: case Action::Redo: case Action::Crank:
            if (Mode==Tool::Remove || (Mode==Tool::Lead && !Leads.Started())) ResetTools();
            if (Mode!=Tool::Inspect)
            {
                Say(Pad ? TEXT("Press B to put the tool away first") : TEXT("Press Esc to put the tool away first"));
                return;
            }
            if (Choice.Op==Action::Starter) Run(H.CanStarter(Seen),[&]{return H.Starter(Seen);});
            else if (Choice.Op==Action::Crank) Run(H.CanCrank(Seen),[&]{return H.Crank(Seen);});
            else if (Choice.Op==Action::Redo) Run(H.CanRedo(Seen),[&]{return H.Redo(Seen);});
            else Run(H.CanUndo(Seen),[&]{return H.Undo(Seen);});
            return;
        case Action::Lead: case Action::Rim: case Action::Remove:
            ResetTools();
            if (S.Write.Status!=Bench::Result::Available) { Report(S.Write); return; }
            Mode=Choice.Op==Action::Lead ? Tool::Lead : Choice.Op==Action::Rim ? Tool::Rim : Tool::Remove;
            return;
        case Action::TraceWire: case Action::NextWire: case Action::CutWire:
        case Action::Thinner: case Action::Thicker:
        case Action::Shorten: case Action::Lengthen:
        {
            if (!Id || Choice.Index<1 || (Mode!=Tool::Inspect && Mode!=Tool::Remove)) return;
            const auto Cable=H.TraceLead(Seen,Id);
            if (Cable.State.Status!=Bench::Result::Available || Cable.Item!=Id)
            { Report(Cable.State); return; }
            if (Choice.Op==Action::TraceWire || Choice.Op==Action::NextWire)
            {
                WireCycle=(WireCycle+1)%Choice.Index;
                SelectedWire=0;
                Until=0.;
                return;
            }
            if (Seen!=Pressed || S.Write.Status!=Bench::Result::Available)
            {
                Say(Jig::BatterySupplying(S) ? TEXT("Open the load switch and select the wire again") :
                    TEXT("Stop the drive and select the wire again"));
                return;
            }
            if (GaugeEdit(Choice.Op))
            {
                if (Mode!=Tool::Inspect || Cable.Connection.Id!=Id || SelectedWire!=Id) return;
                const int Steps=Choice.Op==Action::Thinner ? -1 : 1;
                const auto Gate=H.CanGauge(Seen,Id,Steps);
                const auto Answer=Gate.Status==Bench::Result::Available ? H.Gauge(Seen,Id,Steps) : Gate;
                // Retain the overlap rank, even when clearance or a stock limit refuses the edit.
                Say(UTF8_TO_TCHAR(Answer.Detail));
                return;
            }
            if (Choice.Op==Action::CutWire)
                Run(H.CanRemove(Seen,Id),[&]{return H.Remove(Seen,Id);});
            else
            {
                const int Steps=Choice.Op==Action::Shorten ? -1 : 1;
                // A slack edit changes the moving curve, not the selection.
                // Do not reset the overlap rank via Report on success.
                const auto Gate=H.CanAdjustLead(Seen,Id,Steps);
                const auto Answer=Gate.Status==Bench::Result::Available ? H.AdjustLead(Seen,Id,Steps) : Gate;
                SelectedWire=Id;
                Say(UTF8_TO_TCHAR(Answer.Detail));
            }
            return;
        }
        case Action::Grab:
        {
            const auto Ray=Jig::AimAt(*Owner.Get(),H.Frame(),Pointer);
            if (Ray && IdleTool())
                if (auto Grab=Jig::Grip::Take(S,Id,*Ray); Grab && Hand.Take(S,H,*Grab))
                { Mode=Tool::Part; Axis=Jig::FirstAxis(Hand.Settings().Raw.Type); return; }
            Say(TEXT("Choose a stationary part to move"));
            return;
        }
        case Action::Lift:
            SelectedWire=0;
            WireCycle=0;
            if (LiftStock(S,H)) { Mode=Tool::Part; Axis=Jig::FirstAxis(Hand.Settings().Raw.Type); }
            else Say(TEXT("Choose available stock at rest"));
            return;
        case Action::Back: case Action::Next:
            Tray.Step(Choice.Op==Action::Back ? -1 : 1);
            return;
        case Action::Adjust:
            if (Mode==Tool::Part)
                Axis=Jig::Adjustment((int(Axis)+1)%(int(Jig::Adjustment::Target)+1));
            return;
        case Action::Rotate: case Action::Reverse:
        {
            const int Step=Choice.Op==Action::Rotate ? 1 : -1;
            if (Mode==Tool::Part)
            {
                const auto Mods=FSlateApplication::Get().GetModifierKeys();
                Report(Hand.Adjust(S,H,Mods.IsAltDown() ? Jig::Adjustment::Depth : Axis,Step,Mods.IsShiftDown()));
            }
            if (Mode==Tool::Rim && !DetachPath) RouteReply(Rims.Adjust(S,H,Step));
            return;
        }
        case Action::UndoRim:
            if (Mode!=Tool::Rim) return;
            if (DetachPath) { DetachWheel=DetachPath=0; Until=0.; }
            else if (PickedRims) RouteReply(Rims.Undo(S,H));
            return;
        case Action::Unbelt:
        {
            if (Id!=DetachPath || !DetachCurrent(S))
            { ResetTools(); Say(TEXT("Drive changed. Select the belt again.")); return; }
            const auto Gate=H.CanRemove(Seen,Id);
            if (Gate.Status!=Bench::Result::Available) { Report(Gate); return; }
            const auto Answer=H.Remove(Seen,Id);
            Report(Answer);
            if (Answer.Status==Bench::Result::Committed)
                Say(Pad ? TEXT("Drive disconnected     Select Undo to restore") : TEXT("Drive disconnected     U   Restore"));
            return;
        }
        case Action::Dismantle:
        {
            if (!Id) {Say(TEXT("Point at the part you want to remove"));return;}
            const auto Gate=H.CanRemove(Seen,Id);
            if (Gate.Status!=Bench::Result::Available) { Report(Gate); return; }
            const auto Attached=Attachments(S,Id);
            const auto Answer=H.Remove(Seen,Id);
            Report(Answer);
            if (Answer.Status==Bench::Result::Committed)
            {
                const FString Removed=TEXT("Removed part")+Attached;
                Say(Removed+(Pad ? TEXT("     Select Undo to restore") : TEXT("     U   Restore")));
            }
            return;
        }
        case Action::Snap: case Action::Grid:
            if (Mode==Tool::Part)
                Report(Hand.Adjust(S,H,Choice.Op==Action::Snap ? Jig::Adjustment::Magnet : Jig::Adjustment::Grid,1));
            return;
        case Action::Pick:
            if (Mode==Tool::Inspect && Id && Choice.Index>=0)
            {
                const auto Answer=Leads.Pick(S,H,Id,Choice.Index);
                if (Answer.Status!=Bench::Result::Available) {Report(Answer);return;}
                Mode=Tool::Lead;
                LooseLead=true;
                Until=0.;
                return;
            }
            if (Mode==Tool::Lead)
            {
                const auto Answer=Leads.Pick(S,H,Id,Choice.Index);
                if (Answer.Status==Bench::Result::Available || Answer.Status==Bench::Result::Preview) Until=0.;
                else Report(Answer);
            }
            else if (Mode==Tool::Rim)
            {
                const auto Path=Bench::LoopOn(S.Installed,Id);
                if (Path)
                {
                    if (PickedRims) { Say(TEXT("Already connected. Choose a free wheel.")); return; }
                    if (!H.Visible(Id)) return;
                    DetachWheel=Id;
                    DetachPath=Path;
                    DetachSeen=Seen;
                    Until=0.;
                    return;
                }
                if (DetachPath) { Say(Pad ? TEXT("Y   Clear selection") : TEXT("Backspace   Clear selection")); return; }
                RouteReply(Rims.Pick(S,H,Id));
            }
            else if (Id)
            {
                const int I=S.Installed.Index(Id);
                if (I>=0 && S.Installed.Parts[I].Type==Jig::Kind::Switch)
                    Run(H.CanSwitch(Seen,Id),[&]{return H.Switch(Seen,Id);});
                else Say(Jig::Readings(S,Id));
            }
            return;
        case Action::Confirm:
            if (Mode==Tool::Rim && !Choice.Shown.Sequence)
            {
                Say(PickedRims<2 ? TEXT("Pick two free pulleys or two sprockets") : TEXT("Check the path and tension below"));
                return;
            }
            if (!Choice.Shown.Sequence)
            {
                Say(Mode==Tool::Part && !PlacementFailure.IsEmpty() ? PlacementFailure :
                    FString(TEXT("Finish a valid preview first")));
                return;
            }
            {
                const bool Routing=Mode==Tool::Rim;
                const bool Wiring=Mode==Tool::Lead;
                const bool StayWiring=Wiring && !LooseLead;
                const auto Answer=Mode==Tool::Part ? Hand.Confirm(S,H,Choice.Shown) :
                    Wiring ? Leads.Confirm(S,H,Choice.Shown) : Rims.Confirm(S,H,Choice.Shown);
                // An outer visibility or access check may reject before the
                // station consumes its token. Cancel that exact proposal.
                if (Answer.Status!=Bench::Result::Committed && Answer.Status!=Bench::Result::Pending)
                {
                    H.Cancel(Choice.Shown);
                    ResetTools();
                }
                Report(Answer);
                if (Routing && Answer.Status==Bench::Result::Committed)
                    Say(Pad ? TEXT("Drive connected     Select Undo to restore") : TEXT("Drive connected     U   Undo"));
                if (StayWiring && Answer.Status==Bench::Result::Committed &&
                    H.Read().Installed.Wires<Ingenuity::Forge::MaxWires)
                {
                    Mode=Tool::Lead;
                    Until=0.;
                }
            }
            return;
        default: return;
        }
    }
public:
    bool TakeGroundRig()
    {
        if (!GroundRequested) return false;
        GroundRequested=false;
        return Current() && HasMouseCapture() && Mode==Tool::Inspect &&
            !Host->Read().Turning && Host->Read().Write.Status==Bench::Result::Available;
    }
#if WITH_EDITOR
    // Move the local reticle. The next real HUD draw must still validate the
    // preview and its target before Slate can accept a press and release.
    bool ReviewAim(const FString& Command)
    {
        using Ingenuity::Forge::Kind;
        if (!Current() || !HasKeyboardFocus() || !Ready) return false;
        if (Command==TEXT("BenchReadProbe") && Measuring)
        {
            const auto& S=Host->Read();
            const auto Value=Host->ReadProbes(S.Seen);
            const bool Live=Value.Status==Bench::ProbeStatus::Reading;
            if (Live!=Value.Volts.has_value() || Value.Status==Bench::ProbeStatus::Invalid) return false;
            UE_LOG(LogTemp,Display,TEXT("BENCH_PROBE red=%u.%d black=%u.%d live=%d volts=%s"),
                Value.Red.Owner,Value.Red.Pin,Value.Black.Owner,Value.Black.Pin,int(Live),
                Live ? *FString::Printf(TEXT("%.7f"),*Value.Volts) : TEXT("none"));
            return true;
        }
        if (Command==TEXT("BenchGroundRig"))
        {
            if (Mode!=Tool::Inspect || SectionPanel.Active() || Measuring || Pull.Held() ||
                HeldKey.IsValid() || Host->Read().Turning || Host->Read().Write.Status!=Bench::Result::Available)
                return false;
            Pointer=FVector2D(Extent.X*.5+GroundX*Unit,64.*Unit);
            return AtPointer().Op==Action::GroundRig;
        }
        if (Command==TEXT("BenchCableDesign"))
        {
            if (Mode!=Tool::Inspect || SectionPanel.Active() || Measuring || Pull.Held() ||
                HeldKey.IsValid() || Host->Read().Turning || Host->Read().Write.Status!=Bench::Result::Available)
                return false;
            Pointer=FVector2D(Extent.X*.5-390.*Unit,64.*Unit);
            return AtPointer().Op==Action::CableSection;
        }
        if (Command==TEXT("BenchPointer"))
        {
            // Exercise the real widget handlers without moving the desktop cursor.
            const FGeometry& Geo=GetCachedGeometry();
            TSet<FKey> ButtonsDown;
            ButtonsDown.Add(EKeys::LeftMouseButton);
            const auto Event=[&]{return FPointerEvent(0,Pointer,Pointer,ButtonsDown,EKeys::LeftMouseButton,0.f,FModifierKeysState());};
            OnMouseButtonDown(Geo,Event());
            const bool Accepted=HeldKey==EKeys::LeftMouseButton;
            ButtonsDown.Reset();
            OnMouseButtonUp(Geo,Event());
            return Accepted;
        }
        if (Command==TEXT("BenchSide") || Command==TEXT("BenchFront"))
        {
            auto* Lens=Owner->GetOwningPlayerController()->GetViewTarget();
            if (!Lens || Lens==Walker.Get() || !IdleTool() || Host->Read().Turning) return false;
            if (Command==TEXT("BenchFront"))
            {
                if (!FrontView.IsSet() || !Lens->SetActorTransform(FrontView.GetValue())) return false;
                FrontView.Reset();
                return true;
            }
            if (FrontView.IsSet()) return false;
            FrontView=Lens->GetActorTransform();
            const auto Pose=Host->Frame();
            const auto Eye=Pose.TransformPosition(FVector(-249.,388.,190.));
            const auto Focus=Pose.TransformPosition(FVector(15.,65.,149.));
            return Lens->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
        }
        if (Command==TEXT("BenchRecord"))
        {
            const auto& L=Host->Read().Installed;
            const bool Full=L.Wires==Ingenuity::Forge::MaxWires;
            if (Leads.Started() || (Full ? (Mode!=Tool::Inspect || L.Routes!=0) :
                (Mode!=Tool::Lead || L.Routes!=1 || (L.Wires!=3 && L.Wires!=7)))) return false;
            RemovedSwitch=0;
            int Lamps=0;
            for (int I=0;I<L.Count;++I)
            {
                const auto& Part=L.Parts[I];
                if (Part.Type==Kind::Switch) RemovedSwitch=Part.Id;
                if (Part.Type==Kind::Lamp) { ++Lamps; ReviewLamp=Part.Id; LampHome=Part.Pos; }
            }
            int Branches=0;
            BeforeRemoval.Reset();
            for (int I=0;I<L.Wires;++I)
            {
                BeforeRemoval.Add(L.Cables[I]);
                if (L.Cables[I].Uses(RemovedSwitch,Full ? 0 : 1)) ++Branches;
            }
            UE_LOG(LogTemp,Display,TEXT("BENCH_WIRING lamps=%d branches=%d wires=%d"),Lamps,Branches,L.Wires);
            return RemovedSwitch && Branches==Lamps && L.Wires==(Full ? Lamps : 2*Lamps+1);
        }
        if (Command==TEXT("BenchGrip"))
        {
            FollowGrip=Host->Read().Turning && Mode==Tool::Inspect;
            return FollowGrip;
        }
        if (Command==TEXT("BenchRemoved") || Command==TEXT("BenchRestored"))
        {
            const auto& LayoutNow=Host->Read().Installed;
            const bool Removed=Command==TEXT("BenchRemoved");
            int Switches=0;
            for (int I=0;I<LayoutNow.Count;++I) Switches+=int(LayoutNow.Parts[I].Type==Kind::Switch);
            if (!RemovedSwitch || BeforeRemoval.IsEmpty() || (LayoutNow.Index(RemovedSwitch)<0)!=Removed)
                return false;
            int Kept=0;
            for (const auto& Wire:BeforeRemoval)
            {
                if (Removed && (Wire.A==RemovedSwitch || Wire.B==RemovedSwitch)) continue;
                if (Kept>=LayoutNow.Wires || LayoutNow.Cables[Kept++]!=Wire) return false;
            }
            return Mode==Tool::Inspect && Kept==LayoutNow.Wires &&
                Switches==(Removed ? 0 : 1) && LayoutNow.Routes==int(BeforeRemoval.Num()!=Ingenuity::Forge::MaxWires);
        }
        if (Command==TEXT("BenchMotorMeter"))
        {
            const auto& View=Host->Read();
            const auto& L=View.Installed;
            const auto* Motor=Jig::MotorReading(View,Hover.Item);
            const int Drive=L.Index(DriveHandle(View));
            if (!Motor || Mode!=Tool::Inspect || Hover.Op!=Action::Pick || Hover.Index>=0 ||
                !View.Turning || View.Overload || View.Overcurrent || L.Wires!=3 || Drive<0 ||
                !View.BySlot[Drive].Rpm || !Motor->Rpm || !Motor->MotorA || !Motor->MotorV ||
                !Motor->MotorNm || !Motor->RadPerSec) return false;
            const auto& Hub=L.Parts[L.Index(Hover.Item)];
            const Jig::Part *Axle=nullptr,*Toggle=nullptr,*Source=nullptr;
            for (int I=0;I<L.Count;++I)
            {
                const auto& P=L.Parts[I];
                if (P.Type==Kind::Shaft && Jig::Compare(P,Hub).Connected()) Axle=&P;
                if (P.Type==Kind::Switch) Toggle=&P;
                if (P.Type==Kind::Generator) Source=&P;
            }
            if (!Axle || !Source || !Toggle || Jig::Compare(*Axle,*Source).Connected()) return false;
            auto At=[](const Jig::Part& P,double X){
                return FMath::Abs(P.Pos.X-X)<.1 && FMath::Abs(P.Pos.Y-130.)<.1 && FMath::Abs(P.Pos.Z-142.)<.1;
            };
            if (!At(*Axle,0.) || !At(Hub,-27.)) return false;
            bool Bearing=false,Wheel=false,Brake=false;
            for (int I=0;I<L.Count;++I)
            {
                const auto& P=L.Parts[I];
                if (!Jig::Compare(*Axle,P).Connected()) continue;
                Bearing|=P.Type==Kind::Bearing && At(P,35.);
                Wheel|=P.Type==Kind::Flywheel && At(P,17.);
                Brake|=P.Type==Kind::Brake && At(P,0.);
            }
            auto Joined=[&](Bench::Id A,int PinA,Bench::Id B,int PinB){
                for (int I=0;I<L.Wires;++I)
                    if (L.Cables[I].Uses(A,PinA) && L.Cables[I].Uses(B,PinB)) return true;
                return false;
            };
            const int Reverse=Joined(Toggle->Id,1,Hub.Id,1) ? 1 : 0;
            if (L.Count!=14+int(Brake) || !Bearing || !Wheel || !Joined(Source->Id,0,Toggle->Id,0) ||
                !Joined(Toggle->Id,1,Hub.Id,Reverse) || !Joined(Hub.Id,1-Reverse,Source->Id,1)) return false;
            UE_LOG(LogTemp,Display,TEXT("BENCH_MOTOR id=%u brake=%d reverse=%d closed=%d crank=%.6f rpm=%.6f rad=%.6f volts=%.6f amps=%.6f torque=%.6f"),
                Hub.Id,int(Brake),Reverse,int(Toggle->Closed),*View.BySlot[Drive].Rpm,*Motor->Rpm,
                *Motor->RadPerSec,*Motor->MotorV,*Motor->MotorA,*Motor->MotorNm);
            return true;
        }
        if (Command==TEXT("BenchMeter"))
        {
            const auto& View=Host->Read();
            const int I=View.Installed.Index(DriveHandle(View));
            if (Mode!=Tool::Inspect || I<0 || !View.BySlot[I].Rpm || View.Overload || View.Overcurrent)
                return false;
            double Total=0.;
            int Lamps=0, Lit=0;
            for (int K=0;K<View.Installed.Count;++K)
                if (View.BySlot[K].LampW)
                {
                    const auto Watts=*View.BySlot[K].LampW;
                    Total+=Watts;
                    ++Lamps;
                    if (Watts>.5) ++Lit;
                }
            UE_LOG(LogTemp,Display,TEXT("BENCH_METER turning=%d rpm=%.5f lamps=%d watts=%.5f editable=%d lit=%d"),
                int(View.Turning),*View.BySlot[I].Rpm,Lamps,Total,int(View.Write.Status==Bench::Result::Available),Lit);
            return Lamps>0;
        }
        if (Command==TEXT("BenchTrayBattery") ||
            Command==TEXT("BenchTrayMotor") || Command==TEXT("BenchTrayBrake") ||
            Command==TEXT("BenchTrayBearing") ||
            Command==TEXT("BenchTraySwitch") || Command==TEXT("BenchTrayLamp") ||
            Command==TEXT("BenchTrayShaft") || Command==TEXT("BenchTrayCrank") || Command==TEXT("BenchTrayFlywheel"))
        {
            if (Bar.Cell<=0.) return false;
            const Kind Wanted=Command.EndsWith(TEXT("Battery")) ? Kind::Battery :
                Command.EndsWith(TEXT("Motor")) ? Kind::Motor :
                Command.EndsWith(TEXT("Brake")) ? Kind::Brake :
                Command.EndsWith(TEXT("Bearing")) ? Kind::Bearing :
                Command.EndsWith(TEXT("Shaft")) ? Kind::Shaft :
                Command.EndsWith(TEXT("Crank")) ? Kind::Crank :
                Command.EndsWith(TEXT("Flywheel")) ? Kind::Flywheel :
                Command.EndsWith(TEXT("Lamp")) ? Kind::Lamp : Kind::Switch;
            for (int I=0;I<Jig::TrayLayout::Count;++I) if (Bench::Catalog[I]==Wanted)
            {
                Pointer=FVector2D(Bar.Left+(I+.5)*Bar.Cell,Bar.Top+.5*Bar.Cell);
                return true;
            }
            return false;
        }
        auto Aim=[this](FVector Point){
            return Owner->GetOwningPlayerController()->ProjectWorldLocationToScreen(
                Host->Frame().TransformPosition(Point),Pointer,true);
        };
        if (Command.StartsWith(TEXT("BenchBank")))
        {
            // Test fixture coordinates only. Player hints use actual connections.
            if (Command==TEXT("BenchBankSiteA")) return Aim(FVector(33.,25.,232.));
            if (Command==TEXT("BenchBankSiteB")) return Aim(FVector(33.,65.,142.));
            if (Command==TEXT("BenchBankSiteD")) return Aim(FVector(33.,125.,190.));
            if (Command==TEXT("BenchBankSiteL")) return Aim(FVector(33.,185.,142.));
            const auto& View=Host->Read();
            const auto& L=View.Installed;
            int A=-1,B=-1,D=-1,G=-1,Bulb=-1;
            for (int I=0;I<L.Count;++I)
            {
                const auto& P=L.Parts[I];
                if (P.Type==Kind::Battery) B=I;
                if (P.Type==Kind::Generator) G=I;
                if (P.Type==Kind::Lamp) Bulb=I;
                if (P.Type==Kind::Switch)
                {
                    if (P.Pos.Y<75.) A=I;
                    else D=I;
                }
            }
            if (A<0 || B<0 || D<0 || G<0 || Bulb<0 || View.Overload || View.Overcurrent) return false;
            const auto& Pack=L.Parts[B];
            if (Command==TEXT("BenchBankAim")) return Aim(FVector(Pack.Pos.X,Pack.Pos.Y,Pack.Pos.Z));
            if (Command==TEXT("BenchBankCharge") || Command==TEXT("BenchBankLoad"))
            {
                const auto P=L.Parts[Command==TEXT("BenchBankCharge") ? A : D].Pos;
                return Aim(FVector(P.X,P.Y,P.Z));
            }
            if (Command==TEXT("BenchBankReturn"))
            {
                if (L.Wires!=6 || Mode!=Tool::Inspect) return false;
                const auto& Last=L.Cables[5];
                if (!Last.Uses(Pack.Id,1) || !Last.Uses(L.Parts[Bulb].Id,1)) return false;
                const auto Cable=Host->TraceLead(View.Seen,Last.Id);
                if (Cable.State.Status!=Bench::Result::Available || Cable.Item!=Last.Id) return false;
                const auto Prior=Pointer;
                const int Count=int(Cable.PointsCm.size());
                for (int N=0;N<Count-2;++N)
                {
                    const int K=Count/2+(N%2 ? -(N+1)/2 : N/2);
                    if (K<1 || K>=Count-1) continue;
                    const auto& P=Cable.PointsCm[K];
                    if (!Aim(FVector(P.X,P.Y,P.Z))) continue;
                    const auto Candidate=AtPointer();
                    if (Candidate.Op==Action::TraceWire && Candidate.Item==Last.Id && Candidate.Index==1) return true;
                }
                Pointer=Prior;
                return false;
            }
            if (Command==TEXT("BenchBankRead") || Command==TEXT("BenchBankDenied"))
            {
                const auto* Cell=Jig::BatteryReading(View,Pack.Id);
                if (!Cell || !Cell->BatteryA || !Cell->BatteryV || !Cell->StoredJ || !Cell->ChargePct ||
                    Mode!=Tool::Inspect || Pull.Held() || Hover.Op!=Action::Pick || Hover.Index>=0 ||
                    Hover.Item!=Pack.Id || Hover!=AtPointer() || !View.BySlot[Bulb].LampW ||
                    (L.Wires!=5 && L.Wires!=6)) return false;
                if (Command==TEXT("BenchBankDenied"))
                {
                    const auto Gate=Host->CanRemove(View.Seen,Pack.Id);
                    if (View.Write.Status!=Bench::Result::Available || Gate.Status==Bench::Result::Available ||
                        FPlatformTime::Seconds()>=Until || Note!=UTF8_TO_TCHAR(Gate.Detail)) return false;
                }
                const int Link[][4]={{G,A,0,0},{A,B,1,0},{B,G,1,1},{B,D,0,0},{D,Bulb,1,0},{Bulb,B,1,1}};
                for (int K=0;K<L.Wires;++K)
                {
                    const auto& W=L.Cables[K];
                    const auto& Q=Link[K];
                    if (!W.Uses(L.Parts[Q[0]].Id,Q[2]) || !W.Uses(L.Parts[Q[1]].Id,Q[3])) return false;
                }
                UE_LOG(LogTemp,Display,TEXT("BENCH_BANK id=%u wires=%d charge=%d load=%d turning=%d joules=%.9f pct=%.9f amps=%.9f volts=%.9f lamp=%.9f"),
                    Pack.Id,L.Wires,int(L.Parts[A].Closed),int(L.Parts[D].Closed),int(View.Turning),
                    *Cell->StoredJ,*Cell->ChargePct,*Cell->BatteryA,*Cell->BatteryV,*View.BySlot[Bulb].LampW);
                return true;
            }
            if (Command.Len()!=11) return false;
            const auto Slot=Command[9];
            const int I=Slot=='A' ? A : Slot=='B' ? B : Slot=='D' ? D : Slot=='G' ? G : Slot=='L' ? Bulb : -1;
            if (I<0 || (Command[10]!='0' && Command[10]!='1')) return false;
            const auto P=L.Parts[I].Post(Command[10]=='1' ? 1 : 0);
            return Aim(FVector(P.X,P.Y,P.Z));
        }
        if (Command==TEXT("BenchRelaySwitch")) return Aim(FVector(33.,65.,190.));
        if (Command==TEXT("BenchDepthClear") && Mode==Tool::Part)
            return Aim(FVector(Hand.Settings().Raw.Pos.X,-145.,185.));
        if (Command==TEXT("BenchRotorAxis") && Mode==Tool::Part)
            return Aim(FVector(Hand.Settings().Raw.Pos.X,130.,142.));
#include "WorkshopHoistReview.inl"
#include "WorkshopDepthReview.inl"
#include "WorkshopChainReview.inl"
        if (Command==TEXT("BenchAxle")) return Aim(FVector(0.,0.,140.));
        if (Command==TEXT("BenchSeat")) return Aim(FVector(0.,3.,140.));
        if (Command==TEXT("BenchZoom") || Command==TEXT("BenchOrbit"))
        {
            const FGeometry& Geo=GetCachedGeometry();
            TSet<FKey> ButtonsDown;
            if (Command==TEXT("BenchZoom"))
            {
                OnMouseWheel(Geo,FPointerEvent(0,Pointer,Pointer,ButtonsDown,EKeys::Invalid,4.f,FModifierKeysState()));
                return ZoomSteps>0.;
            }
            const FVector2D End=Pointer+FVector2D(145.,66.);
            ButtonsDown.Add(EKeys::RightMouseButton);
            OnMouseButtonDown(Geo,FPointerEvent(0,Pointer,Pointer,ButtonsDown,EKeys::RightMouseButton,0.f,FModifierKeysState()));
            OnMouseMove(Geo,FPointerEvent(0,End,Pointer,ButtonsDown,EKeys::Invalid,0.f,FModifierKeysState()));
            ButtonsDown.Reset();
            OnMouseButtonUp(Geo,FPointerEvent(0,End,End,ButtonsDown,EKeys::RightMouseButton,0.f,FModifierKeysState()));
            return !OrbitDelta.IsNearlyZero() && !ViewButton.IsValid();
        }
        if (Command==TEXT("BenchCheckSeat"))
        {
            const auto& L=Host->Read().Installed;
            const auto* TargetActor=Owner->GetOwningPlayerController()->GetViewTarget();
            if (!TargetActor || L.Count!=3 || L.Parts[0].Type!=Kind::Shaft ||
                L.Parts[1].Type!=Kind::Flywheel || L.Parts[2].Type!=Kind::Crank) return false;
            const auto Eye=Host->Frame().InverseTransformPosition(TargetActor->GetActorLocation());
            const bool Connected=Ingenuity::Forge::Compare(L.Parts[0],L.Parts[1]).Connected() &&
                Ingenuity::Forge::Compare(L.Parts[0],L.Parts[2]).Connected();
            UE_LOG(LogTemp,Display,TEXT("BENCH_MOUNT connected=%d wheel=%.3f crank=%.3f eye=%.3f,%.3f,%.3f"),
                int(Connected),L.Parts[1].Pos.X,L.Parts[2].Pos.X,Eye.X,Eye.Y,Eye.Z);
            return Connected;
        }
        if (Command==TEXT("BenchRim1") || Command==TEXT("BenchRim2"))
        {
            const auto Ray=Jig::AimAt(*Owner.Get(),Host->Frame(),Pointer);
            const auto& L=Host->Read().Installed;
            int N=Command==TEXT("BenchRim1") ? 1 : 2;
            for (int I=0;I<L.Count;++I)
                if (L.Parts[I].Type==Kind::Pulley && --N==0)
                    return Ray && RimPoint(L.Parts[I],Host->Frame(),Ray->Eye,Pointer);
            return false;
        }
        if (Command==TEXT("BenchCheckBelt") || Command==TEXT("BenchCheckFree") ||
            Command==TEXT("BenchCheckGone") || Command==TEXT("BenchCheckFit") || Command==TEXT("BenchCheckOne"))
        {
            const auto& L=Host->Read().Installed;
            if (L.Wires!=3 || BeforeRemoval.Num()!=3) return false;
            for (int I=0;I<3;++I) if (BeforeRemoval[I]!=L.Cables[I]) return false;
            const bool Gone=Command==TEXT("BenchCheckGone"),Fit=Command==TEXT("BenchCheckFit");
            const bool Fitted=Command==TEXT("BenchCheckBelt");
            if (L.Routes!=int(Fitted) || L.Count!=11-int(Gone)) return false;
            if (!ReviewFirst)
            {
                if (!Fitted || L.Paths[0].Count!=2) return false;
                ReviewFirst=L.Paths[0].Wheel[0];
                ReviewSecond=L.Paths[0].Wheel[1];
            }
            if ((L.Index(ReviewFirst)<0)!=Gone || L.Index(ReviewSecond)<0) return false;
            if (Fit || Command==TEXT("BenchCheckOne"))
            {
                if (Mode!=Tool::Rim || DetachPath || PickedRims!=(Fit ? 2 : 1)) return false;
                Bench::Id First=0,Second=0;
                Rims.Show(Host->Read(),*Host.Get(),[&](const Jig::Part& Part,int Order){
                    if (Order==1) First=Part.Id;
                    if (Order==2) Second=Part.Id;
                });
                if (First!=ReviewFirst || Second!=(Fit ? ReviewSecond : 0u)) return false;
                if (Fit)
                {
                    if (!Shown.Sequence || LastFit==Shown) return false;
                    LastFit=Shown;
                }
                else if (!LastFit.Sequence || Shown.Sequence) return false;
            }
            else if (Mode!=Tool::Inspect) return false;
            const auto& Path=L.Paths[0];
            if (Fitted && (!Path.Id || Path.Count!=2 || Path.Wheel[0]!=ReviewFirst ||
                Path.Wheel[1]!=ReviewSecond || !(Path.Rest>0.))) return false;
            UE_LOG(LogTemp,Display,TEXT("BENCH_BELT check=%s part=%u mate=%u loop=%u rest=%.6f"),
                *Command,ReviewFirst,ReviewSecond,Fitted ? Path.Id : 0u,Fitted ? Path.Rest : 0.);
            return true;
        }
        if (Command==TEXT("BenchDown") || Command==TEXT("BenchUp"))
        {
            const bool Pressing=Command==TEXT("BenchDown");
            TSet<FKey> ButtonsDown;
            if (Pressing) ButtonsDown.Add(EKeys::LeftMouseButton);
            const FPointerEvent Event(0,Pointer,Pointer,ButtonsDown,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            if (Pressing)
            {
                OnMouseButtonDown(GetCachedGeometry(),Event);
                return HeldKey==EKeys::LeftMouseButton && Pull.Held();
            }
            OnMouseButtonUp(GetCachedGeometry(),Event);
            return !HeldKey.IsValid();
        }
        if (Command==TEXT("BenchSlide") || Command==TEXT("BenchSlideMore") ||
            Command==TEXT("BenchToSwitch") || Command==TEXT("BenchToLamp") || Command==TEXT("BenchToAxle"))
        {
            if (!Pull.Held() || !HasMouseCapture()) return false;
            FVector2D End=Pointer;
            if (Command==TEXT("BenchToAxle"))
            {
                if (!Owner->GetOwningPlayerController()->ProjectWorldLocationToScreen(
                    Host->Frame().TransformPosition(FVector(0.,3.,140.)),End,true)) return false;
            }
            else if (Command==TEXT("BenchToSwitch") || Command==TEXT("BenchToLamp"))
            {
                const auto& LayoutNow=Host->Read().Installed;
                const bool Stock=Command==TEXT("BenchToLamp");
                int I=-1;
                for (int K=0;K<LayoutNow.Count;++K)
                    if (LayoutNow.Parts[K].Type==Kind::Switch) I=K;
                if (!Stock && I<0) return false;
                const auto P=Stock ? Jig::Vec{33.,125.,145.} : LayoutNow.Parts[I].Post(0);
                if (!Owner->GetOwningPlayerController()->ProjectWorldLocationToScreen(
                    Host->Frame().TransformPosition(FVector(P.X,P.Y,P.Z)),End,true)) return false;
            }
            else End.X-=Command==TEXT("BenchSlide") ? 9. : 5.;
            TSet<FKey> Mouse;
            Mouse.Add(EKeys::LeftMouseButton);
            const FPointerEvent Event(0,End,Pointer,Mouse,EKeys::Invalid,0.f,FModifierKeysState());
            OnMouseMove(GetCachedGeometry(),Event);
            return Pull.Dragging();
        }
        if (Command==TEXT("BenchGaugeAim") || Command==TEXT("BenchGaugeCold") ||
            Command==TEXT("BenchGaugePower"))
        {
            const auto& View=Host->Read();
            const auto& L=View.Installed;
            if (Mode!=Tool::Inspect || Pull.Held() || HeldKey.IsValid() || BeforeRemoval.Num()!=3 ||
                L.Wires!=3 || View.Overload || View.Overcurrent ||
                L.Cables[0]!=BeforeRemoval[0] || L.Cables[1]!=BeforeRemoval[1]) return false;
            const auto& Original=BeforeRemoval[2];
            const auto Cable=Host->TraceLead(View.Seen,Original.Id);
            const auto& Link=Cable.Connection;
            if (Cable.State.Status!=Bench::Result::Available || Cable.Item!=Original.Id ||
                Link.Id!=Original.Id || Link.A!=Original.A || Link.B!=Original.B ||
                Link.From!=Original.From || Link.To!=Original.To || Link.CutCm!=Original.CutCm ||
                Link.A!=ReviewLamp || Link.From!=1 || Link.To!=1) return false;
            if (Command==TEXT("BenchGaugeAim"))
            {
                // Aim through the ordinary hover path at an exposed part of
                // the moving jacket. Never set a selection or bypass a post.
                const int N=int(Cable.PointsCm.size());
                const FVector2D Prior=Pointer;
                for (int K=0;K<N-2;++K)
                {
                    const int I=N/2+(K%2 ? -(K+1)/2 : K/2);
                    if (I<1 || I>=N-1) continue;
                    const auto P=Cable.PointsCm[I];
                    if (!Aim(FVector(P.X,P.Y,P.Z))) continue;
                    const auto Hit=AtPointer();
                    if (Hit.Op==Action::TraceWire && Hit.Item==Original.Id && Hit.Index==1) return true;
                }
                Pointer=Prior;
                return false;
            }
            if (Hover.Op!=Action::TraceWire || Hover.Item!=Original.Id || Hover!=AtPointer()) return false;
            const bool Running=Command==TEXT("BenchGaugePower");
            const int Lamp=L.Index(ReviewLamp);
            if (Lamp<0 || View.Turning!=Running ||
                (!Running && View.Write.Status!=Bench::Result::Available)) return false;
            const int Generator=L.Index(Link.B);
            if (Generator<0 || L.Parts[Generator].Type!=Kind::Generator ||
                L.Cables[0].A!=Link.B || L.Cables[0].From!=0 || L.Cables[0].B!=RemovedSwitch ||
                L.Cables[0].To!=0 || L.Cables[1].A!=RemovedSwitch || L.Cables[1].From!=1 ||
                L.Cables[1].B!=ReviewLamp || L.Cables[1].To!=0) return false;
            const auto& Drive=View.BySlot[Generator];
            if (Running && (!Drive.RadPerSec || !Drive.GeneratorA || !Cable.Amps || !Cable.DropV || !Cable.LossW ||
                !View.BySlot[Lamp].LampW || !(*View.BySlot[Lamp].LampW>.5))) return false;
            UE_LOG(LogTemp,Display,TEXT("BENCH_GAUGE id=%u area=%.4f jacket=%.4f cut=%.7f slack=%.7f ohms=%.10f running=%d"),
                Original.Id,Cable.AreaMM2,Cable.DiameterMM,Cable.CutCm,Cable.SlackCm,Cable.Ohms,int(Running));
            if (Running)
                UE_LOG(LogTemp,Display,TEXT("BENCH_LOSS id=%u amps=%.10f drop=%.10f loss=%.10f lamp=%.8f radps=%.10f generator=%.10f feedcm=%.7f"),
                    Original.Id,*Cable.Amps,*Cable.DropV,*Cable.LossW,*View.BySlot[Lamp].LampW,
                    *Drive.RadPerSec,*Drive.GeneratorA,L.Cables[0].CutCm+L.Cables[1].CutCm);
            return true;
        }
        if (Command==TEXT("BenchLampAim") || Command==TEXT("BenchCableAim") ||
            Command==TEXT("BenchPowerFlow") || Command.StartsWith(TEXT("BenchCheck")))
        {
            const auto& View=Host->Read();
            const auto& L=View.Installed;
            const int I=L.Index(ReviewLamp);
            if (I<0 || BeforeRemoval.Num()!=3 || Mode!=Tool::Inspect || Pull.Held()) return false;
            const auto P=L.Parts[I].Pos;
            if (Command==TEXT("BenchLampAim")) return Aim(FVector(P.X,P.Y,P.Z));
            if (Command==TEXT("BenchCableAim") || Command==TEXT("BenchPowerFlow"))
            {
                const auto Cable=Host->TraceLead(View.Seen,BeforeRemoval[1].Id);
                if (Cable.State.Status!=Bench::Result::Available || Cable.Item!=BeforeRemoval[1].Id) return false;
                if (Command==TEXT("BenchPowerFlow"))
                {
                    if (!View.Turning || !Cable.Amps || !Cable.DropV || !Cable.LossW || !OnWire(Hover.Op) ||
                        Hover.Item!=Cable.Item || !(*Cable.LossW>0.) || !(FMath::Abs(*Cable.Amps)>.01)) return false;
                    UE_LOG(LogTemp,Display,TEXT("BENCH_POWER id=%llu amps=%.9f drop=%.9f loss=%.9f ohms=%.9f"),
                        uint64(Cable.Item),*Cable.Amps,*Cable.DropV,*Cable.LossW,Cable.Ohms);
                    return true;
                }
                const auto Mid=Cable.PointsCm[Cable.PointsCm.size()/2];
                return Aim(FVector(Mid.X,Mid.Y,Mid.Z));
            }
            const bool Cut=Command==TEXT("BenchCheckCut"),Longer=Command==TEXT("BenchCheckPlus");
            int N=0;
            for (int K=0;K<BeforeRemoval.Num();++K)
            {
                if (Cut && K==1) continue;
                auto Expected=BeforeRemoval[K];
                if (Longer && K==1) Expected.CutCm+=5.;
                if (N>=L.Wires || L.Cables[N++]!=Expected) return false;
            }
            const auto Offset=P-LampHome;
            const bool Move=Command==TEXT("BenchCheckMove");
            UE_LOG(LogTemp,Display,TEXT("BENCH_EDIT check=%s wires=%d item=%llu offset=%.6f"),
                *Command,L.Wires,uint64(BeforeRemoval[1].Id),Offset.Norm());
            return N==L.Wires && (Move ? Offset.Y<-3. && Offset.Norm()<17. : Offset.Norm()<.001);
        }
        // Use the same positions and alternating endpoint order as the
        // portable LeadRoute case. No direct placement or connection calls.
        if (Command==TEXT("BenchFanPlace"))
        {
            const int N=Host->Read().Installed.Count;
            if (N==0) return Aim(FVector(33.,-60.,140.));
            if (N==1) return Aim(FVector(33.,20.,140.));
            return N<=Ingenuity::Forge::MaxWires &&
                Aim(FVector(33.,55.+30.*((N-1)%6),36.+35.*((N-1)/6)));
        }
        if (Command==TEXT("BenchFanLamp"))
        {
            const auto& L=Host->Read().Installed;
            const int N=L.Wires+1;
            if (N>=L.Count || L.Parts[N].Type!=Kind::Lamp) return false;
            const auto P=L.Parts[N].Post(N==1 ? 1 : 0);
            return Aim(FVector(P.X,P.Y,P.Z));
        }
        if (Command==TEXT("BenchPlaceSwitch")) return Aim(FVector(33.,55.,205.));
        if (Command==TEXT("BenchPlaceLow")) return Aim(FVector(33.,125.,75.));
        if (Command==TEXT("BenchPlaceHigh")) return Aim(FVector(33.,125.,220.));
        if (Command==TEXT("BenchPlaceLamp")) return Aim(FVector(33.,125.,145.));
        const auto& Set=Host->Read().Installed;
        for (int I=0;I<Set.Count;++I)
        {
            const auto& Part=Set.Parts[I];
            if (Part.Type==Kind::Motor && Command==TEXT("BenchMotorAim"))
            {
                const auto Spot=Part.Pos+Part.Up()*(Part.Radius*.65);
                return Aim(FVector(Spot.X,Spot.Y,Spot.Z));
            }
            if (Command==TEXT("BenchHandle") && Part.Type==Kind::Crank)
            {
                // The centre overlaps the shaft. Aim at the exposed rotating grip.
                const auto Grip=Part.Pos+(Part.Side()*std::cos(Part.Spin)+Part.Up()*std::sin(Part.Spin))*(Part.Radius-2.3);
                return Aim(FVector(Grip.X,Grip.Y,Grip.Z));
            }
            const bool Toggle=Command==TEXT("BenchToggle") && Part.Type==Kind::Switch;
            if (!Toggle && !(Part.Type==Kind::Generator && Command.StartsWith(TEXT("BenchG"))) &&
                !(Part.Type==Kind::Motor && (Command==TEXT("BenchM0") || Command==TEXT("BenchM1"))) &&
                !(Part.Type==Kind::Switch && Command.StartsWith(TEXT("BenchS"))) &&
                !(Part.Type==Kind::Lamp && Command.StartsWith(TEXT("BenchL")))) continue;
            if (Part.Type==Kind::Lamp && (Command.StartsWith(TEXT("BenchLow")) ||
                Command.StartsWith(TEXT("BenchLoft"))) &&
                FMath::Abs(Part.Pos.Z-(Command.StartsWith(TEXT("BenchLow")) ? 75. : 220.))>8.) continue;
            const auto P=Toggle ? Part.Pos : Part.Post(Command.EndsWith(TEXT("1")) ? 1 : 0);
            return Aim(FVector(P.X,P.Y,P.Z));
        }
        return false;
    }
#endif
    SLATE_BEGIN_ARGS(SWorkshop) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,AWayfinderHUD* HUD,UWindwardWorkshop* Station)
    {
        Owner=HUD;
        Host=Station;
        Walker=HUD->GetOwningPlayerController()->GetPawn();
        Binding=Station->Read().Seen.Binding;
        auto& Slate=FSlateApplication::Get();
        HadPad=Slate.IsGamepadAttached();
        Slate.OnApplicationActivationStateChanged().AddSP(this,&SWorkshop::Activation);
    }
    void Detach()
    {
        SectionPanel.Close();
#if WII_HAS_REFIT
        RefitPanel.Close();
#endif
        Lost=true;
        if (FSlateApplication::IsInitialized())
            FSlateApplication::Get().OnApplicationActivationStateChanged().RemoveAll(this);
        if (Host.IsValid() && Binding && Host->Read().Seen.Binding==Binding)
        {
            ResetTools();
            Host->Leave();
        }
    }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(960,540); }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnFocusReceived(const FGeometry&,const FFocusEvent&) override
    { return FReply::Handled().UseHighPrecisionMouseMovement(SharedThis(this)); }
    void OnFocusLost(const FFocusEvent&) override { Lost=true; }
    FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override
    { return FCursorReply::Cursor(EMouseCursor::None); }
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32 Layer,
        const FWidgetStyle&,bool) const override { return Layer; }
    void CancelPadRedo()
    {
        if (HeldKey!=EKeys::Gamepad_RightThumbstick || Down.Op!=Action::Redo) return;
        Down={};
        HeldKey=EKeys::Invalid;
    }
    FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        const auto Key=Event.GetKey();
        if (Key!=EKeys::Gamepad_RightThumbstick) CancelPadRedo();
        Pad=Key.IsGamepadKey();
        if (Pad && FSlateApplication::Get().IsGamepadAttached()) HadPad=true;
        if (SectionPanel.Active())
        {
            if (!Event.IsRepeat()) Press(Key);
            return FReply::Handled();
        }
#if WII_HAS_REFIT
        if (RefitPanel.Active())
        {
            if (!Event.IsRepeat()) Press(Key);
            return FReply::Handled();
        }
#endif
        if (Mode==Tool::Part && (Key==EKeys::PageUp || Key==EKeys::PageDown))
        {
            if (!Pull.Released() && (!HeldKey.IsValid() || Pull.Dragging()) && !ViewPending() &&
                Current() && HasMouseCapture() && Jig::InView(*Owner.Get()))
                WheelAdjust(Key==EKeys::PageUp ? -1 : 1,true,Event.IsShiftDown());
            return FReply::Handled();
        }
        if (Key==EKeys::Home && CanMoveView())
        {
            ResetView=true;
            return FReply::Handled();
        }
        if ((ViewButton.IsValid() || ViewPending()) && Key!=EKeys::Escape && Key!=EKeys::F10)
            return FReply::Handled();
        if (Pull.Held())
        {
            if (!Event.IsRepeat()) Press(Key);
            return FReply::Handled();
        }
        const int DX=(Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right)-
            (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left);
        const int DY=(Key==EKeys::Down || Key==EKeys::Gamepad_DPad_Down)-
            (Key==EKeys::Up || Key==EKeys::Gamepad_DPad_Up);
        if (DX || DY) Pointer+=FVector2D(DX,DY)*(Event.IsShiftDown() ? 1. : 6.*Unit);
        else if (!Event.IsRepeat())
        {
#if WITH_EDITOR
            FollowGrip=false;
#endif
            const auto Mods=Event.GetModifierKeys();
            Press(Key,&Mods);
        }
        return FReply::Handled();
    }
    FReply OnKeyUp(const FGeometry&,const FKeyEvent& Event) override
    { Release(Event.GetKey()); return FReply::Handled(); }
    FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& Event) override
    {
        if (Event.GetKey()==EKeys::Gamepad_RightX) Stick.X=Event.GetAnalogValue();
        if (Event.GetKey()==EKeys::Gamepad_RightY) Stick.Y=-Event.GetAnalogValue();
        if (Stick.SizeSquared()>.09) { CancelPadRedo(); Pad=true; }
        return FReply::Handled();
    }
    FReply OnMouseMove(const FGeometry&,const FPointerEvent& Event) override
    {
        const FVector2D Delta=Event.GetCursorDelta();
        if (SectionPanel.Active()) SectionPanel.Moved(Pointer+Delta);
        if (ViewButton.IsValid())
        {
            if (!CanMoveView()) { ViewButton=EKeys::Invalid; ClearMotion(); return FReply::Handled(); }
            ViewTravel+=Delta;
            if (!DragView && ViewTravel.SizeSquared()<16.) return FReply::Handled();
            (ViewButton==EKeys::RightMouseButton ? OrbitDelta : PanDelta)+=DragView ? Delta : ViewTravel;
            DragView=true;
            return FReply::Handled();
        }
#if WII_HAS_REFIT
        if (RefitPanel.Active() && !Delta.IsNearlyZero()) RefitPanel.Moved(Pointer+Delta);
#endif
        if (!Delta.IsNearlyZero() && !Pull.Released())
        {
            if (Measuring && HeldKey.IsValid()) TipMoved=true;
            Pointer+=Delta;
            Pad=false;
            UpdatePull();
        }
        return FReply::Handled();
    }
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& Event) override
    {
        CancelPadRedo();
        Pad=false;
        const auto K=Event.GetEffectingButton();
        if (ViewButton.IsValid()) return FReply::Handled();
        if ((K==EKeys::RightMouseButton || K==EKeys::MiddleMouseButton) && CanMoveView())
        {
            ViewButton=K;
            DragView=false;
            ViewTravel=FVector2D::ZeroVector;
        }
        else if (!ViewPending()) Press(K);
        return FReply::Handled();
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& Event) override
    {
        const auto K=Event.GetEffectingButton();
        if (K==ViewButton)
        {
            ViewButton=EKeys::Invalid;
            if (K==EKeys::RightMouseButton && !DragView && Mode!=Tool::Inspect && CanMoveView())
            { Press(K); Release(K); }
        }
        else Release(K);
        return FReply::Handled();
    }
    FReply OnMouseWheel(const FGeometry&,const FPointerEvent& Event) override
    {
        CancelPadRedo();
        if (SectionPanel.Active() || Measuring || Pull.Released()) return FReply::Handled();
        const bool OverTray=Mode==Tool::Inspect && Bar.Hit(Pointer.X,Pointer.Y)>=0;
        if ((ViewButton.IsValid() || (!OverTray && Mode!=Tool::Part && Mode!=Tool::Rim)) && CanMoveView())
        {
            if (ViewButton.IsValid() && Event.GetWheelDelta()!=0.f) DragView=true;
            ZoomSteps=FMath::Clamp(ZoomSteps+double(Event.GetWheelDelta()),-12.,12.);
            return FReply::Handled();
        }
        if (Mode==Tool::Part && (!HeldKey.IsValid() || Pull.Dragging()) &&
            Current() && HasMouseCapture() && Jig::InView(*Owner.Get()))
        {
            if (Event.GetWheelDelta()!=0.f)
                WheelAdjust(Event.GetWheelDelta()>0 ? 1 : -1,Event.IsAltDown(),Event.IsShiftDown());
            return FReply::Handled();
        }
        if (!HeldKey.IsValid() && Current() && Ready && Jig::InView(*Owner.Get()))
        {
            const FKey Key=Event.GetWheelDelta()>0 ? EKeys::E : EKeys::Q;
            Press(Key);
            Release(Key);
        }
        return FReply::Handled();
    }
    bool Render(UCanvas& Surface)
    {
        Ready=false;
        // The viewport applies UIOnly focus at the end of its input pass.
        // A station opened by the core ticker can draw before that handoff.
        // Accept no input or previews until Slate actually owns the focus.
        if (!Lost && GFrameCounter<=AttachedFrame+1 && !HasAnyUserFocus().IsSet()) return true;
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview")) && Owner.IsValid() && Host.IsValid())
        {
            auto* Control=Cast<AHorizonController>(Owner->GetOwningPlayerController());
            if (Control && (!Current() || !Jig::InView(*Owner.Get()) || Host->Read().Read.Status!=Bench::Result::Available))
            {
                const auto Kit=FFieldAccess::Read(*Control);
                UE_LOG(LogTemp,Display,TEXT("BENCH_CLOSE lost=%d focus=%d active=%d binding=%d local=%d camera=%d inspect=%d hidden=%d view=%d read=%d"),
                    int32(Lost),int32(HasAnyUserFocus().IsSet()),int32(Host->Active(*Control)),int32(Binding==Host->Read().Seen.Binding),
                    int32(Kit.Local),int32(Kit.Active()),int32(Kit.InspectReserved),int32(Kit.HideHUD),int32(Jig::InView(*Owner.Get())),int32(Host->Read().Read.Status));
            }
        }
#endif
        if (!Current()) return false;
        auto& HUD=*Owner.Get();
        auto& H=*Host.Get();
        const auto& S=H.Read();
        if (!Jig::InView(HUD) || S.Read.Status!=Bench::Result::Available) return false;
        // All guide text and highlights for this draw share the same installed circuit.
        const bool DualStops=Guiding && Jig::BedFitted(S.Installed);
        Jig::ReturnPath MotorPath;
        std::optional<Jig::WinchStep> Advice;
        const auto ReadWinch=[&]() -> const Jig::WinchStep&
        {
            if (!Advice) Advice=DualStops ? Jig::TwoStops(S,MotorPath) : Jig::WinchGuide(S);
            return *Advice;
        };
        const auto ReadLead=[&]()
        {
            if (!DualStops) return Jig::StarterHint(S.Installed);
            ReadWinch();
            return MotorPath.Next;
        };
        // Letters identify physical handles, never hotkeys. On a finished
        // circuit TwoStops follows wiring even if the handles trade places.
        constexpr const TCHAR* Tags[]={TEXT("U"),TEXT("V"),TEXT("D"),TEXT("R")};
        auto Marked=[&](FString Line)
        {
            for (int I=0;I<4;++I)
                if (const char* Role=MotorPath.Role(MotorPath.Switch[I]))
                {
                    const FString Name=UTF8_TO_TCHAR(Role);
                    Line.ReplaceInline(*Name,*(Name+TEXT(" / lever ")+Tags[I]),ESearchCase::IgnoreCase);
                }
            return Line;
        };
        const FFieldInk Ink(*HUD.Session);
        const float Width=Surface.ClipX,Height=Surface.ClipY;
        if (Width<480 || Height<270) return false;
        Unit=FMath::Min3(Width/960.f,Height/540.f,Ink.Scale*1.25f);
        const double Now=FPlatformTime::Seconds();
        if (Extent!=FVector2D(Width,Height))
        {
            Extent=FVector2D(Width,Height);
            Pointer=Extent*.5;
            ResetTools();
        }
        if (ViewButton.IsValid() && !HasMouseCapture()) {ViewButton=EKeys::Invalid;ClearMotion();}
        if (Pull.Held() && (!HasMouseCapture() || (Pad && Stick.SizeSquared()>.09) ||
            (Pull.Dragging() && (S.Seen!=Pressed || S.Write.Status!=Bench::Result::Available)) ||
            (Pull.Released() && Now-DropAt>.25)))
        { ResetTools(); Say(TEXT("Drag cancelled")); }
        if (Pad && Stick.SizeSquared()>.09)
            Pointer+=Stick*(Stick.Size()*Height*FMath::Clamp(Now-LastTime,0.,.045));
        LastTime=Now;
#if WITH_EDITOR
        if (FollowGrip)
        {
            const int I=S.Installed.Index(DriveHandle(S));
            if (I<0 || !S.Turning) return false;
            const auto& P=S.Installed.Parts[I];
            const auto Grip=P.Pos+(P.Side()*std::cos(P.Spin)+P.Up()*std::sin(P.Spin))*(P.Radius-2.3);
            if (!HUD.GetOwningPlayerController()->ProjectWorldLocationToScreen(
                H.Frame().TransformPosition(FVector(Grip.X,Grip.Y,Grip.Z)),Pointer,true)) return false;
        }
#endif
        Pointer.X=FMath::Clamp(Pointer.X,0.,double(Width-1));
        Pointer.Y=FMath::Clamp(Pointer.Y,0.,double(Height-1));
        const bool PointerMoved=LastPointer!=Pointer;
        LastPointer=Pointer;
        Painted=S.Seen;
        if (SectionPanel.Active())
        {
            if (!HasMouseCapture() || S.Write.Status!=Bench::Result::Available || S.Turning)
            { ResetTools(); Say(TEXT("Cable edit cancelled. Check the bench.")); return true; }
            SectionPanel.Draw(HUD,Surface,Ink,Pointer,Pad,Unit);
            return true;
        }
        const auto Displayed=Shown;
        Shown={};
        Bar={};
#if WII_HAS_REFIT
        if (RefitPanel.Active())
        {
            if (!RefitPanel.Draw(HUD,Surface,Ink,Pointer,Pad))
            {
                RefitPanel.Close();
                ResetTools();
                Say(TEXT("Reel session ended. Check the work surface."));
            }
            else Ready=true;
            return true;
        }
#endif
        Marks.Reset();
        if (Measuring) return DrawMeter(HUD,Surface,Ink,Now);
        const auto Frame=H.Frame();
        const auto Ray=Jig::AimAt(HUD,Frame,Pointer);
        if (!Ray)
        {
            UE_LOG(LogTemp,Warning,TEXT("Workshop reticle could not project into the board"));
            return false;
        }
        auto* PC=HUD.GetOwningPlayerController();
        const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",FMath::Max(9,FMath::RoundToInt(13*Unit)));
        auto Label=[&](double X,double Y,const FString& Text,FLinearColor Tint){
            FCanvasTextItem Caption(FVector2D(X,Y),FText::FromString(Text),Font,Tint);
            Caption.Font=GEngine->GetMediumFont();
            Caption.bCentreX=Caption.bCentreY=true;
            Surface.DrawItem(Caption);
        };
        // The camera faces the board. Test the proposed centre once. The
        // host tests endpoints and final clearance independently on submit.
        auto Visible=[&](FVector A,FVector B){
            if (A!=B) return true;
            const auto Local=Frame.InverseTransformPosition(A);
            return Hand.Moving() ? H.Clear({Local.X,Local.Y,Local.Z},Hand.Moving()) :
                H.Clear({Local.X,Local.Y,Local.Z});
        };
        Bench::Reply DriveGate,UndoGate;
        H.ReadRail(S.Seen,DriveGate,UndoGate);
        const auto* ChargeCue=IdleTool() && S.Installed.Wires==6 &&
            DriveGate.Status==Bench::Result::Available && DriveHandle(S) ?
            Jig::EmptyPackHint(S,Pad) : nullptr;
        FString Help;
        const FString Accept=Pad ? TEXT("A") : TEXT("Click");
        const FString Cancel=Pad ? TEXT("B cancel") : TEXT("Esc cancel");
        if (Mode==Tool::Part)
        {
            static const TCHAR* Axes[]={TEXT("depth"),TEXT("yaw"),TEXT("tilt"),TEXT("spin"),TEXT("size"),
                TEXT("module"),TEXT("grid"),TEXT("angles"),TEXT("surface"),TEXT("snap"),TEXT("target")};
            const bool Bypass=Pull.Released() ? DropFree : FSlateApplication::Get().GetModifierKeys().IsControlDown();
            Hand.Aim(S,H,*Ray,Bypass);
            const auto Controls=FString::Printf(TEXT("%s place    %s %s    %s    %s"),
                Pull.Dragging() ? TEXT("Release to") : *Accept,
                Pad ? TEXT("LB/RB") : TEXT("Wheel"),Axes[int(Axis)],Pad ? TEXT("Y axis") : TEXT("Tab axis    Shift fine"),*Cancel);
            PlacementFailure.Reset();
            Shown=Jig::DrawStock(HUD,Surface,Frame,S,Hand,H,Visible,Controls,PlacementFailure);
            const auto Stock=Hand.Settings().Raw.Type;
            if (Guiding && Stock==Jig::Kind::Bearing && Hand.GuidedBearing())
                Help=Pad ? TEXT("Aim 60 cm left of the motor for the output shaft") :
                    TEXT("Aim 60 cm left of the motor for the output shaft     Hold Ctrl to place freely");
            else if (Guiding && Stock==Jig::Kind::Gear)
                Help=Pad ? TEXT("Y   Choose size or depth    LB / RB   Adjust    Toggle snap to mesh") :
                    TEXT("Tab to size    Wheel changes teeth    Alt + wheel for depth    M twice to re-align");
            else if (Stock==Jig::Kind::Drum)
                Help=TEXT("Seat on the driven shaft    Smaller radius trades speed for pull");
            else if (Stock==Jig::Kind::Load)
                Help=TEXT("Hang below a drum edge    Right for direct drive, left after one gear pair");
            else if (Stock==Jig::Kind::Limit)
                Help=TEXT("Top stop above load     Bed stop level with base, 22 cm right");
            else if (!Bypass && Stock==Jig::Kind::Motor)
                Help=Pad ? TEXT("Fit a bearing, then a separate shaft     Swap leads to reverse") :
                    TEXT("Fit a bearing, then a separate shaft    PgUp / PgDn   Depth    Swap leads to reverse");
            else if (!Pad && !Hand.Settings().Raw.PlateDevice())
                Help=Bypass ? TEXT("Free placement     Release Ctrl to restore guides") :
                    TEXT("Depth   Alt + wheel or PgUp / PgDn     Shift   Fine     M   Snap     G   Grid");
            else if (Hand.Settings().Raw.Type==Jig::Kind::Battery && !Hand.Moving())
                Help=TEXT("Starts empty     Use separate charge and load switches");
            else if (Hand.Settings().Raw.PlateDevice())
                Help=TEXT("Place on the board near the generator. Leave room between the posts.");
            else Help=Pad ? TEXT("Y   Choose an adjustment     LB / RB   Change it") :
                TEXT("RMB drag   Orbit     RMB + wheel   Zoom     M   Snap     G   Grid");
            // Keep the guide target visible against the live coordinates in
            // the lower legend. Failure and notice text retain priority.
            if (Guiding && !Hand.Moving() && !Bypass)
            {
                const auto Step=ReadWinch();
                if (Step.Stock==Stock)
                    Help=FString(UTF8_TO_TCHAR(Step.Title))+TEXT("     ")+UTF8_TO_TCHAR(Step.Detail);
            }
        }
        else if (Mode==Tool::Rim)
        {
            if (DetachPath && !DetachCurrent(S))
            {
                DetachPath=DetachWheel=0;
                Say(TEXT("Drive changed. Select the belt again."));
            }
            TArray<Bench::Id,TInlineAllocator<6>> Selected;
            Rims.Show(S,H,[&](const Jig::Part& Part,int){ Selected.Add(Part.Id); });
            PickedRims=Selected.Num();
            const bool Chain=PickedRims && S.Installed.Parts[S.Installed.Index(Selected[0])].Type==Jig::Kind::Sprocket;
            int FreePulleys=0,FreeSprockets=0;
            for (int I=0;I<S.Installed.Count;++I)
            {
                const auto& P=S.Installed.Parts[I];
                if (!P.Wheel() || Selected.Contains(P.Id)) continue;
                const auto Path=Bench::LoopOn(S.Installed,P.Id);
                if (DetachPath && Path!=DetachPath) continue;
                if (PickedRims && (Path || Chain!=(P.Type==Jig::Kind::Sprocket))) continue;
                if (!Path)
                {
                    if (P.Type==Jig::Kind::Pulley) ++FreePulleys;
                    else ++FreeSprockets;
                }
                FVector2D At;
                if (!RimPoint(P,Frame,Ray->Eye,At)) continue;
                Marks.Add(TerminalMark{At,P.Id,-1});
                // Plus for an open groove, minus for an installed drive.
                const auto Tint=DetachPath ? FLinearColor(1.f,.38f,.18f) : Path ? Ink.Ivory : Ink.Brass;
                Jig::Stud(HUD,At.X,At.Y,9*Unit,Ink.Deep);
                HUD.DrawLine(At.X-5*Unit,At.Y,At.X+5*Unit,At.Y,Tint,2*Unit);
                if (!Path) HUD.DrawLine(At.X,At.Y-5*Unit,At.X,At.Y+5*Unit,Tint,2*Unit);
            }
            if (PickedRims) Shown=Jig::DrawRoute(HUD,Surface,Frame,S,Rims,H,Visible);
            const FString UndoPick=Pad ? TEXT("Y   Step back") : TEXT("Backspace   Step back");
            if (DetachPath)
                Help=(Pad ? TEXT("X   Cut loop only     Keep the wheels     ") :
                    TEXT("Enter   Cut loop only     Keep the wheels     "))+Cancel;
            else if (Shown.Sequence)
                Help=(Pad ? TEXT("X   Fit     LB/RB   Length     ") : TEXT("Enter   Fit     Wheel   Length     "))+UndoPick;
            else if (PickedRims)
                Help=(PickedRims>1 ? TEXT("Check route and length     ") :
                    Chain ? TEXT("Choose another sprocket     ") : TEXT("Choose another pulley     "))+UndoPick;
            else if (FreePulleys>=2 || FreeSprockets>=2)
                Help=TEXT("+   Pick two pulleys for a belt or two sprockets for a chain     ")+Cancel;
            else if (S.Installed.Routes)
                Help=TEXT("-   Select a fitted wheel to change its belt or chain     ")+Cancel;
            else Help=TEXT("Place two pulleys or two sprockets first     ")+Cancel;
        }
        else if (Mode==Tool::Lead)
        {
            auto Project=[&](Jig::Vec V,FVector2D& Pixel){
                return PC->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(V.X,V.Y,V.Z)),Pixel,true);
            };
            // One visibility pass per terminal per paint. No reuse across
            // frames, and all picks and commits still check the host directly.
            struct SightCheck
            {
                UWindwardWorkshop& Station;
                struct Entry { Jig::Vec V; bool Clear; };
                TArray<Entry,TInlineAllocator<16>> Seen;
                bool Clear(Jig::Vec V)
                {
                    for (const auto& E:Seen)
                        if (E.V.X==V.X && E.V.Y==V.Y && E.V.Z==V.Z) return E.Clear;
                    const bool Open=Station.Clear(V);
                    Seen.Add(Entry{V,Open});
                    return Open;
                }
                struct Body { Bench::Id Id; bool Open; };
                TArray<Body,TInlineAllocator<4>> Bodies;
                bool Visible(Bench::Id Id)
                {
                    for (const auto& B:Bodies) if (B.Id==Id) return B.Open;
                    const bool Open=Station.Visible(Id);
                    Bodies.Add(Body{Id,Open});
                    return Open;
                }
                Bench::Proposal Preview(Bench::Stamp Stamp,const Bench::Request& Request)
                { return Station.Preview(Stamp,Request); }
                void Cancel(Bench::Token T) { Station.Cancel(T); }
            } Sight{H,{},{}};
            const bool Direct=Pull.Dragging() || LooseLead;
            if (Direct)
            {
                int Pin=-1;
                const auto End=Pointer.Y>=80*Unit ? H.Hit(Ray->Eye,Ray->Direction,Pin) : 0;
                const auto Status=Leads.Follow(S,Sight,End,Pin);
                if (!Leads.Started())
                {
                    ResetTools();
                    Say(TEXT("Connection cancelled"));
                    return true;
                }
                if (Status.Status==Bench::Result::Rejected) Help=UTF8_TO_TCHAR(Status.Detail);
                if (!Leads.Paired() && Leads.Origin())
                {
                    FVector2D Origin;
                    if (Project(*Leads.Origin(),Origin))
                    {
                        const auto Delta=Pointer-Origin;
                        for (int I=0;I<24;I+=2)
                        {
                            const auto A=Origin+Delta*(I/24.),B=Origin+Delta*((I+1)/24.);
                            HUD.DrawLine(A.X,A.Y,B.X,B.Y,Ink.Deep,4*Unit);
                            HUD.DrawLine(A.X,A.Y,B.X,B.Y,Ink.Brass,2*Unit);
                        }
                    }
                }
            }
            const auto* Trial=Leads.Show(S,Sight,*Ray,[&](Jig::Vec A,Jig::Vec B,Jig::Trace Style){
                FVector2D U,V;
                if (Project(A,U) && Project(B,V))
                    HUD.DrawLine(U.X,U.Y,V.X,V.Y,Style==Jig::Trace::Blocked ?
                        FLinearColor(1,.34f,.2f) : Ink.Brass,2*Unit);
            });
            if (Trial)
            {
                int Segments=0;
                if (Jig::Draw(HUD,Frame,S,S.Seen,*Trial,[&](FVector,FVector){++Segments;return true;}) &&
                    Segments && Trial->State.Status==Bench::Result::Preview) Shown=Trial->Key;
            }
            else
            {
                for (int I=0;I<S.Installed.Count;++I)
                {
                    const auto& Part=S.Installed.Parts[I];
                    if (!Part.Terminal()) continue;
                    for (int N=0;N<2;++N)
                    {
                        FVector2D Pixel;
                        const auto V=Part.Post(N);
                        if (!Project(V,Pixel) || !Sight.Clear(V)) continue;
                        Marks.Add(TerminalMark{Pixel,Part.Id,N});
                        const bool Origin=Leads.IsSource(Part.Id,N);
                        const auto Tint=Origin ? Ink.Brass : Ink.Ivory;
                        const double Radius=(Origin ? 7. : 4.5)*Unit;
                        for (int Side=0;Side<4;++Side)
                        {
                            const double A=Side*HALF_PI,B=A+HALF_PI;
                            const auto U=Pixel+FVector2D(FMath::Cos(A),FMath::Sin(A))*Radius;
                            const auto V2=Pixel+FVector2D(FMath::Cos(B),FMath::Sin(B))*Radius;
                            HUD.DrawLine(U.X,U.Y,V2.X,V2.Y,Ink.Deep,3.4f*Unit);
                            HUD.DrawLine(U.X,U.Y,V2.X,V2.Y,Tint,1.5f*Unit);
                        }
                    }
                }
            }
            if (Direct)
            {
                if (Trial && Shown.Sequence)
                    Help=Pull.Dragging() ? TEXT("Release to connect     Esc cancels") : TEXT("Select to connect     Esc cancels");
                else if (Help.IsEmpty()) Help=TEXT("Choose another post     Esc cancels");
            }
            else if (Trial && Trial->CableM)
                Help=FString::Printf(TEXT("%.2f m    %s to fit wire     %s"),*Trial->CableM,*Accept,*Cancel);
            else if (Leads.Started()) Help=TEXT("Choose the other end     ")+Cancel;
            else
            {
                Help=Pad ? TEXT("Choose a post     A on crank to run     B finish") :
                    TEXT("Choose a post      C   Crank      Esc   Finish wiring");
                // Give the starter circuit a next step only while its
                // three devices are unambiguous. Never force that route.
                const auto Hint=ReadLead();
                if (Hint)
                {
                    Help=FString(UTF8_TO_TCHAR(Hint->Text))+TEXT("      ")+Cancel;
                    for (const auto& Mark:Marks)
                        if (Hint->Pair.Uses(Mark.Item,Mark.Pin))
                            Jig::Stud(HUD,Mark.Pixel.X,Mark.Pixel.Y,2.5*Unit,Ink.Brass);
                }
                else if (Guiding && DualStops)
                {
                    const auto Step=ReadWinch();
                    Help=(Pad ? FString(TEXT("B   Finish wiring     ")) : FString(TEXT("Esc   Finish wiring     ")))+
                        UTF8_TO_TCHAR(Step.Title);
                }
                else if (ChargeCue) Help=Pad ? TEXT("B   Finish wiring to charge the battery") :
                    TEXT("Esc   Finish wiring to charge the battery");
            }
        }
        else if (Mode==Tool::Remove) Help=TEXT("Point at a part to see what will be removed     ")+Cancel;
        else
        {
            if (PointerMoved && !HeldKey.IsValid() && Jig::PartsTray::Available(S))
            {
                const int Slot=Jig::TrayLayout::Fit(Width,Height,Ink.Scale).Hit(Pointer.X,Pointer.Y);
                if (Slot>=0) Tray.Select(Slot);
            }
            Bar=Jig::DrawTray(HUD,Surface,S,Tray,Pad ? TEXT("LB / RB choose    X lift    Right stick aim") :
                TEXT("RMB drag   Orbit     Wheel   Zoom     MMB   Pan     Home   Reset"));
            if (!S.Installed.Count)
                Help=Pad ? TEXT("Choose Starter for a working drive or pick a part below") :
                    TEXT("S   Fit starter drive      or choose a part below");
            else if (S.Turning)
                Help=Pad ? TEXT("Select the switch to toggle power. Select Brake to stop.") :
                    TEXT("Click the switch to toggle power     C   Brake before editing");
            else if (Jig::HasBattery(S.Installed))
            {
                const auto BatteryGuide=Jig::BatteryHint(S.Installed);
                if (BatteryGuide)
                {
                    Help=Pad ? TEXT("Select Wire     ") : TEXT("W   Wire     ");
                    Help+=UTF8_TO_TCHAR(BatteryGuide->Text);
                }
                else if (ChargeCue) Help=UTF8_TO_TCHAR(ChargeCue);
                else if (!S.Installed.Wires)
                    Help=TEXT("Use separate switches for charging and running the load");
                else if (Jig::BatterySupplying(S))
                    Help=TEXT("Open the load switch to stop drawing power");
                else Help=TEXT("Point at the battery to check stored energy and current");
            }
            else if (!DriveHandle(S)) Help=TEXT("Fit a hand crank to a supported shaft");
            else if (!S.Installed.Wires && Jig::HasMotor(S.Installed))
            {
                const auto Hint=Jig::StarterHint(S.Installed);
                Help=Pad ? TEXT("Select Wire     ") : TEXT("W   Wire     ");
                Help+=Hint ? UTF8_TO_TCHAR(Hint->Text) : TEXT("Connect motor posts to a generator through a switch");
            }
            else if (!S.Installed.Wires)
                Help=Pad ? TEXT("Select the crank to turn it. Fit a switch and lamp for light.") :
                    TEXT("C   Turn crank      Add a switch and lamp      W   Wire posts");
            else Help=Pad ? TEXT("Select Wire to connect posts or the crank to run") :
                TEXT("W   Wire      C   Crank      Del   Remove part      U   Undo");
        }
        if (Pull.Released())
        {
            // Reject drops on the toolbar, the placement legend or outside
            // the board. Release never acts on a re-acquired endpoint.
            if (Pointer.Y<80*Unit || (Mode==Tool::Part && Pointer.Y>Height-98*Unit) ||
                !HasMouseCapture() || !Current() || !DropRay ||
                (DropRay->Eye-Ray->Eye).Norm()>.01 || (DropRay->Direction-Ray->Direction).Norm()>1.e-6)
                Shown={};
            FinishPull(Displayed);
            return true;
        }
        if (PointerMoved) { WireCycle=0; SelectedWire=0; }
        Hover=AtPointer();
        // Wind or an edit can reorder the host's nearest-first list.
        // Never reuse a rank for a different wire under a stationary cursor.
        if (SelectedWire && (!OnWire(Hover.Op) || Hover.Item!=SelectedWire))
        {
            Hover={};
            Help=Pad ? TEXT("Wire moved. Aim again with the right stick.") :
                TEXT("Wire moved. Move the pointer to select again.");
        }
        else if (OnWire(Hover.Op))
        {
            SelectedWire=Hover.Item;
            if (DrawConductor(HUD,Surface,Ink,Frame,S,Help)) WireCycle%=Hover.Index;
            else
            {
                Hover={};
                Help=TEXT("Wire changed. Point at it again.");
            }
        }
        else WireCycle=0;
        if (Mode==Tool::Rim && Hover.Op==Action::Pick && Hover.Item && !DetachPath)
        {
            const int Slot=S.Installed.Index(Hover.Item);
            if (Slot>=0 && S.Installed.Parts[Slot].Wheel())
            {
                const bool Pulley=S.Installed.Parts[Slot].Type==Jig::Kind::Pulley;
                if (Bench::LoopOn(S.Installed,Hover.Item))
                    Help=PickedRims ? TEXT("Wheel in use. Choose a free wheel.") :
                        Accept+(Pulley ? TEXT("   Select installed belt") : TEXT("   Select installed chain"));
                else if (!PickedRims)
                    Help=Accept+(Pulley ? TEXT("   Start belt here") : TEXT("   Start chain here"));
            }
        }
        const bool DeleteAim=Hover.Op==Action::Dismantle && Hover.Item!=0;
        if (Hover.Item && (DeleteAim || (Mode==Tool::Inspect && (Hover.Op==Action::Pick || Hover.Op==Action::Crank))))
        {
            const auto Selected=S.Inspect(Hover.Item);
            const auto& P=Selected.Shape;
            const auto Tint=DeleteAim ? FLinearColor(1.f,.34f,.16f) : Ink.Brass;
            auto ScreenAt=[&](Jig::Vec V,FVector2D& At){
                return PC->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(V.X,V.Y,V.Z)),At,true);
            };
            FVector2D Mid,Edge;
            if (ScreenAt(P.Pos,Mid) && ScreenAt(P.Pos+P.Side()*P.Outside(),Edge))
            {
                const double Size=FMath::Max(12.*Unit,(Mid-Edge).Size()+4.*Unit);
                for (int Corner=0;Corner<4;++Corner)
                {
                    const FVector2D D(Corner&1 ? 1. : -1.,Corner&2 ? 1. : -1.);
                    const auto Point=Mid+D*Size;
                    HUD.DrawLine(Point.X,Point.Y,Point.X-D.X*7*Unit,Point.Y,Tint,2*Unit);
                    HUD.DrawLine(Point.X,Point.Y,Point.X,Point.Y-D.Y*7*Unit,Tint,2*Unit);
                }
            }
            if (DeleteAim)
            {
                const FString Title=UTF8_TO_TCHAR(Jig::Name(P.Type));
                Help=FString::Printf(TEXT("%s   Remove %s%s     %s"),
                    *Accept,*Title,*Attachments(S,Hover.Item),*Cancel);
                if (P.Type==Jig::Kind::Battery)
                {
                    const auto Gate=H.CanRemove(S.Seen,Hover.Item);
                    if (Gate.Status!=Bench::Result::Available)
                        Help=FString(UTF8_TO_TCHAR(Gate.Detail))+TEXT("     ")+Cancel;
                }
                for (int I=0;I<S.Installed.Wires;++I)
                {
                    const auto& W=S.Installed.Cables[I];
                    if (W.A!=P.Id && W.B!=P.Id) continue;
                    const auto Far=W.A==P.Id ? W.B : W.A;
                    const auto& Other=S.Installed.Parts[S.Installed.Index(Far)];
                    FVector2D End;
                    if (ScreenAt(Other.Post(W.A==P.Id ? W.To : W.From),End))
                        HUD.DrawRect(Tint,End.X-3*Unit,End.Y-3*Unit,6*Unit,6*Unit);
                }
            }
        }
        if ((Mode==Tool::Lead || Mode==Tool::Inspect) &&
            Hover.Op==Action::Pick && Hover.Item && Hover.Index>=0)
        {
            const auto Pick=S.Inspect(Hover.Item);
            const auto& P=Pick.Shape;
            const auto& Ports=Pick.Sockets;
            for (int I=0;I<Ports.Count;++I)
            {
                const auto& Port=Ports.Items[I];
                if (Port.Type!=Bench::PortKind::Post || Port.Pin!=Hover.Index) continue;
                FString Title=UTF8_TO_TCHAR(Jig::Name(P.Type));
                if (P.Type==Jig::Kind::Limit) Title=P.BedRoller() ? TEXT("Bed limit") : TEXT("Top limit");
                if (Guiding && P.Type==Jig::Kind::Switch && DualStops)
                {
                    ReadWinch();
                    if (const char* Role=MotorPath.Role(P.Id)) Title=Marked(UTF8_TO_TCHAR(Role));
                }
                Help=FString::Printf(TEXT("%s   %s     %d %s     %s"),*Title,
                    P.Type==Jig::Kind::Limit ? (Port.Pin ? TEXT("1") : TEXT("0")) : (Port.Pin ? TEXT("-") : TEXT("+")),
                    Port.Attached,Port.Attached==1 ? TEXT("wire") : TEXT("wires"),
                    Leads.Started() ? TEXT("Choose end") : TEXT("Start wire"));
                if (const auto Hint=ReadLead(); Hint && Hint->Pair.Uses(Hover.Item,Hover.Index) && !Leads.Started())
                    Help+=TEXT("     Suggested connection");
            }
        }
        if (Mode==Tool::Inspect && S.Turning && Hover.Item && !SelectedWire)
        {
            const int ControlSlot=S.Installed.Index(Hover.Item);
            if (ControlSlot>=0 && (Hover.Op==Action::Crank ||
                (Hover.Op==Action::Pick && Hover.Index<0 && S.Installed.Parts[ControlSlot].Type==Jig::Kind::Switch)))
                if (const auto* LiveMotor=Jig::ControlMotorReading(S))
                    Jig::DrawMotor(HUD,Surface,Ink,*LiveMotor,Pointer.Y,Bar.Cell ? Bar.Top : Height,Unit);
        }
        if ((Mode==Tool::Inspect || (Mode==Tool::Lead && !Leads.Started())) && Hover.Op==Action::Crank)
        {
            if (!DriveHandle(S)) Help=TEXT("Choose Starter on an empty bench or fit a crank to a shaft");
            else if (DriveGate.Status!=Bench::Result::Available) Help=UTF8_TO_TCHAR(DriveGate.Detail);
            else if (S.Turning) Help=Pad ? TEXT("A   Brake the drive") : TEXT("Click or tap C to brake");
            else Help=Pad ? TEXT("A   Start turning the crank") : TEXT("Click or tap C once to turn the crank");
        }
        else if (Hover.Op==Action::Pick && Hover.Item && Mode==Tool::Inspect && Hover.Index<0)
        {
            if (const auto* Hoist=Jig::HoistReading(S,Hover.Item))
            {
                const auto& Body=S.Installed.Parts[S.Installed.Index(Hover.Item)];
                Jig::DrawHoist(HUD,Surface,Ink,Body,*Hoist,Pointer.Y,Bar.Cell ? Bar.Top : Height,Unit);
                Help=UTF8_TO_TCHAR(Jig::Name(Body.Type));
            }
            else if (const auto* Cell=Jig::BatteryReading(S,Hover.Item))
            {
                Jig::DrawBattery(HUD,Surface,Ink,*Cell,Pointer.Y,Bar.Cell ? Bar.Top : Height,Unit);
                Help=FString::Printf(TEXT("Battery limits    %.1f A in    %.1f A out"),
                    Jig::Copper::PackDC::ChargeA,Jig::Copper::PackDC::DischargeA);
            }
            else if (const auto* Motor=Jig::MotorReading(S,Hover.Item))
            {
                Jig::DrawMotor(HUD,Surface,Ink,*Motor,Pointer.Y,Bar.Cell ? Bar.Top : Height,Unit);
                Help=TEXT("DC motor");
            }
            else Help=Jig::Readings(S,Hover.Item);
            const int I=S.Installed.Index(Hover.Item);
            if (I>=0 && S.Installed.Parts[I].Type==Jig::Kind::Switch)
            {
                if (Guiding && DualStops)
                {
                    const auto Cue=ReadWinch();
                    if (const char* Role=MotorPath.Role(Hover.Item))
                        Help=Marked(UTF8_TO_TCHAR(Role))+(S.Installed.Parts[I].Closed ? TEXT("    Closed") : TEXT("    Open"));
                    if (Cue.SwitchToOpen==Hover.Item)
                        Help+=Pad ? TEXT("     A   Open switch") : TEXT("     Click to open switch");
                    else Help+=Pad ? TEXT("     A   Toggle") : TEXT("     Click to toggle");
                }
                else Help+=Pad ? TEXT("     A   Toggle") : TEXT("     Click to toggle");
                if (Guiding && S.Installed.Parts[I].Closed && !DualStops)
                {
                    const auto Cue=ReadWinch();
                    if (Cue.SwitchToOpen==Hover.Item)
                        Help=FString(UTF8_TO_TCHAR(Cue.Title))+(Pad ? TEXT("     A   Open switch") :
                            TEXT("     Click to open switch"));
                }
            }
            const bool ProtectedPack=I>=0 && S.Installed.Parts[I].Type==Jig::Kind::Battery &&
                S.BySlot[I].Owner==Hover.Item && S.BySlot[I].StoredJ && *S.BySlot[I].StoredJ>0.;
            if (ProtectedPack) Help+=TEXT("     Discharge before removal");
            else if (!Pad && S.Write.Status==Bench::Result::Available)
            {
                if (I>=0 && S.Installed.Parts[I].Wheel())
                    Help+=TEXT("     R   Belt tool");
                Help+=TEXT("     Del   Remove")+Attachments(S,Hover.Item);
            }
        }
        if (Mode==Tool::Inspect && !Pad && S.Write.Status==Bench::Result::Available)
        {
            if (Hover.Op==Action::Lift) Help=TEXT("Drag onto the board     Click to pick up");
            else if (Hover.Op==Action::Pick && Hover.Item && Hover.Index>=0)
                Help+=TEXT("     Drag to connect");
            else if ((Hover.Op==Action::Pick || Hover.Op==Action::Crank) && Hover.Item)
                Help+=TEXT("     Drag to move");
            else if (!Hover.Item && Hover.Op!=Action::Crank && !SelectedWire && S.Installed.Count && !Jig::HasBattery(S.Installed))
                Help=TEXT("Drag a part or post      V   Pick up      Ctrl+Z   Undo      Ctrl+Y   Redo");
        }
        if (Mode==Tool::Inspect && Pad && Hover.Item && !OnWire(Hover.Op) && S.Write.Status==Bench::Result::Available)
            Help+=TEXT("     Y   Lift");
        static const TCHAR* Titles[]={TEXT("Starter"),TEXT("Wire"),TEXT("Belt/chain"),TEXT("Crank"),TEXT("Undo"),
            TEXT("Remove"),TEXT("Confirm"),TEXT("Leave")};
        static const TCHAR* Keys[]={TEXT("S"),TEXT("W"),TEXT("R"),TEXT("C"),TEXT("U"),TEXT("Del"),TEXT("Enter"),TEXT("F10")};
        // A short tool rail, then one separate, context-sized instruction.
        // Keep the field visible on both sides, including at ultrawide ratios.
        const double Midpoint=Width*.5;
        const double Half=Buttons*.5*ToolWidth*Unit;
        Jig::Inlay(HUD,Ink,Midpoint,5*Unit,Half,41*Unit,Unit);
        for (int I=0;I<Buttons;++I)
        {
            const auto Op=Action(int(Action::Starter)+I);
            const double X=Midpoint+(I-3.5)*ToolWidth*Unit;
            const bool Hot=Pointer.Y<48*Unit && FMath::Abs(Pointer.X-X)<ToolWidth*.5*Unit;
            const bool On=(Op==Action::Crank && S.Turning) || (Mode==Tool::Lead && Op==Action::Lead) ||
                (Mode==Tool::Rim && Op==Action::Rim) || (Mode==Tool::Remove && Op==Action::Remove) ||
                (Op==Action::Confirm && (Shown.Sequence || DetachPath));
            const bool Dim=(Op==Action::Starter && S.Installed.Count) ||
                (Op==Action::Crank && DriveGate.Status!=Bench::Result::Available) ||
                (Op==Action::Confirm && !IdleTool() && !Shown.Sequence && !DetachPath) ||
                (Op==Action::Undo && UndoGate.Status!=Bench::Result::Available) ||
                ((S.Turning || S.Write.Status!=Bench::Result::Available) &&
                    Op!=Action::Crank && Op!=Action::Leave);
            if (I)
            {
                const double Divider=X-.5*ToolWidth*Unit;
                HUD.DrawLine(Divider,18*Unit,Divider,33*Unit,Ink.Brass.CopyWithNewOpacity(.42f),Unit);
            }
            if (!Dim && (Hot || On))
            {
                const auto Accent=Op==Action::Remove ? FLinearColor(1.f,.38f,.18f) : Ink.Brass;
                HUD.DrawRect(Ink.Pine,X-51*Unit,9*Unit,102*Unit,33*Unit);
                HUD.DrawLine(X-34*Unit,43*Unit,X+34*Unit,43*Unit,Accent,2*Unit);
                Jig::Stud(HUD,X,43*Unit,3.5*Unit,Accent);
            }
            const TCHAR* CaptionText=Op==Action::Crank && S.Turning ? TEXT("Brake") :
                Op==Action::Confirm && Mode==Tool::Inspect ? TEXT("Pick") : Titles[I];
            const TCHAR* KeyText=Keys[I];
#if WII_HAS_REFIT
            if (IdleTool() && Op==Action::Confirm)
            {
                CaptionText=Pad ? TEXT("Refit reel") : TEXT("Refit");
                KeyText=TEXT("F");
            }
#endif
            const auto Shade=Dim ? Ink.Mist.CopyWithNewOpacity(.58f) : Hot || On ? Ink.Brass : Ink.Ivory;
            if (!Pad)
            {
                const double KeyWidth=I==6 && !IdleTool() ? 19. : I==5 || I==7 ? 13. : 8.;
                const double KeyX=X-(47.-KeyWidth)*Unit;
                HUD.DrawRect(Ink.Deep,KeyX-KeyWidth*Unit,16*Unit,KeyWidth*2*Unit,19*Unit);
                FCanvasTextItem KeyLabel(FVector2D(KeyX,25*Unit),FText::FromString(KeyText),
                    FCoreStyle::GetDefaultFontStyle("Bold",FMath::Max(8,FMath::RoundToInt(9*Unit))),Dim ? Shade : Ink.Brass);
                KeyLabel.Font=GEngine->GetMediumFont();
                KeyLabel.bCentreX=KeyLabel.bCentreY=true;
                Surface.DrawItem(KeyLabel);
            }
            Label(X+(Pad ? 0 : I==6 && Mode!=Tool::Inspect ? 19 : I==5 || I==7 ? 13 : 9)*Unit,25*Unit,
                I==6 && Mode!=Tool::Inspect ? (DetachPath ? TEXT("Cut") : TEXT("Fit")) : CaptionText,Shade);
        }
        if (IdleTool() && !Pull.Held() && Hover.Op==Action::Pick && Hover.Item && Hover.Index>=0)
            Help+=Pad ? TEXT("    LS   Meter") : TEXT("    P   Meter");
        if (Pad && Resolve(EKeys::Gamepad_RightThumbstick).Op==Action::Redo)
            Help+=TEXT("     RS   Redo");
        const bool Notice=Now<Until;
        const bool GuideVisible=Mode==Tool::Inspect;
        auto FitLabel=[&](FCanvasTextItem& Item,const FString& Text,float Space){
            float TextWidth=0.f,TextHeight=0.f;
            // Use the same UFont for construction, measurement and paint.
            // A Slate style passed to the constructor overrides Item.Font.
            HUD.GetTextSize(Text,TextWidth,TextHeight,GEngine->GetMediumFont(),1.f);
            const float ScaleBy=FMath::Min(Space*Unit/FMath::Max(TextWidth,1.f),
                18.f*Unit/FMath::Max(TextHeight,1.f));
            Item.Scale=FVector2D(ScaleBy,ScaleBy);
            Item.bCentreX=Item.bCentreY=true;
            return TextWidth*ScaleBy;
        };
        if (DualStops && GuideVisible && !Pull.Held() && !SelectedWire && !DeleteAim)
        {
            ReadWinch();
            // Project anew after orbit or zoom. Reserve the tool rail, both
            // instrument positions and the tray. If crowded, retain hover text.
            FVector2D Centres[4]{},Placed[4]{};
            bool LeverVisible[4]{};
            int Used=0;
            const double FloorY=(Bar.Cell ? Bar.Top : Height)-72.*Unit;
            const double MinY=(Pointer.Y<.5*(Bar.Cell ? Bar.Top : Height) ? 90. : 148.)*Unit;
            for (int I=0;I<4;++I)
            {
                const auto Id=MotorPath.Switch[I];
                const int Slot=Id ? S.Installed.Index(Id) : -1;
                if (Slot<0) continue;
                const auto P=S.Installed.Parts[Slot].Pos;
                LeverVisible[I]=PC->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(P.X,P.Y,P.Z)),Centres[I],true)
                    && Centres[I].X>=0. && Centres[I].X<Width && Centres[I].Y>=78.*Unit &&
                    Centres[I].Y<(Bar.Cell ? Bar.Top : Height) && H.Visible(Id);
            }
            constexpr double Offsets[][2]={{0.,-29.},{0.,29.},{-30.,0.},{30.,0.},{-23.,-23.},{23.,-23.}};
            for (int I=0;I<4;++I)
            {
                if (!LeverVisible[I]) continue;
                const auto At=Centres[I];
                const auto Tint=MotorPath.Switch[I]==Hover.Item ? Ink.Brass : Ink.Ivory;
                for (const auto& O:Offsets)
                {
                    const FVector2D Pos=At+FVector2D(O[0],O[1])*Unit;
                    if (Pos.X<13.*Unit || Pos.X>Width-13.*Unit || Pos.Y<MinY || Pos.Y>FloorY ||
                        (Pointer-Pos).Size()<16.*Unit) continue;
                    bool Clear=true;
                    for (int J=0;J<4;++J)
                        if (J!=I && LeverVisible[J] && (Centres[J]-Pos).Size()<31.*Unit) Clear=false;
                    for (int J=0;J<Used;++J)
                        if ((Placed[J]-Pos).Size()<30.*Unit) Clear=false;
                    if (!Clear) continue;
                    Placed[Used++]=Pos;
                    const auto Stem=At+(Pos-At)*.39;
                    HUD.DrawLine(Stem.X,Stem.Y,Pos.X,Pos.Y,Tint,1.5f*Unit);
                    HUD.DrawRect(Ink.Deep,Pos.X-11.*Unit,Pos.Y-11.*Unit,22.*Unit,22.*Unit);
                    const FString LeverText(Tags[I]);
                    FCanvasTextItem Badge(Pos,FText::FromString(LeverText),GEngine->GetMediumFont(),Tint);
                    FitLabel(Badge,LeverText,17.f);
                    Surface.DrawItem(Badge);
                    break;
                }
            }
        }
        if (GuideVisible)
        {
            const double LeftX=Midpoint-390.*Unit;
            HUD.DrawRect(Hover.Op==Action::CableSection ? Ink.Pine : Ink.Deep,LeftX-60.*Unit,51.*Unit,120.*Unit,26.*Unit);
            const FString CableTitle=TEXT("Cable design");
            FCanvasTextItem CableButton(FVector2D(LeftX,64.*Unit),FText::FromString(CableTitle),GEngine->GetMediumFont(),Ink.Brass);
            FitLabel(CableButton,CableTitle,108.f);
            Surface.DrawItem(CableButton);
            const double GroundCentre=Midpoint+GroundX*Unit;
            HUD.DrawRect(Hover.Op==Action::GroundRig ? Ink.Pine : Ink.Deep,
                GroundCentre-60.*Unit,51.*Unit,120.*Unit,26.*Unit);
            const FString GroundTitle=TEXT("Ground rig");
            FCanvasTextItem GroundButton(FVector2D(GroundCentre,64.*Unit),FText::FromString(GroundTitle),
                GEngine->GetMediumFont(),Ink.Brass);
            FitLabel(GroundButton,GroundTitle,108.f);
            Surface.DrawItem(GroundButton);
            if (Hover.Op==Action::GroundRig && !S.Turning && !S.Overcurrent && !S.Overload)
                Help=TEXT("Leave the board to place a crank, generator, switch or lamp");
            const FString Title=Guiding ? TEXT("Hide guide") : TEXT("Winch guide");
            const double X=Midpoint+390.*Unit;
            HUD.DrawRect(Guiding || Hover.Op==Action::Guide ? Ink.Pine : Ink.Deep,X-60.*Unit,51.*Unit,120.*Unit,26.*Unit);
            FCanvasTextItem Button(FVector2D(X,64.*Unit),FText::FromString(Title),GEngine->GetMediumFont(),Ink.Brass);
            FitLabel(Button,Title,108.f);
            Surface.DrawItem(Button);
            if (Guiding && !Notice && !Hover.Item && !SelectedWire && !Pull.Held() &&
                (Hover.Op==Action::None || Hover.Op==Action::Guide || Hover.Op==Action::Lift))
            {
                const auto Step=ReadWinch();
                // Leave status and denials intact. Suppress unrelated starter
                // hints while the guide is explicitly teaching a different rig.
                if (Hover.Op!=Action::Lift && !S.Overcurrent && !S.Overload && !ChargeCue)
                    Help=Pad ? TEXT("Right stick   Aim      A   Select      Point at a part to inspect") :
                        TEXT("Point at a part to inspect     W   Wire     C   Crank / brake");
                Jig::InstrumentRows(HUD,Surface,Ink,Pointer.Y,Bar.Cell ? Bar.Top : Height,Unit,
                    Marked(UTF8_TO_TCHAR(Step.Title)),Marked(UTF8_TO_TCHAR(Step.Detail)));
                if (Step.Stock && Bar.Cell && Jig::PartsTray::Available(S))
                    for (int I=0;I<Bar.Count;++I)
                        if (Bench::Catalog[I]==*Step.Stock)
                            Jig::Stud(HUD,Bar.Left+(I+.5)*Bar.Cell,Bar.Top,4.*Unit,Ink.Brass);
            }
        }
        const auto& Prompt=Notice ? Note : Help;
        if (!Prompt.IsEmpty())
        {
            const double Centre=Midpoint+(GuideVisible ? 64.*Unit : 0.);
            FCanvasTextItem Hint(FVector2D(Centre,64*Unit),FText::FromString(Prompt),GEngine->GetMediumFont(),
                Notice || DeleteAim ? Ink.Brass : Ink.Ivory);
            const double Span=.5*FitLabel(Hint,Prompt,GuideVisible ? 484.f : 876.f)+20.*Unit;
            HUD.DrawRect(Ink.Deep.CopyWithNewOpacity(.94f),Centre-Span,51*Unit,2*Span,26*Unit);
            for (int Side:{-1,1}) Jig::Stud(HUD,Centre+Side*(Span-8*Unit),64*Unit,2.4*Unit,Ink.Brass);
            Surface.DrawItem(Hint);
        }
        for (int I=0;I<4;++I)
        {
            const FVector2D Axis2D=FVector2D(I==0 ? 1 : I==1 ? -1 : 0,I==2 ? 1 : I==3 ? -1 : 0);
            const double Gap=Mode==Tool::Part ? 9. : 3.;
            const auto A=Pointer+Axis2D*(Gap*Unit),B=Pointer+Axis2D*((Gap+9.)*Unit);
            HUD.DrawLine(A.X,A.Y,B.X,B.Y,Ink.Deep,4*Unit);
            HUD.DrawLine(A.X,A.Y,B.X,B.Y,DeleteAim ? FLinearColor(1.f,.38f,.18f) : Hover.Item ? Ink.Brass : Ink.Ivory,2*Unit);
        }
        Ready=true;
        MoveView(*Ray);
        return true;
    }
};
}

#if WITH_EDITOR
bool AWayfinderHUD::ReviewWorkshop(const FString& Command)
{
    if (Command==TEXT("BenchOpen")) { OpenFieldMenu(); return Menu.IsValid(); }
    if (Command==TEXT("BenchFrame"))
    {
        FScreenshotRequest::RequestScreenshot(true);
        return true;
    }
    auto Tap=[](FKey Key){
        auto& Slate=FSlateApplication::Get();
        const FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
        const bool Handled=Slate.ProcessKeyDownEvent(Event);
        Slate.ProcessKeyUpEvent(Event);
        return Handled;
    };
    if (Command==TEXT("BenchEnter") && Menu && Menu->Page==EFieldPage::Home)
    {
        for (int I=0;Menu && I<Menu->Rows.Num();++I)
        {
            if (Menu->Rows.IsValidIndex(Menu->Focus) && Menu->Rows[Menu->Focus].Label==TEXT("Workshop"))
                return Tap(EKeys::Enter);
            if (!Tap(EKeys::Down)) return false;
        }
        return false;
    }
#include "WorkshopFieldReview.inl"
#if UE_BUILD_DEVELOPMENT
#include "CableSectionReview.inl"
#include "../../../../Tests/Ingenuity/Cutter169.inl"
#endif
    if (!Workshop || !Workshop->HasKeyboardFocus()) return false;
    if (Command==TEXT("BenchProbe")) return Tap(EKeys::P);
    if (Command==TEXT("BenchSwapProbe")) return Tap(EKeys::Tab);
    if (Command==TEXT("BenchLiftProbe")) return Tap(EKeys::BackSpace);
    if (Command==TEXT("BenchRefit")) return Tap(EKeys::F);
    if (Command==TEXT("BenchLoad")) return Tap(EKeys::T);
    if (Command==TEXT("BenchPlate")) return Tap(EKeys::O);
    if (Command==TEXT("BenchGears")) return Tap(EKeys::One);
    if (Command==TEXT("BenchDrum")) return Tap(EKeys::Two);
    if (Command==TEXT("BenchCord")) return Tap(EKeys::Three);
    if (Command==TEXT("BenchBack")) return Tap(EKeys::Escape);
    if (Command==TEXT("BenchHome")) return Tap(EKeys::Home);
    if (Command==TEXT("BenchAxisTab")) return Tap(EKeys::Tab);
    if (Command==TEXT("BenchIncrement")) return Tap(EKeys::E);
    if (Command==TEXT("BenchStarter")) return Tap(EKeys::S);
    if (Command==TEXT("BenchClick")) return Tap(EKeys::Gamepad_FaceButton_Bottom);
    if (Command==TEXT("BenchWire")) return Tap(EKeys::W);
    if (Command==TEXT("BenchBelt")) return Tap(EKeys::R);
    if (Command==TEXT("BenchStepBack")) return Tap(EKeys::BackSpace);
    if (Command==TEXT("BenchDelete")) return Tap(EKeys::Delete);
    if (Command==TEXT("BenchUndo")) return Tap(EKeys::U);
    if (Command==TEXT("BenchThinner") || Command==TEXT("BenchThicker"))
    {
        const FKey Key=Command==TEXT("BenchThinner") ? EKeys::LeftBracket : EKeys::RightBracket;
        const FModifierKeysState Shift(true,false,false,false,false,false,false,false,false);
        auto& Slate=FSlateApplication::Get();
        const bool Pressed=Slate.ProcessKeyDownEvent(FKeyEvent(Key,Shift,0,false,0,0));
        // Release Shift before the bracket. Only the originally chosen edit may run.
        const bool Released=Slate.ProcessKeyUpEvent(FKeyEvent(Key,FModifierKeysState(),0,false,0,0));
        return Pressed && Released;
    }
    if (Command==TEXT("BenchMore")) return Tap(EKeys::RightBracket);
    if (Command==TEXT("BenchLess")) return Tap(EKeys::LeftBracket);
    if (Command==TEXT("BenchPadConflict"))
    {
        const FKeyEvent Event(EKeys::Gamepad_RightThumbstick,
            FModifierKeysState(false,false,true,false,false,false,false,false,false),0,false,0,0);
        const auto& Geo=Workshop->GetCachedGeometry();
        Workshop->OnKeyDown(Geo,Event);
        Workshop->OnKeyUp(Geo,Event);
        return true;
    }
    if (Command==TEXT("BenchPadRedo")) return Tap(EKeys::Gamepad_RightThumbstick);
    if (Command==TEXT("BenchRedo"))
    {
        const FKeyEvent Event(EKeys::Y,FModifierKeysState(false,false,true,false,false,false,false,false,false),0,false,0,0);
        Workshop->OnKeyDown(Workshop->GetCachedGeometry(),Event);
        Workshop->OnKeyUp(Workshop->GetCachedGeometry(),Event);
        return true;
    }
    if (Command==TEXT("BenchConfirm")) return Tap(EKeys::Enter);
    if (Command==TEXT("BenchCrank")) return Tap(EKeys::C);
    if (Command==TEXT("BenchPress") || Command==TEXT("BenchRelease"))
    {
        auto& Slate=FSlateApplication::Get();
        const FKeyEvent Event(EKeys::Gamepad_FaceButton_Bottom,FModifierKeysState(),0,false,0,0);
        return Command==TEXT("BenchPress") ? Slate.ProcessKeyDownEvent(Event) : Slate.ProcessKeyUpEvent(Event);
    }
    if (Command==TEXT("BenchExit")) return Tap(EKeys::F10);
    return Workshop->ReviewAim(Command);
}
#endif

bool AWayfinderHUD::WorkshopOffer(FString& Hint) const
{
    if (!Session || !Session->PC.IsValid() || !GetWorld()) return false;
    auto* H=GetWorld()->GetSubsystem<UWindwardWorkshop>();
    if (!H) return false;
    const auto Gate=H->CanBegin(*Session->PC.Get());
    if (Gate.Status==WayfinderII::Bench::Result::Available)
        Hint=FString::Printf(TEXT("Winch guide on the board. Press %s on foot for a ground rig. Both last for this visit."),
            *Session->PC->KeyLabel(EKeys::Eight));
    else Hint=UTF8_TO_TCHAR(Gate.Detail);
    return true;
}

void AWayfinderHUD::EnterWorkshop()
{
    if (!Menu || !Session || !Session->Solo() || !Session->Island() || !Session->IsReady() ||
        Session->FrontDoor || Workshop || Wheel || ConstructionActive() || CleanView) return;
    auto* H=GetWorld()->GetSubsystem<UWindwardWorkshop>();
    if (!H) return;
    const auto Controller=Session->PC;
    const auto Gate=H->CanBegin(*Controller.Get());
    if (Gate.Status!=WayfinderII::Bench::Result::Available) { Notify(UTF8_TO_TCHAR(Gate.Detail)); return; }
    const auto Subject=TWeakObjectPtr<APawn>(Controller->GetPawn());
    const auto OwnerHUD=Session->HUD;
    const auto Station=TWeakObjectPtr<UWindwardWorkshop>(H);
    const auto WorldId=Session->Island()->WorldId;
    const auto Closed=GFrameCounter;
    const double Deadline=FPlatformTime::Seconds()+.4;
    CloseFieldMenu();
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
        [Controller,OwnerHUD,Subject,WorldId,Station,Closed,Deadline](float){
        if (GFrameCounter==Closed) return true;
        auto* HUD=OwnerHUD.Get();
        auto* PC=Controller.Get();
        auto* Host=Station.Get();
        if (!HUD || !PC || !Host || PC->GetHUD()!=HUD || Host->GetWorld()!=PC->GetWorld() ||
            !Subject.IsValid() || PC->GetPawn()!=Subject.Get() || !HUD->Session || HUD->Session->PC.Get()!=PC ||
            !HUD->Session->Island() || HUD->Session->Island()->WorldId!=WorldId ||
            HUD->Menu || HUD->Wheel || HUD->Workshop || HUD->ConstructionActive() ||
            !HUD->Viewport.IsValid() || !HUD->Player.IsValid() || !FSlateApplication::IsInitialized() ||
            !FSlateApplication::Get().IsActive()) return false;
        auto* View=HUD->Viewport.Get();
        const auto Window=View->GetGameViewportWidget();
        const auto Capture=View->GetMouseCaptureMode();
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview")))
            UE_LOG(LogTemp,Display,TEXT("BENCH_INPUT next=%d active=%d focus=%d mouse=%d ignored=%d paused=%d blocked=%d lock=%d capture=%d"),
                int32(GFrameCounter==Closed+1),int32(FSlateApplication::Get().IsActive()),int32(Window && Window->HasKeyboardFocus()),
                int32(Window && Window->HasMouseCapture()),int32(View->IgnoreInput()),int32(PC->IsPaused()),
                int32(FFieldAccess::Read(*PC).BlocksNewInteraction()),int32(View->GetMouseLockMode()),int32(Capture));
#endif
        if (GFrameCounter!=Closed+1 || FPlatformTime::Seconds()>Deadline || !Window ||
            !Window->HasKeyboardFocus() || !Window->HasMouseCapture() || View->IgnoreInput() ||
            View->GetMouseLockMode()!=EMouseLockMode::LockOnCapture || PC->bShowMouseCursor || PC->IsPaused() ||
            PC->GetGameInstance()->GetLocalPlayers().Num()!=1 || HUD->CleanView ||
            (Capture!=EMouseCaptureMode::CapturePermanently &&
             Capture!=EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown) ||
            FFieldAccess::Read(*PC).BlocksNewInteraction())
        { HUD->Notify(TEXT("Return to the field and try Workshop again.")); return false; }
        const auto Answer=Host->Begin(*PC);
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview")))
            UE_LOG(LogTemp,Display,TEXT("BENCH_BEGIN status=%d detail=%s"),int32(Answer.Status),UTF8_TO_TCHAR(Answer.Detail));
#endif
        if (Answer.Status!=WayfinderII::Bench::Result::Available)
        { HUD->Notify(UTF8_TO_TCHAR(Answer.Detail)); return false; }
        if (!Host->Active(*PC) || !Host->Read().Seen.Binding) { Host->Leave(); return false; }
        HUD->GuideOpen=false;
        HUD->PriorCapture=Capture;
        HUD->PriorLock=View->GetMouseLockMode();
        HUD->HadCursor=PC->bShowMouseCursor;
        SAssignNew(HUD->Workshop,WayfinderII::SWorkshop,HUD,Host);
        View->AddViewportWidgetForPlayer(HUD->Player.Get(),HUD->Workshop.ToSharedRef(),120);
        if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
        PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(HUD->Workshop)
            .SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways));
        return false;
    }));
}

void AWayfinderHUD::DrawWorkshop()
{
    if (Canvas && Workshop->TakeGroundRig() && Session && Session->PC.IsValid() && Session->Island())
    {
        auto* PC=Session->PC.Get();
        FGroundEntry Request;
        Request.Player=PC;
        Request.Body=PC->GetPawn();
        Request.WorldId=Session->Island()->WorldId;
        Request.Frame=GFrameCounter;
        Request.Deadline=FPlatformTime::Seconds()+.65;
        LeaveWorkshop();
        GroundEntry=Request;
        return;
    }
    if (!Canvas || !Workshop->Render(*Canvas)) LeaveWorkshop();
}

void AWayfinderHUD::LeaveWorkshop(bool Restore)
{
    if (!Workshop) return;
    const auto Focused=FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetKeyboardFocusedWidget() :
        TSharedPtr<SWidget>();
    if (Focused && !Workshop->HasAnyUserFocus().IsSet() &&
        (!Viewport.IsValid() || Focused.Get()!=Viewport->GetGameViewportWidget().Get())) Restore=false;
    Workshop->Detach();
    if (Viewport.IsValid() && Player.IsValid())
        Viewport->RemoveViewportWidgetForPlayer(Player.Get(),Workshop.ToSharedRef());
    Workshop.Reset();
    if (!Restore || !Session || !Session->PC.IsValid() || !Viewport.IsValid() || !Viewport->IgnoreInput() ||
        Viewport->GetMouseCaptureMode()!=EMouseCaptureMode::NoCapture ||
        Viewport->GetMouseLockMode()!=EMouseLockMode::LockAlways) return;
    auto* PC=Session->PC.Get();
    PC->SetShowMouseCursor(HadCursor);
    if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
    PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(PriorCapture==EMouseCaptureMode::CapturePermanently));
    Viewport->SetMouseLockMode(PriorLock);
}
#else
bool AWayfinderHUD::WorkshopOffer(FString&) const { return false; }
void AWayfinderHUD::EnterWorkshop() {}
void AWayfinderHUD::DrawWorkshop() {}
void AWayfinderHUD::LeaveWorkshop(bool) {}
#endif

#undef WII_HAS_REFIT
