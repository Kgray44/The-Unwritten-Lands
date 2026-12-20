#include "ReelRefit.h"
#include "../WayfinderMenu.h"
#if __has_include("../../Equipment/ReelHost.h") && __has_include("../../Tether/RefitTable.h")
#include "FieldInk.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "CanvasItem.h"
#include "GameFramework/PlayerController.h"

namespace WayfinderII
{
using ReelAccess=ReelHost::FAccess;

FReelRefit::Set FReelRefit::Installed() const
{
    const auto& B=View.Installed;
    return {B.Driver.Instance,B.Driven.Instance,B.Spool.Instance,B.Line.Instance};
}

bool FReelRefit::Live() const
{
    return Active() && View.Session && DriverPC.IsValid() &&
        ReelAccess::Current(*DriverPC.Get(),Binding,View.Session,View.Revision);
}

void FReelRefit::Invalidate()
{
    ++Generation;
    Painted=false;
    Held=EKeys::Invalid;
    Latch.Cancel();
}

bool FReelRefit::Begin(APlayerController& PC,uint64 InBinding,FString& Reason)
{
    if (Active() || !InBinding) return false;
    if (!ReelAccess::Open(PC,InBinding,View))
    {
        Reason=View.Reason;
        return false;
    }
    DriverPC=&PC;
    Binding=InBinding;
    if (!Live() || !Installed().Valid() || !ReelAccess::Table(PC,Binding,View.Session))
    {
        Close();
        Reason=TEXT("Reel work surface unavailable");
        return false;
    }
    ResetDraft();
    return true;
}

void FReelRefit::Close()
{
    if (Binding && View.Session && DriverPC.IsValid())
        ReelAccess::Close(*DriverPC.Get(),Binding,View.Session);
    *this=FReelRefit{};
}

void FReelRefit::Refresh()
{
    Invalidate();
    Measured=Reviewing=false;
    Elapsed=Duration=Distance=0.;
    Notice.Reset();
    Quote={};
    if (!Live()) return;
    const ReelHost::FDraft Draft{View.Session,View.Revision,Proposal.Driver,Proposal.Driven,
        Proposal.Spool,Proposal.Line,View.LoadN,View.TravelM};
    Quote=ReelAccess::Quote(*DriverPC.Get(),Binding,Draft);
}

void FReelRefit::ResetDraft()
{
    Choice=INDEX_NONE;
    Proposal=Installed();
    Refresh();
}

bool FReelRefit::Swappable() const
{
    return Open && !Measured && Quote.Token && Quote.CanFit && Installed().OneSwap(Proposal) &&
        View.Parts.IsValidIndex(Choice) && View.Parts[Choice].Block.IsEmpty();
}

void FReelRefit::Select(int32 Step)
{
    const auto Stock=Installed();
    const int32 Count=View.Parts.Num();
    int32 I=Choice<0 ? (Step<0 ? 0 : -1) : Choice;
    for (int32 N=0;N<Count;++N)
    {
        I=(I+Step+Count)%Count;
        const auto& Piece=View.Parts[I];
        if (!(Piece.Roles & (1<<(Group==0 ? 0 : Group+1)))) continue;
        const auto Next=Stock.Replace(Group,Piece.Item.Instance,Piece.Mate);
        if (!Stock.OneSwap(Next)) continue;
        Choice=I;
        Proposal=Next;
        Refresh();
        Notice=Piece.Block;
        return;
    }
    ResetDraft();
    Notice=TEXT("No replacements for this fitting");
}

void FReelRefit::Send(bool Fit)
{
    if (!Live() || !Quote.Token || Playing()) return;
    if (Fit ? !Reviewing || !Swappable() : !Quote.CanTry || Proposal!=Installed()) return;
    const auto Token=Quote.Token;
    Quote.Token=0;
    Invalidate();
    auto& PC=*DriverPC.Get();
    const auto Answer=Fit ? ReelAccess::Commit(PC,Binding,View.Session,Token) :
        ReelAccess::TryLoad(PC,Binding,View.Session,Token);
    // Never adopt another station, owner or replacement tool in place.
    if (Answer.View.Session!=View.Session || Answer.View.Installed.Device!=View.Installed.Device ||
        Answer.View.Installed.Owner!=View.Installed.Owner)
    {
        Close();
        return;
    }
    View=Answer.View;
    Quote=Answer.Quote;
    Reviewing=Measured=false;
    Choice=INDEX_NONE;
    Proposal=Installed();
    if (!Live() || !Proposal.Valid()) { Close(); return; }
    if (!Answer.Accepted)
    {
        ResetDraft();
        Notice=Answer.Reason.IsEmpty() ? TEXT("Request declined. Check the fitted parts.") : Answer.Reason;
        return;
    }
    if (Fit)
    {
        ResetDraft();
        Notice=TEXT("Installed. Try the marked load again.");
        return;
    }
    Trial=Answer.Quote.Before;
    Distance=Answer.TravelM;
    Duration=Answer.Seconds;
    Elapsed=0.;
    PreviousTime=PC.GetWorld()->GetRealTimeSeconds();
    Measured=true;
    // A second attempt needs a new quote. Preserve the measured report
    // independently from the host's estimate for the next attempt.
    const ReelHost::FDraft Draft{View.Session,View.Revision,Proposal.Driver,Proposal.Driven,
        Proposal.Spool,Proposal.Line,View.LoadN,View.TravelM};
    Quote=ReelAccess::Quote(PC,Binding,Draft);
    Notice=Answer.Reason;
}

void FReelRefit::Act(Op Code)
{
    Invalidate();
    if (Code==Op::Back) { Close(); return; }
    if (Code==Op::Readout) { Readout=!Readout; return; }
    if (Playing()) return;
    if (Code==Op::Revert) { ResetDraft(); return; }
    if (Reviewing)
    {
        if (Code==Op::Install) Send(true);
        return;
    }
    if (Code==Op::Cover)
    {
        Open=!Open;
        ResetDraft();
        return;
    }
    if (Code==Op::Trial || Code==Op::Load)
    {
        if (Proposal!=Installed()) Notice=TEXT("Fit or discard the preview before testing the installed reel.");
        else if (!Quote.CanTry || !Quote.Token) Notice=Quote.Reason;
        else Send(false);
        return;
    }
    if (Code==Op::Suggest && Choice==INDEX_NONE &&
        Quote.Before.State==Ingenuity::Reel::Result::Stall)
    {
        // Select from the owner's actual spare pairs. The host must still
        // issue a new quote and a separate click must confirm the exchange.
        const double OldPull=Quote.Before.AllowedN;
        Open=Readout=true;
        Group=0;
        const auto Stock=Installed();
        for (int32 I=0;I<View.Parts.Num();++I)
        {
            const auto& Piece=View.Parts[I];
            if (!(Piece.Roles&1) || !Piece.Mate || !Piece.Block.IsEmpty()) continue;
            const auto Pair=Stock.Replace(0,Piece.Item.Instance,Piece.Mate);
            if (!Stock.OneSwap(Pair)) continue;
            Choice=I;
            Proposal=Pair;
            Refresh();
            if (!Swappable() || Quote.After.State!=Ingenuity::Reel::Result::Ready ||
                Quote.After.AllowedN<=OldPull) continue;
            Reviewing=true;
            Notice=FString::Printf(TEXT("Stronger gears   %.0f N to %.0f N. Install for more pull at lower speed?"),
                OldPull,Quote.After.AllowedN);
            return;
        }
        ResetDraft();
        Notice=TEXT("No spare gear pair can pull this load. Check the drum, line and stored energy.");
        return;
    }
    if (Code==Op::Review)
    {
        Reviewing=Swappable();
        if (Reviewing) Notice=TEXT("Exchange the highlighted parts? Confirm to install.");
        return;
    }
    if (Code==Op::Previous || Code==Op::Next) { Select(Code==Op::Next ? 1 : -1); return; }
    if (Code==Op::Driver || Code==Op::Driven || Code==Op::Drum || Code==Op::Cord)
    {
        Open=true;
        Group=Code==Op::Drum ? 1 : Code==Op::Cord ? 2 : 0;
        Choice=INDEX_NONE;
        Select(1);
    }
}

FReelRefit::Op FReelRefit::Hit(FVector2D Pixel) const
{
    for (const auto& R:Regions)
        if (Pixel.X>=R.A.X && Pixel.X<R.B.X && Pixel.Y>=R.A.Y && Pixel.Y<R.B.Y) return R.Code;
    if (Reviewing || Playing() || Pixel.X<Size.X*.24 || Pixel.X>Size.X*.76 ||
        Pixel.Y<Size.Y*.16 || Pixel.Y>Size.Y*.77 || !DriverPC.IsValid()) return Op::None;
    auto& PC=*DriverPC.Get();
    auto* Table=ReelAccess::Table(PC,Binding,View.Session);
    FVector Eye,Direction;
    if (!Table || !PC.DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Eye,Direction)) return Op::None;
    using Piece=Tether::ERefitPiece;
    switch (Table->Pick(Eye,Direction))
    {
    case Piece::Cover: return Op::Cover;
    case Piece::Driver: return Op::Driver;
    case Piece::Driven: return Op::Driven;
    case Piece::Drum: return Op::Drum;
    case Piece::Cord: return Op::Cord;
    case Piece::Load: return Op::Load;
    default: return Op::None;
    }
}

