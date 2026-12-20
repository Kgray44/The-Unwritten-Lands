#include "GrappleHint.h"
#include "FieldInk.h"
#include "../../Equipment/FieldAccess.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "UnrealClient.h"

namespace WayfinderII
{
void DrawGrappleHint(AWayfinderHUD& HUD,UCanvas& Surface)
{
    // DrawInstruments already guards the guide, clean captures, menus,
    // workshop, viewport size and session. Do not reserve any input here.
    auto& Session=*HUD.Session;
    auto& PC=*Session.PC.Get();
    if (!HUD.bShowHUD || Session.FrontDoor ||
        HUD.ConstructionActive() || HUD.DeviceActive() || PC.GetViewTarget()!=PC.GetPawn() ||
        !PC.GetPawn() || PC.IsPaused() || PC.bShowMouseCursor || GIsHighResScreenshot || GIsDumpingMovie) return;
    // Most walkers have no grapple and no nearby training pier. Keep
    // that rejection cheap. A drawn hook can instead require a live
    // seat inspection, so check camera ownership before querying it.
    FGrappleHint View;
    const bool InHand=PC.GrappleInHand();
    if (!InHand && !PC.ReadGrappleHint(View)) return;
    const auto Kit=FFieldAccess::Read(PC);
    if (!Kit.Local || Kit.Active()) return;
    if (InHand && !PC.ReadGrappleHint(View)) return;
    using Stage=Tether::EStage;

    const bool Pad=FSlateApplication::IsInitialized() && FSlateApplication::Get().IsGamepadAttached();
    auto Key=[&](FKey Original,const TCHAR* Other)
    {
        auto Label=PC.KeyLabel(Original);
        if (Pad) { Label+=TEXT(" / "); Label+=Other; }
        return Label;
    };
    const auto Aim=[&]{ return Key(EKeys::RightMouseButton,TEXT("LT")); };
    const auto Fire=[&]{ return Key(EKeys::LeftMouseButton,TEXT("RT")); };
    FString Phase,Control;
    bool Recall=false;
    // Transfer releases the line before completing the step. It has
    // priority over the ordinary recall stage until foot contact.
    if (View.Crossing) Phase=TEXT("Stepping onto the platform");
    else if (View.Stage==Stage::Stowed)
        Phase=View.Reason.IsEmpty() ? Key(EKeys::Six,TEXT("LS click"))+TEXT("   Draw grapple") : FString(TEXT("Grapple"));
    else if (View.Stage==Stage::Recall)
        Phase=TEXT("Retrieving hook");
    else if (!View.Neutral)
    {
        Phase=TEXT("Grapple");
        Control=TEXT("Release the controls to resume");
    }
    else if (View.Claimed)
    {
        Phase=TEXT("Powered reel");
        using Direction=GrappleMovement::Approach;
        const auto Step=PC.KeyLabel(EKeys::W);
        const auto Lower=PC.KeyLabel(EKeys::S);
        if (View.Tree)
        {
            Phase=TEXT("Trunk grip");
            Control=Fire()+TEXT(" pull    Release to brake    ")+Lower+TEXT(" pay out");
        }
        else switch (View.Approach)
        {
        case Direction::AtLip:
            Control=Step+TEXT("   Step onto deck");
            break;
        case Direction::Settle:
            Control=TEXT("Release to brake. Hold ")+Step+TEXT(" to step as you settle.");
            break;
        case Direction::Lower:
            Control=TEXT("Above the deck. Hold ")+Lower+TEXT(" to lower.");
            break;
        case Direction::Centre:
            Control=TEXT("Off centre. Lower with ")+Lower+TEXT(" and retry under the beam.");
            break;
        case Direction::Blocked:
            Control=TEXT("Step blocked. Lower with ")+Lower+TEXT(" or press ")+Step+TEXT(" to retry.");
            break;
        default:
            Control=FString::Printf(TEXT("Hold %s to climb    Release to brake    %s lower    Hold %s to step at top"),
                *Fire(),*Lower,*Step);
        }
        Recall=true;
    }
    else if (View.Stage==Stage::Flight)
    {
        Phase=View.Tree ? TEXT("Fitting trunk grip") : TEXT("Hook in flight");
        Recall=true;
    }
    else if (View.Stage==Stage::Seated)
    {
        Phase=View.Tree ? TEXT("Trunk grip locked") : TEXT("Hook caught");
        Recall=true;
        if (View.CanWind && View.Tree)
            Control=View.WindingPending ? Aim()+TEXT(" + ")+Fire()+TEXT("   Keep holding to pull") :
                Fire()+TEXT("   Hold to pull toward the trunk");
        else if (View.CanWind)
            Control=View.WindingPending ? FString::Printf(TEXT("Keep holding %s + %s to climb"),*Aim(),*Fire()) :
                Fire()+TEXT("   Hold to climb");
        else if (View.Reason.IsEmpty())
            Control=TEXT("Powered lift unavailable here");
    }
    else if (View.Stage==Stage::Ready)
    {
        Phase=View.AtBeam ? TEXT("Aim up at the middle of the brass beam") :
            (!View.Landing.IsEmpty() ? *View.Landing : TEXT("Grapple"));
        if (View.TreeReady && !View.AtBeam && View.Raised)
        {
            Phase=TEXT("Bower maple grip");
            using Cue=Tether::StemSight::Cue;
            switch (View.TrunkAim)
            {
            case Cue::Other:    Control=TEXT("Unsuitable trunk. Look for a broad Bower maple."); break;
            case Cue::Nearer:   Control=TEXT("Move closer to the trunk"); break;
            case Cue::StepBack: Control=TEXT("Step back from the trunk"); break;
            case Cue::Covered:  Control=TEXT("Move clear of cover"); break;
            case Cue::FaceTrunk: Control=TEXT("Face the centre of the trunk"); break;
            case Cue::Higher:   Control=TEXT("Aim higher on this trunk"); break;
            case Cue::Lower:    Control=TEXT("Aim lower on this trunk"); break;
            case Cue::Band:
                Control=TEXT("Try this height. Stand still and hold ")+Aim()+TEXT(" + ")+Fire()+TEXT(" to pull");
                break;
            case Cue::None:
                Control=TEXT("Aim 2 m up a straight trunk. Hold ")+Aim()+TEXT(" + ")+Fire()+TEXT(" to grip and pull");
                break;
            }
        }
        else if (View.Raised && View.AtBeam)
            Control=FString::Printf(TEXT("Hold %s + %s to climb    Tap %s to hook"),*Aim(),*Fire(),*Fire());
        else if (!View.AtBeam)
            Control=(View.Raised ? Fire()+TEXT("   Fire") : TEXT("Hold ")+Aim()+TEXT(" to aim"))+
                (View.TreeReady ? TEXT("    Aim at a mature Bower maple trunk about 2 m up") : TEXT("    Only the brass beam can lift you"));
        else Control=TEXT("Hold ")+Aim()+TEXT(" to aim");
        Control+=TEXT("      ")+Key(EKeys::Six,TEXT("LS click"))+TEXT("   Stow");
    }
    else return;

    const auto Known=[](double Value){ return FMath::IsFinite(Value) && Value>=0.; };
    const bool Line=Known(View.PaidM);
    const bool Range=Known(View.ReachM) && View.ReachM>0.;
    if (!View.Crossing && View.Stage!=Stage::Stowed)
    {
        if (Line && Range) Phase+=FString::Printf(TEXT("     Line %.1f / %.1f m"),View.PaidM,View.ReachM);
        else if (Line) Phase+=FString::Printf(TEXT("     Line %.1f m"),View.PaidM);
        else if (Range) Phase+=FString::Printf(TEXT("     Reach %.1f m"),View.ReachM);
        if (Known(View.EnergyJ)) Phase+=FString::Printf(TEXT("     %.0f J"),View.EnergyJ);
    }
    if (Recall) Phase+=TEXT("      ")+Key(EKeys::Seven,TEXT("D-pad left"))+TEXT("   Recall");

    // Keep the existing centre sight clear and leave the notification
    // band below. Measure the actual remapped labels, including pad pairs.
    const FFieldInk Ink(Session);
    const float W=Surface.ClipX,H=Surface.ClipY;
    const float S=FMath::Min3(Ink.Scale*FMath::Clamp(H/900.f,1.f,2.f),W/420.f,H/440.f);
    auto* Font=GEngine->GetMediumFont();
    if (!Font || !(S>0.f)) return;
    // Keep the centre clear so the player can see what the hook will hit.
    // Bracket the candidate height. The seated sight is reserved for
    // physical contact, and the centre remains unobstructed throughout.
    if (View.TrunkAim==Tether::StemSight::Cue::Band)
    {
        for (const float Sign : {-1.f,1.f})
        {
            const float Y=H*.5f+Sign*12.f*S;
            HUD.DrawLine(W*.5f-5.f*S,Y,W*.5f+5.f*S,Y,Ink.Deep,4.f*S);
            HUD.DrawLine(W*.5f-5.f*S,Y,W*.5f+5.f*S,Y,Ink.Brass,2.f*S);
        }
    }
    if (View.PracticePoint && View.Neutral && !View.Crossing)
    {
        FVector2D Target;
        if (PC.ProjectWorldLocationToScreen(View.PracticePoint.GetValue(),Target,true) &&
            Target.X>16*S && Target.X<W-16*S && Target.Y>16*S && Target.Y<H-16*S)
        {
            const FVector2D Centre(W*.5,H*.5);
            const bool Aligned=(Target-Centre).SizeSquared()<=64.*S*S;
            const FVector2D Corners[]={{0,-12},{12,0},{0,12},{-12,0}};
            for (int I=0;I<4;++I)
            {
                const auto A=Target+Corners[I]*S,B=Target+Corners[(I+1)%4]*S;
                HUD.DrawLine(A.X,A.Y,B.X,B.Y,Ink.Deep,4*S);
                HUD.DrawLine(A.X,A.Y,B.X,B.Y,Aligned ? Ink.Ivory : Ink.Brass,2*S);
            }
            Phase=Aligned ? TEXT("Sight centred") : TEXT("Line up the centre of your view with the diamond");
        }
    }
    const float MaxWidth=FMath::Min(W-44*S,700*S);
    struct FRow { FString Text; FLinearColor Tint; float Scale; float Height; };
    TArray<FRow,TInlineAllocator<3>> Rows;
    float Width=0.f,Height=14*S;
    auto Row=[&](FString Text,FLinearColor Tint)
    {
        if (Text.IsEmpty()) return;
        float X=0,Y=0;
        HUD.GetTextSize(Text,X,Y,Font,1.f);
        const float Factor=FMath::Min(1.05f*S,MaxWidth/FMath::Max(1.f,X));
        const float Step=FMath::Max(20*S,Y*Factor+4*S);
        Width=FMath::Max(Width,X*Factor);
        Height+=Step;
        Rows.Add(FRow{MoveTemp(Text),Tint,Factor,Step});
    };
    Row(MoveTemp(Phase),Ink.Brass);
    if (!View.Crossing && !View.Reason.IsEmpty())
        Row(View.Reason.Replace(TEXT("\n"),TEXT(" ")).Replace(TEXT("\r"),TEXT(" ")),Ink.Ivory);
    Row(MoveTemp(Control),Ink.Ivory);
    const float Left=(W-Width)*.5f;
    const float Top=H-Height-118*S;
    HUD.DrawRect(Ink.Deep,Left-14*S,Top,Width+28*S,Height);
    if (Line && Range && !View.Crossing && View.Stage!=Stage::Stowed)
    {
        const float Fraction=float(FMath::Clamp(View.PaidM/View.ReachM,0.,1.));
        HUD.DrawRect(Ink.Mist.CopyWithNewOpacity(.36f),Left,Top+Height-4*S,Width,2*S);
        if (Fraction>0.f) HUD.DrawRect(Ink.Brass,Left,Top+Height-4*S,Width*Fraction,2*S);
    }
    float Y=Top+6*S;
    for (const auto& R:Rows)
    {
        FCanvasTextItem Item(FVector2D(W*.5f,Y+R.Height*.5f),FText::FromString(R.Text),Font,R.Tint);
        Item.Scale=FVector2D(R.Scale,R.Scale);
        Item.bCentreX=Item.bCentreY=true;
        Surface.DrawItem(Item);
        Y+=R.Height;
    }
}
}