FReelRefit::Op FReelRefit::Resolve(FKey Key,FVector2D Pixel) const
{
    if (Key==EKeys::Escape || Key==EKeys::RightMouseButton || Key==EKeys::Gamepad_FaceButton_Right) return Op::Back;
    if (Key==EKeys::H || Key==EKeys::Gamepad_LeftThumbstick) return Op::Readout;
    if (Key==EKeys::LeftMouseButton || Key==EKeys::Gamepad_FaceButton_Bottom) return Hit(Pixel);
    if (Playing()) return Op::None;
    if (Key==EKeys::BackSpace || Key==EKeys::Gamepad_DPad_Down || Key==EKeys::Down) return Op::Revert;
    if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Top)
        return Refit::MainAction(Reviewing,Choice!=INDEX_NONE,Quote.Before.State==Ingenuity::Reel::Result::Stall);
    if (Reviewing) return Op::None;
    if (Key==EKeys::T || Key==EKeys::Gamepad_FaceButton_Left) return Op::Trial;
    if (Key==EKeys::O || Key==EKeys::Gamepad_DPad_Up || Key==EKeys::Up) return Op::Cover;
    if (Key==EKeys::One) return Op::Driver;
    if (Key==EKeys::Two) return Op::Drum;
    if (Key==EKeys::Three) return Op::Cord;
    if (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left)
        return Group==0 ? Op::Cord : Group==1 ? Op::Driver : Op::Drum;
    if (Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right)
        return Group==0 ? Op::Drum : Group==1 ? Op::Cord : Op::Driver;
    if (Key==EKeys::Q || Key==EKeys::Gamepad_LeftShoulder) return Op::Previous;
    if (Key==EKeys::E || Key==EKeys::Gamepad_RightShoulder) return Op::Next;
    return Op::None;
}

Refit::Intent FReelRefit::Stamp(Op Code) const
{
    return {Code,Binding,View.Session,View.Revision,Quote.Token,Generation};
}

void FReelRefit::Press(FKey Key,FVector2D Pixel)
{
    if (!Live()) { Close(); return; }
    const auto Code=Resolve(Key,Pixel);
    // A reset must disarm a held install, in either key-up order.
    if (Code==Op::Back || (Code==Op::Revert && !Playing()))
    {
        if (Code==Op::Revert && (Key==EKeys::LeftMouseButton || Key==EKeys::Gamepad_FaceButton_Bottom)
            && (!Painted || Cursor!=Pixel || Hot!=Code)) { Latch.Cancel(); return; }
        Invalidate();
        Held=Key;
        Latch.Start(Stamp(Code));
        return;
    }
    if (Held.IsValid()) { Latch.Cancel(); return; }
    if (!Painted || Code==Op::None) return;
    if ((Key==EKeys::LeftMouseButton || Key==EKeys::Gamepad_FaceButton_Bottom) &&
        (Cursor!=Pixel || Hot!=Code)) return;
    if (Latch.Start(Stamp(Code))) Held=Key;
}

void FReelRefit::Moved(FVector2D Pixel)
{
    if (Held!=EKeys::LeftMouseButton && Held!=EKeys::Gamepad_FaceButton_Bottom) return;
    if (!Live()) { Latch.Cancel(); return; }
    Latch.Track(Stamp(Hit(Pixel)));
}

void FReelRefit::Release(FKey Key,FVector2D Pixel)
{
    if (Held!=Key) return;
    Held=EKeys::Invalid;
    if (!Live()) { Close(); return; }
    const auto Action=Latch.Release(Stamp(Resolve(Key,Pixel)));
    if (Action!=Op::None) Act(Action);
}

bool FReelRefit::Draw(AWayfinderHUD& HUD,UCanvas& Canvas,const FFieldInk& Ink,FVector2D Pixel,bool Gamepad)
{
    if (!Live() || HUD.GetOwningPlayerController()!=DriverPC.Get() || !GEngine || !GEngine->GetMediumFont()) return false;
    auto* Table=ReelAccess::Table(*DriverPC.Get(),Binding,View.Session);
    if (!Table) return false;
    const double Now=DriverPC->GetWorld()->GetRealTimeSeconds();
    const double Dt=PreviousTime>0. ? FMath::Clamp(Now-PreviousTime,0.,.1) : 0.;
    PreviousTime=Now;
    if (Playing()) Elapsed=FMath::Min(Duration,Elapsed+Dt);
    const double Released=Measured ? Refit::Remaining(View.TravelM,Distance,Trial.TravelAt(Elapsed)) : View.TravelM;
    const auto& Actual=Measured ? Trial : Quote.Before;
    const auto& Shown=Swappable() ? Quote.After : Actual;
    if (!Table->Present(Shown,Open,Released,Dt)) return false;
    const double W=Canvas.ClipX,H=Canvas.ClipY;
    if (Size!=FVector2D(W,H)) Invalidate();
    Size=FVector2D(W,H);
    Cursor=Pixel;
    Pad=Gamepad;
    // The instrument owns the centre. Keep hits in the same normalized
    // boxes as the two rails and leave the load clear when hiding readings.
    const double Unit=FMath::Min(W/960.,H/540.);
    auto Text=[&](double X,double Y,double Span,double Height,const FString& Value,FLinearColor Color){
        if (Value.IsEmpty()) return;
        auto* Font=GEngine->GetMediumFont();
        int32 TW=0,TH=0;
        UCanvas::ClippedStrLen(Font,1.f,1.f,TW,TH,FStringView(Value));
        const double Scale=FMath::Min3(Height*Unit*Ink.Scale/FMath::Max(TH,1),
            Span*W/FMath::Max(TW,1),H*.05/FMath::Max(TH,1));
        FCanvasTextItem Item(FVector2D(X*W,Y*H),FText::FromString(Value),Font,Color);
        Item.Scale=FVector2D(Scale,Scale);
        Item.bCentreX=Item.bCentreY=true;
        Canvas.DrawItem(Item);
    };
    auto Panel=[&](double X,double Y,double Width,double Height,FLinearColor Color){
        HUD.DrawRect(Color,X*W,Y*H,Width*W,Height*H);
    };
    Regions.Reset();
    auto Button=[&](Op Code,double X,double Y,double Width,double Height,const FString& Label,
        bool Enabled=true,bool Selected=false){
        const FVector2D A(X*W,Y*H),B((X+Width)*W,(Y+Height)*H);
        const bool Over=Enabled && Pixel.X>=A.X && Pixel.X<B.X && Pixel.Y>=A.Y && Pixel.Y<B.Y;
        Regions.Add(Region{Enabled ? Code : Op::None,A,B});
        Panel(X,Y,Width,Height,Over ? Ink.Brass : Selected ? Ink.Pine : Ink.Deep);
        if (Selected || Over) Panel(X,Y,.004,Height,Over ? Ink.Deep : Ink.Brass);
        Text(X+Width*.5,Y+Height*.5,Width-.014,15.,Label,Over ? Ink.Deep : Enabled ? Ink.Ivory : Ink.Mist);
    };
    const bool Edit=!Playing() && !Reviewing;
    const bool Proposed=Choice!=INDEX_NONE;
    Panel(0,0,1,.117,Ink.Deep);
    Text(.135,.038,.25,20.,TEXT("REEL  /  REFIT"),Ink.Ivory);
    Text(.135,.084,.24,13.,FString::Printf(TEXT("Stored energy   %.0f J"),View.Installed.EnergyJ),Ink.Mist);
    Text(.5,.038,.44,18.,FString::Printf(TEXT("%.0f N     /     %.2f m"),View.LoadN,View.TravelM),Ink.Brass);
    Text(.5,.082,.45,14.,Measured ? TEXT("Measured on the installed reel") :
        Proposed ? TEXT("Proposed fit     /     no exchange yet") : TEXT("Installed reel"),Ink.Ivory);
    Button(Op::Readout,.75,.024,.11,.07,Readout ? (Pad ? TEXT("LS   Hide") : TEXT("H   Hide")) :
        (Pad ? TEXT("LS   Show") : TEXT("H   Show")));
    Button(Op::Back,.868,.024,.122,.07,Pad ? TEXT("B  Bench") : TEXT("Esc  Bench"));
    Panel(.012,.159,.217,.603,Ink.Sea);
    Button(Op::Cover,.022,.174,.197,.082,(Pad ? FString(TEXT("Up    ")) : FString(TEXT("O    ")))+
        (Open ? TEXT("Close plate") : TEXT("Open plate")),Edit);
    const auto& Build=View.Installed;
    const auto& Parts=View.Parts;
    auto LabelFor=[&](uint64 Id)->FString{
        for (const auto& Option:Parts) if (Option.Item.Instance==Id) return Option.Label;
        return TEXT("Installed");
    };
    auto PartRow=[&](int32 I,Op Action,const TCHAR* Name,const FString& Label){
        const double Y=.283+I*.151;
        Button(Action,.022,Y,.197,.075,Pad ? FString(Name) : FString::Printf(TEXT("%d    %s"),I+1,Name),
            Edit,Open && Group==I);
        Text(.12,Y+.108,.19,14.,Label,Ink.Mist);
    };
    PartRow(0,Op::Driver,TEXT("Gear pair"),Proposed && Group==0 && Swappable() ?
        FString::Printf(TEXT("%d/%d to %d/%d teeth"),int32(Actual.Driver.Count),int32(Actual.Driven.Count),
            int32(Shown.Driver.Count),int32(Shown.Driven.Count)) : FString::Printf(TEXT("%d   /   %d teeth"),
        int32(Actual.Driver.Count),int32(Actual.Driven.Count)));
    PartRow(1,Op::Drum,TEXT("Drum"),LabelFor(Build.Spool.Instance));
    PartRow(2,Op::Cord,TEXT("Cord"),LabelFor(Build.Line.Instance));
    if (Readout)
    {
        Panel(.77,.159,.218,.603,Ink.Deep);
        Text(.879,.201,.202,14.,Proposed ? TEXT("FITTED     /     PREVIEW") :
            Measured ? TEXT("TRIAL") : TEXT("INSTALLED"),Ink.Brass);
        auto Measure=[&](int32 I,const TCHAR* Caption,const FString& A,const FString& B){
            const double Y=.266+I*.11;
            Text(.879,Y,.2,13.,Caption,Ink.Mist);
            Text(.879,Y+.046,.198,16.,Proposed ? A+TEXT("   /   ")+B : A,Ink.Ivory);
        };
        const auto& Next=Quote.After;
        auto Pull=[](const auto& R){return FString::Printf(TEXT("%.0f N"),R.AllowedN);};
        auto Speed=[](const auto& R){return FString::Printf(TEXT("%.2f m/s"),R.SpeedMps);};
        auto Reach=[](const auto& R){return FString::Printf(TEXT("%.1f m"),R.ReachM);};
        Measure(0,TEXT("Available pull"),Pull(Actual),Pull(Next));
        Measure(1,TEXT("Loaded speed"),Speed(Actual),Speed(Next));
        Measure(2,TEXT("Reach"),Reach(Actual),Reach(Next));
        if (Measured)
            Measure(3,TEXT("Travel    /    time"),FString::Printf(TEXT("%.2f m   /   %.2f s"),View.TravelM-Released,Elapsed),FString());
        else Measure(3,TEXT("Line rating"),FString::Printf(TEXT("%.0f N"),Actual.LimitN),
            FString::Printf(TEXT("%.0f N"),Next.LimitN));
        const auto& Assessment=Proposed ? Next : Actual;
        const FString State=Assessment.Why ? FString(UTF8_TO_TCHAR(Assessment.Why)) : FString();
        Text(.879,.714,.2,14.,Playing() ? FString(TEXT("Pulling...")) : State,Ink.Brass);
    }
    Panel(0,.782,1,.218,Ink.Deep);
    Button(Op::Previous,.012,.795,.102,.086,Pad ? TEXT("LB  Prev") : TEXT("Q  Prev"),Open && Edit);
    Button(Op::Next,.422,.795,.096,.086,Pad ? TEXT("RB  Next") : TEXT("E  Next"),Open && Edit);
    FString Candidate=TEXT("Select a part to compare");
    if (Parts.IsValidIndex(Choice))
    {
        Candidate=Parts[Choice].Label;
        if (Group==0) Candidate+=TEXT("  +  ")+LabelFor(Proposal.Driven);
    }
    const auto Main=Refit::MainAction(Reviewing,Proposed,Quote.Before.State==Ingenuity::Reel::Result::Stall);
    if (Main==Op::Suggest)
        Button(Op::Suggest,.119,.795,.298,.086,Pad ? TEXT("Y   Find stronger gears") :
            TEXT("Enter   Find stronger gears"),Edit && Quote.CanTry && Quote.Token,true);
    else Text(.267,.838,.295,16.,Candidate,Ink.Ivory);
    Button(Op::Revert,.531,.795,.131,.086,Reviewing ? TEXT("Down  Cancel") : TEXT("Down  Reset"),!Playing() && (Proposed || Measured));
    const bool TestNow=Edit && !Proposed && Quote.CanTry && Quote.Token;
    Button(Op::Trial,.674,.795,Main==Op::Trial ? .314 : .14,.086,
        Main==Op::Trial ? (Pad ? TEXT("Y or X   Test installed reel") : TEXT("Enter or T   Test installed reel")) :
            (Pad ? TEXT("X  Try load") : TEXT("T  Try load")),TestNow,TestNow && Main==Op::Trial);
    if (Proposed)
        Button(Reviewing ? Op::Install : Op::Review,.826,.795,.162,.086,
            Reviewing ? (Pad ? TEXT("Y   Install") : TEXT("Enter   Install")) :
            (Pad ? TEXT("Y   Review") : TEXT("Enter   Review")),Swappable(),Swappable());
    Hot=Hit(Pixel);
    if (Held.IsValid()) Latch.Track(Stamp(Resolve(Held,Pixel)));
    FString Prompt=Playing() ? FString(TEXT("Pulling the test carriage...")) : Notice;
    if (!Playing() && Main==Op::Suggest && Quote.CanTry && (Prompt.IsEmpty() || Measured))
        Prompt=FString::Printf(TEXT("This reel pulls %.0f N. The test needs %.0f N. Try stronger gears."),Quote.Before.AllowedN,View.LoadN);
    if (Prompt.IsEmpty() && Proposed && !Swappable()) Prompt=Quote.Reason;
    if (Prompt.IsEmpty() && !Proposed && !Quote.CanTry) Prompt=Quote.Reason;
    if (Prompt.IsEmpty() && Measured && Trial.Why) Prompt=UTF8_TO_TCHAR(Trial.Why);
    if (Prompt.IsEmpty() && !Open) Prompt=TEXT("Test this reel or choose a part on the left to compare.");
    if (Prompt.IsEmpty() && !Proposed) Prompt=TEXT("Select a gear, drum or cord on the reel.");
    if (Prompt.IsEmpty()) Prompt=TEXT("Review the replacement or reset to the installed part.");
    Text(.5,.916,.963,16.,Prompt,Ink.Brass);
    FString Hint=Pad ? TEXT("Right stick point     A select     D-pad left / right fitting     LB / RB part") :
        TEXT("Click a fitting     1 / 2 / 3 select     Wheel cycles replacements     Esc returns to Workshop");
    if (Hot==Op::Driver || Hot==Op::Driven) Hint=Hot==Op::Driver ?
        TEXT("Driver   /   Exchange both gears together") : TEXT("Driven gear   /   Exchange both gears together");
    if (Hot==Op::Drum) Hint=TEXT("Drum   /   Compare winding radius and pull");
    if (Hot==Op::Cord) Hint=TEXT("Cord   /   Compare reach and working limit");
    if (Hot==Op::Load) Hint=TEXT("Marked load   /   Test the installed reel");
    if (Hot==Op::Cover) Hint=Open ? TEXT("Close the plate and discard preview") : TEXT("Open the cheek plate");
    Text(.5,.967,.963,13.,Hint,Ink.Mist);
    const auto Tint=Hot==Op::None ? Ink.Ivory : Ink.Brass;
    for (const auto Axis:{FVector2D(1.,0.),FVector2D(-1.,0.),FVector2D(0.,1.),FVector2D(0.,-1.)})
    {
        const auto A=Pixel+Axis*(Unit*3.),B=Pixel+Axis*(Unit*11.);
        HUD.DrawLine(A.X,A.Y,B.X,B.Y,Ink.Deep,4*Unit);
        HUD.DrawLine(A.X,A.Y,B.X,B.Y,Tint,2*Unit);
    }
    Painted=true;
    return true;
}
}
#endif
