#include "FieldDevice.h"
#include "../WayfinderHUD.h"
#if __has_include("../../Engineering/FieldDevices.h")
#include "../../Engineering/FieldDevices.h"
#include "../../Equipment/FieldAccess.h"
#include "../../Camera/GazeInteraction.h"
#include "FieldOffer.h"
#include "CableGrip.h"
#include "SectionQuote.h"
#include "FieldInk.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "CanvasItem.h"
#include "UnrealClient.h"

namespace WayfinderII
{
class FDevicePrompt
{
    using Key=EDeviceInput;
    TArray<FKey> Keys;
    TWeakObjectPtr<AHorizonController> Player;
    TWeakObjectPtr<APawn> Body;
    FDeviceView Seen;
    FieldOffer Offer;
    CableGrip Grip;
    SectionQuote Quote;
    uint64 QuotedTicket=0;
    SectionQuote Section() const
    {
        if (!Seen.Cutter.IsSet() || (Seen.Pin!=-5 && Seen.Pin!=-6)) return {};
        const auto& C=Seen.Cutter.GetValue();
        return {Seen.Binding,Seen.Revision,Seen.Subject,C.LengthM,C.Clips};
    }
    static bool RemovalKey(Key K)
    {
        return K==Key::DeleteSection || K==Key::ConfirmDelete || K==Key::KeepSection;
    }
    FVector Origin=FVector::ZeroVector;
    bool Pinned(const FDeviceView& V) const
    {
        return Grip.Matches(V.Binding,V.Revision,V.Subject) && V.Pin==-4 && V.Ticket &&
            V.Phase==EDevicePhase::Wire && V.Cable.IsSet() && V.Cable->Mode==ECableMode::Adjust &&
            V.OriginCm.IsSet() && V.OriginCm.GetValue()==Origin;
    }
    uint64 Owned=0;
    TOptional<uint64> SentAt;
    FString Note;
    uint64 DeniedSubject=0,DeniedBinding=0;
    int32 DeniedPin=-1;
    double Until=0.;

    FString Label(AHorizonController& PC,Key K) const
    {
        const auto& Logical=Keys[int32(K)];
        return Logical.IsValid() ? PC.KeyLabel(Logical) : FString();
    }
    static bool Active(const FDeviceView& V) { return V.Phase!=EDevicePhase::Idle; }
    void Remember(AHorizonController& PC,const FDeviceView& V)
    {
        // An invalid ground read can hide an outstanding board draft. Release
        // only the previously held binding, never an incoming replacement.
        // Keep returns the same reader to idle. Its host already cleared the
        // quote, so preserve the inspected core and ticket through that read.
        const bool Kept=V.Pin==-6 && V.Binding==Owned && V.Cutter.IsSet() && !V.Cutter->Confirming;
        if (!Kept && FieldOffer::Lost(Owned,Active(V),V.Binding)) FFieldDevices::Cancel(PC,Owned);
        Player=&PC;
        Body=PC.GetPawn();
        Owned=Active(V) ? V.Binding : 0;
    }
public:
    explicit FDevicePrompt(const TArray<FKey>& In):Keys(In) {}
    void Clear()
    {
        const uint64 Binding=Owned;
        Owned=0;
        Grip={};
        Quote={};
        Offer={};
        Seen={};
        DeniedSubject=0;
        Until=0.;
        if (auto* PC=Player.Get(); PC && Binding) FFieldDevices::Cancel(*PC,Binding);
        Body.Reset();
        Player.Reset();
    }
    bool Editing() const { return Owned!=0; }
    bool Adjusting() const {return Grip.Live();}
    bool Cutting() const
    {
        return Owned && Seen.Binding==Owned && Seen.Pin==-5 && Seen.Phase==EDevicePhase::Wire;
    }
    bool Inspecting() const
    {
        return Seen.Pin==-6 && Seen.Relevant && Seen.Ticket && Section().Valid() && Offer.Visible &&
            GFrameCounter>=Offer.Frame && GFrameCounter-Offer.Frame<=1;
    }
    bool CableVisible(const AHorizonController& PC) const
    {
        return Owned && Seen.Binding==Owned && ((Seen.Pin==-4 && Seen.Cable.IsSet()) || Cutting()) &&
            Seen.Relevant && Seen.Ticket && Seen.Phase==EDevicePhase::Wire &&
            Player.Get()==&PC && Body.Get()==PC.GetPawn() && Offer.Visible && Offer.Editing &&
            GFrameCounter>=Offer.Frame && GFrameCounter-Offer.Frame<=1;
    }
    bool SelectableCore(const AHorizonController& PC) const
    {
        if (Inspecting()) return Player.Get()==&PC && Body.Get()==PC.GetPawn() &&
            !Seen.Cutter->Confirming && Seen.Cutter->Count>1;
        if (!CableVisible(PC)) return false;
        if (Cutting()) return Seen.Cutter.IsSet() && !Seen.Cutter->Confirming &&
            Seen.Cutter->Count>1 && Section().Valid();
        return Seen.Cable->Mode==ECableMode::Terminal && Seen.Cable->Count>1;
    }
    void Adjust(AHorizonController& PC,bool Release)
    {
        if (!Adjusting()) return;
        if (Player.Get()!=&PC || !Body.IsValid() || Body.Get()!=PC.GetPawn() || Owned!=Grip.Binding ||
            !Pinned(Seen))
        { Clear(); return; }
        // A press can share a dispatch pass with the first held sample.
        // Ignore duplicate holds only. A same-frame release must reach the host.
        if (!Release && Grip.Last==GFrameCounter) return;
        if (!Grip.Step(GFrameCounter,Offer.Frame,Release)) { Clear(); return; }
        const auto Answer=FFieldDevices::Adjust(PC,Seen,Release);
        if (!Answer.Accepted || Answer.Adjusting==Release)
        {
            Clear();
            Note=Answer.Reason;
            Until=Note.IsEmpty() ? 0. : FPlatformTime::Seconds()+2.;
            return;
        }
        if (!Release) return;
        // No second command can use this ticket, even on a press/release tap.
        Offer={};
        SentAt=GFrameCounter;
        Seen={};
        Remember(PC,FFieldDevices::Read(PC));
        Offer.Editing=Editing();
        Note=Answer.Reason;
        Until=Note.IsEmpty() ? 0. : FPlatformTime::Seconds()+1.2;
    }
    bool Input(AHorizonController& PC,Key K,bool FromWorkshop=false)
    {
        const bool Removal=RemovalKey(K);
        if (!Removal && (!Keys.IsValidIndex(int32(K)) || !Keys[int32(K)].IsValid())) return false;
        if (K==Key::Cancel)
        {
            if (!Editing()) return false;
            Clear();
            return true;
        }
        if (Adjusting()) return true;
        if (SentAt.IsSet() && SentAt.GetValue()==GFrameCounter) return true;
        const bool Same=Player.Get()==&PC && Body.Get()==PC.GetPawn();
        if (!Same && (Offer.Visible || Editing())) { Clear(); return true; }
        const bool Reading=Inspecting();
        if (Removal && !Cutting() && !Reading) return false;
        if (Cutting() || (Reading && K!=Key::Start))
        {
            if ((!Reading && !CableVisible(PC)) || !Seen.Cutter.IsSet() || !Section().Valid()) return true;
            if (Reading && K==Key::Use) return true;
            const auto& C=Seen.Cutter.GetValue();
            if (C.Confirming)
            {
                if (K!=Key::KeepSection && (K!=Key::ConfirmDelete || !C.CanDelete ||
                    Seen.Ticket==QuotedTicket || !Quote.Matches(Section()))) return true;
            }
            else if (Removal)
            {
                if (K!=Key::DeleteSection || !C.CanDelete) return true;
            }
            else if (K!=Key::Use && !((K==Key::Previous || K==Key::Next) && C.Count>1)) return true;
        }
        const bool Lead=FieldOffer::Wire(!Active(Seen),Seen.Relevant,Seen.Subject,Seen.Pin);
        // Cancel was handled above. In a board wire draft only the second
        // explicit Use is meaningful, including when no destination is aimed at.
        if (FieldOffer::BoardWire(Seen.Phase==EDevicePhase::Wire,Seen.Pin) && K!=Key::Use) return true;
        if (FieldOffer::Board(!Active(Seen),Seen.Relevant,Seen.Subject,Seen.Pin)
            && K!=Key::Use && K!=Key::Start) return true;
        const bool Cable=Seen.Pin==-4 && Seen.Cable.IsSet();
        const bool Terminal=Cable && Seen.Cable->Mode==ECableMode::Terminal;
        if (Cable && K!=Key::Use && K!=Key::Wire && K!=Key::Start &&
            !(Terminal && (K==Key::Previous || K==Key::Next))) return true;
        if (Lead && K==Key::Move) return true;
        const bool Tool=((K==Key::Previous || K==Key::Next) && !Lead && !Terminal && !Reading) ||
            K==Key::RotateLeft || K==Key::RotateRight;
        const auto Route=Offer.Check(GFrameCounter,K==Key::Start,K==Key::Use,Tool,Same);
        if (Route!=FieldOffer::Route::Submit) return Route==FieldOffer::Route::Suppress;
        // Start opens stock even on empty ground. No other command may
        // silently acquire a newer target between paint and this edge.
        if (K==Key::Start && !PC.LocalWalkState().bReady) return true;
        const auto View=K==Key::Start ? FFieldDevices::Read(PC) : Seen;
        if (K==Key::Start && Active(View)) return true;
        SentAt=GFrameCounter;
        Offer.Visible=false;
        const auto Answer=FFieldDevices::Send(PC,View,K,FromWorkshop);
        if (Removal)
        {
            Quote={};
            if (K==Key::DeleteSection && Answer.Accepted) { Quote=Section(); QuotedTicket=View.Ticket; }
        }
#include "WorkshopUseReview.inl"
        const auto Next=FFieldDevices::Read(PC);
        if (Answer.Adjusting)
        {
            const bool Opted=K==Key::Use && Same && Cable && View.Relevant && View.Allowed && View.Ticket &&
                View.Cable->CanAdjust && View.OriginCm.IsSet() && !View.OriginCm->ContainsNaN();
            if (Opted) Origin=View.OriginCm.GetValue();
            if (!Grip.Begin(GFrameCounter,View.Binding,View.Revision,View.Subject,Opted,Answer.Accepted) ||
                !Pinned(Next))
            {
                if (View.Binding && View.Binding!=Owned) FFieldDevices::Cancel(PC,View.Binding);
                Clear();
                return true;
            }
            Seen=Next;
            Offer.Frame=GFrameCounter;
        }
        Remember(PC,Next);
        Offer.Editing=Editing();
        const bool Mounted=Answer.Accepted && K==Key::Use && View.Phase==EDevicePhase::Place;
        const double MountCm=Mounted && Body.IsValid() ?
            FVector::Dist(Body->GetPawnViewLocation(),View.AimCm) : 0.;
        if (Mounted && MountCm>350.)
            Note=FString::Printf(TEXT("Mounted %.1f m away     Move within 3.5 m to operate or connect"),MountCm*.01);
        else if (Mounted)
            Note=FString::Printf(TEXT("Mounted     %s   Add a stand     %s   Connect two posts"),
                *Label(PC,Key::Start),*Label(PC,Key::Use));
        else Note=Answer.Reason;
        // Bind an idle denial or a board response to its displayed target, not a later
        // post or wire that happens to enter the reticle during feedback.
        DeniedSubject=(!Answer.Accepted || View.Pin==-3) && K!=Key::Start && !Active(View) ? View.Subject : 0;
        DeniedBinding=View.Binding;
        DeniedPin=View.Pin;
        Until=Note.IsEmpty() ? 0. : FPlatformTime::Seconds()+((Mounted || FromWorkshop) ? 3.5 : Answer.Accepted ? 1.2 : 2.0);
        return true;
    }

    bool Paint(FWayfinderSession& Session,UCanvas& Canvas)
    {
        auto& PC=*Session.PC.Get();
        auto& HUD=*Session.HUD.Get();
        if ((Player.IsValid() || Owned) && (Player.Get()!=&PC || Body.Get()!=PC.GetPawn())) Clear();
        Seen=FFieldDevices::Read(PC);
        if (Adjusting() && !Pinned(Seen)) { Clear(); return true; }
        Remember(PC,Seen);
        const bool EditingNow=Active(Seen);
        const bool Relevant=Seen.Relevant || EditingNow;
        const bool Lead=FieldOffer::Wire(!EditingNow,Seen.Relevant,Seen.Subject,Seen.Pin);
        const bool Post=!EditingNow && Seen.Relevant && Seen.Subject && (Seen.Pin==0 || Seen.Pin==1);
        const bool Board=FieldOffer::Board(!EditingNow,Seen.Relevant,Seen.Subject,Seen.Pin);
        const bool Connecting=FieldOffer::BoardWire(Seen.Phase==EDevicePhase::Wire,Seen.Pin);
        const auto* Cable=Seen.Pin==-4 && Seen.Cable.IsSet() ? &Seen.Cable.GetValue() : nullptr;
        const bool Reading=Seen.Pin==-6 && Seen.Cutter.IsSet();
        const bool Cutter=Cutting() || Reading;
        const bool Wiring=Lead || Post || Board || Connecting || Cable || Cutter;
        const auto Current=Section();
        if (!Cutter || !Seen.Cutter.IsSet() || !Seen.Cutter->Confirming) Quote={};
        else if (!Quote.Matches(Current) || !Seen.Cutter->CanDelete)
        {
            // An unrecognised prompt may not be confirmed, even by a later
            // key. Dismiss the tool and let the host retire its quote.
            Clear();
            return true;
        }
        if (DeniedSubject && ((DeniedPin==-3 && !Board) || (Seen.Subject && Seen.Relevant &&
            (Wiring || DeniedPin!=-1) &&
            (Seen.Subject!=DeniedSubject || Seen.Binding!=DeniedBinding || Seen.Pin!=DeniedPin))))
        {
            Until=0.;
            DeniedSubject=0;
        }
        const bool Feedback=FPlatformTime::Seconds()<Until && !Note.IsEmpty();
        Offer={GFrameCounter,false,EditingNow,Seen.Allowed && !Seen.Verb.IsEmpty() && Keys[int32(Key::Use)].IsValid()};
        if (!Relevant && !Feedback) return false;
        const FFieldInk Ink(Session);
        const float W=Canvas.ClipX,H=Canvas.ClipY;
        const float RequestedScale=FMath::Clamp(H/900.f,.85f,1.55f)*Ink.Scale;
        const float Scale=FMath::Min3(W/560.f,H/360.f,RequestedScale);
        const FVector2D Mid(W*.5,H*.5);
        const auto Dot=Seen.Allowed ? Ink.Brass : Ink.Ivory;
        auto Mark=[&](FVector2D P,float Radius)
        {
            const float R=Radius*Scale;
            for (int I=0;I<4;++I)
            {
                const FVector2D A=P+FVector2D(I==0 ? R : I==2 ? -R : 0,I==1 ? R : I==3 ? -R : 0);
                const FVector2D B=P+FVector2D(I==1 ? -R : I==3 ? R : 0,I==0 ? R : I==2 ? -R : 0);
                HUD.DrawLine(A.X,A.Y,B.X,B.Y,Ink.Deep,3.5f*Scale);
                HUD.DrawLine(A.X,A.Y,B.X,B.Y,Dot,1.4f*Scale);
            }
        };
        if (Relevant) Mark(Mid,EditingNow ? 6.f : 4.f);
        auto Visible=[&](const FVector& P,FVector2D& Out)
        {
            return !P.ContainsNaN() && PC.ProjectWorldLocationToScreen(P,Out,true) &&
                Out.X>12 && Out.Y>12 && Out.X<W-12 && Out.Y<H-12;
        };
        if (Board && !Seen.Allowed)
        {
            FVector2D Socket;
            if (Visible(Seen.AimCm,Socket) && (Socket-Mid).Size()>12.*Scale) Mark(Socket,7.f);
        }
        if (EditingNow && !Cutter && Seen.Phase==EDevicePhase::Wire && Seen.OriginCm.IsSet())
        {
            FVector2D A,B;
            if (Visible(Seen.OriginCm.GetValue(),A))
            {
                Mark(A,8);
                if (!Cable && (!Connecting || Seen.Subject) && Visible(Seen.AimCm,B))
                {
                    const auto Delta=B-A;
                    const int Segments=FMath::Clamp(FMath::RoundToInt(Delta.Size()/(12.*Scale)),1,32);
                    for (int I=0;I<Segments;++I)
                    {
                        const auto U=A+Delta*(double(I)/Segments),V=A+Delta*((I+.52)/Segments);
                        HUD.DrawLine(U.X,U.Y,V.X,V.Y,Dot.CopyWithNewOpacity(.8f),1.4f*Scale);
                    }
                }
            }
        }
        FString Main;
        if (Relevant && Seen.Allowed && !Seen.Verb.IsEmpty())
        {
            const auto Use=Label(PC,Key::Use);
            const bool Click=(Seen.Pin==-4 || Cutter) && EditingNow && Seen.Phase==EDevicePhase::Wire &&
                PC.BoundKey(EKeys::LeftMouseButton)==EKeys::LeftMouseButton;
            if (!Use.IsEmpty()) Main=Adjusting() ? Seen.Verb :
                (Click ? TEXT("LMB / ")+Use : Use)+TEXT(" - ")+Seen.Verb;
        }
        if (Relevant && Main.IsEmpty()) Main=Seen.Reason;
        if (EditingNow && !Connecting && !Cable && !Cutter && !Seen.Part.IsEmpty() && !Main.Contains(Seen.Part))
            Main=Main.IsEmpty() ? Seen.Part : Seen.Part+TEXT("    ")+Main;
        FString Hints;
        auto Hint=[&](Key K,const TCHAR* Text)
        {
            const auto Name=Label(PC,K);
            if (!Name.IsEmpty()) Hints+= (Hints.IsEmpty() ? FString() : FString(TEXT("     ")))+Name+TEXT("  ")+Text;
        };
        FString DetailLine=Seen.Part;
        if (Cable)
        {
            const bool Terminal=Cable->Mode==ECableMode::Terminal;
            if (Terminal && Cable->Count>1)
            {
                Hint(Key::Previous,TEXT("Previous core"));
                Hint(Key::Next,TEXT("Next core"));
            }
            if (Terminal && EditingNow && Cable->Connected && Seen.OriginCm.IsSet()) Hint(Key::Wire,TEXT("Disconnect"));
            else if (EditingNow && !Adjusting() && (Cable->Mode==ECableMode::Run || Cable->Mode==ECableMode::Finish))
                Hint(Key::Wire,TEXT("Finish run"));
            if (Adjusting()) Hint(Key::Use,TEXT("Release to set"));
            if (Cable->Number>0 && Cable->Number<=Cable->Count && Cable->Count<=6)
            {
                DetailLine=FString::Printf(TEXT("%s%s   %d / %d   %s"),
                    EditingNow && Terminal ? TEXT("Selected ") : TEXT(""),*Cable->Endpoint,
                    Cable->Number,Cable->Count,*Cable->Colour);
                if (Cable->AreaMM2.IsSet() && FMath::IsFinite(*Cable->AreaMM2) && *Cable->AreaMM2>0.)
                    DetailLine+=FString::Printf(TEXT("   %.2f mm\u00b2"),*Cable->AreaMM2);
            }
            if (Cable->LengthCm.IsSet() && FMath::IsFinite(*Cable->LengthCm) && *Cable->LengthCm>=0.)
            {
                if (Cable->SlackCm.IsSet()) DetailLine+=TEXT("    Span");
                DetailLine+=FString::Printf(TEXT("    %.1f cm"),*Cable->LengthCm);
            }
            if (Cable->SlackCm.IsSet() && FMath::IsFinite(*Cable->SlackCm) && *Cable->SlackCm>=0.)
                DetailLine+=FString::Printf(TEXT("    %.1f cm slack"),*Cable->SlackCm);
        }
        if (Lead)
        {
            Hint(Key::Previous,TEXT("-5 cm"));
            Hint(Key::Next,TEXT("+5 cm"));
            Hint(Key::Wire,TEXT("Disconnect"));
            if (Main.IsEmpty()) Main=Seen.Part.IsEmpty() ? FString(TEXT("Wire")) : Seen.Part;
        }
        else if (!EditingNow && Relevant && Seen.Allowed && Seen.Subject && Seen.Pin==-1 &&
            !Seen.Part.IsEmpty() && !Seen.Verb.Contains(TEXT("Move")))
            Hint(Key::Move,TEXT("Move"));
        if (EditingNow)
        {
            if (Seen.Phase==EDevicePhase::Place)
            {
                Hint(Key::Previous,TEXT("Previous"));
                Hint(Key::Next,TEXT("Next"));
            }
            if (Seen.Phase!=EDevicePhase::Wire)
            {
                Hint(Key::RotateLeft,TEXT("Turn left"));
                Hint(Key::RotateRight,TEXT("Turn right"));
            }
            Hint(Key::Cancel,TEXT("Cancel"));
        }
        // Leave the roller and its contact with the carriage visible.
        const bool Beside=Board && Seen.RollerSeat && W>=840.f*Scale;
        // Keep the working area around the reticle free. Use the same measured
        // rows in high contrast and at larger interface scales.
        const bool Panel=Cable || Cutter || Seen.Phase==EDevicePhase::Place || Seen.Phase==EDevicePhase::Move;
        struct FReadoutRow { FString Text; FLinearColor Colour; float Factor; };
        TArray<FReadoutRow,TInlineAllocator<8>> Rows;
        const float Pad=15.f*Scale,RowHeight=26.f*Scale;
        const float RowWidth=FMath::Min(508.f*Scale,W-4.f*Pad);
        float ContentWidth=278.f*Scale;
        auto DrawPanel=[&]()
        {
            if (Rows.IsEmpty()) return;
            const float Top=H-3.f*Pad-RowHeight*Rows.Num();
            HUD.DrawRect(Ink.Deep.CopyWithNewOpacity(.96f),Pad,Top,ContentWidth+2*Pad,H-Pad-Top);
            HUD.DrawRect(Ink.Brass,Pad,Top,3.f*Scale,H-Pad-Top);
            for (int32 I=0;I<Rows.Num();++I)
            {
                const auto& Row=Rows[I];
                FCanvasTextItem Item(FVector2D(2*Pad,Top+Pad+(I+.5f)*RowHeight),
                    FText::FromString(Row.Text),GEngine->GetMediumFont(),Row.Colour);
                Item.Scale=FVector2D(Row.Factor,Row.Factor);
                Item.bCentreY=true;
                Canvas.DrawItem(Item);
            }
        };
        auto Line=[&](const FString& Text,float Offset,float Size,FLinearColor Tint)
        {
            if (Text.IsEmpty()) return;
            float X=0,Y=0;
            auto* Font=GEngine->GetMediumFont();
            HUD.GetTextSize(Text,X,Y,Font,1.f);
            if (Panel)
            {
                const bool Primary=Offset==47.f;
                const float FontScale=FMath::Min3((Primary ? 1.55f : 1.30f)*Scale,
                    RowWidth/FMath::Max(X,1.f),.91f*RowHeight/FMath::Max(Y,1.f));
                ContentWidth=FMath::Max(ContentWidth,X*FontScale);
                FReadoutRow Row{Text,Primary ? Ink.Brass : Tint,FontScale};
                if (Primary) Rows.Insert(MoveTemp(Row),0);
                else Rows.Add(MoveTemp(Row));
                return;
            }
            // Respect large text on short views wherever the measured line fits.
            const float WidthLimit=(Beside ? 300.f : 500.f)*Scale/FMath::Max(X,1.f);
            const float Factor=Wiring ? FMath::Min3(Size*RequestedScale,WidthLimit,23.f*Scale/FMath::Max(Y,1.f))
                : FMath::Min(Size*Scale,WidthLimit);
            const float Half=.5f*X*Factor+12*Scale;
            const float Centre=Mid.Y+Offset*Scale;
            const double LabelX=Mid.X+(Beside ? 240.f*Scale : 0.f);
            const float Height=FMath::Min(31*Scale,Y*Factor+8*Scale);
            HUD.DrawRect(Ink.Deep,LabelX-Half,Centre-Height*.5f,Half*2,Height);
            FCanvasTextItem Item(FVector2D(LabelX,Centre),FText::FromString(Text),Font,Tint);
            Item.Scale=FVector2D(Factor,Factor);
            Item.bCentreX=Item.bCentreY=true;
            Canvas.DrawItem(Item);
        };
        if (Cutter)
        {
            const auto Stow=Reading ? FString() : Label(PC,Key::Cancel)+TEXT("  Stow");
            if (!Current.Valid())
            {
                Offer.UseAllowed=false;
                Line(TEXT("Cable cutter"),47,1.f,Ink.Brass);
                Line(Seen.Reason.IsEmpty() ? FString(TEXT("Aim at a wire or cable")) : Seen.Reason,79,.92f,Ink.Ivory);
                Line(Stow,111,.88f,Ink.Mist);
                // The two ends fall away from the reticle on a successful cut.
                if (Feedback && DeniedPin==-5 && Seen.Binding==DeniedBinding && Note!=Seen.Reason)
                    Line(Note,143,.88f,Ink.Brass);
            }
            else
            {
                const auto& C=Seen.Cutter.GetValue();
                const bool Bundle=C.Count>1;
                FVector2D FocusPoint;
                if (Visible(Seen.AimCm,FocusPoint))
                {
                    for (const auto& Delta:C.Highlight)
                    {
                        FVector2D End;
                        if (!Delta.IsNearlyZero() && Visible(Seen.AimCm+Delta,End))
                        {
                            HUD.DrawLine(FocusPoint.X,FocusPoint.Y,End.X,End.Y,Ink.Deep,5*Scale);
                            HUD.DrawLine(FocusPoint.X,FocusPoint.Y,End.X,End.Y,Ink.Brass,2*Scale);
                        }
                    }
                    Mark(FocusPoint,8.f);
                }
                if (Reading && Main.IsEmpty())
                    Main=FString::Printf(TEXT("Shift+%s   Equip cutter     Delete   Review removal"),*Label(PC,Key::Start));
                const auto Whole=FString::Printf(TEXT("%.6f m    %d %s    %d %s"),
                    C.LengthM,C.Spans,C.Spans==1 ? TEXT("span") : TEXT("spans"),
                    C.Clips,C.Clips==1 ? TEXT("clip") : TEXT("clips"));
                if (C.Confirming)
                {
                    Offer.UseAllowed=false;
                    Line(Bundle ? TEXT("Remove this cable and all its cores?") : TEXT("Remove this wire?"),
                        47,1.f,Ink.Brass);
                    Line(Whole,79,1.f,Ink.Ivory);
                    Line(TEXT("Enter  Yes, remove     Backspace  Keep"),111,.95f,Ink.Ivory);
                    Line(Stow,143,.88f,Ink.Mist);
                }
                else
                {
                    Line(Main.IsEmpty() ? FString(TEXT("Inspect section")) : Main,47,1.f,Ink.Ivory);
                    if (Seen.Allowed)
                        Line(FString::Printf(TEXT("%.4f m   /   Cut %.4f + %.4f m    Slack %.3f m"),
                            C.LengthM,C.FromM,C.ToM,C.SlackM),79,.91f,Ink.Ivory);
                    else Line(Whole,79,.91f,Ink.Ivory);
                    FString Actions=Bundle ? Label(PC,Key::Previous)+TEXT(" / ")+Label(PC,Key::Next)+
                        TEXT("  Core     ") : FString();
                    if (C.CanDelete && !Reading) Actions+=TEXT("Delete  Review removal     ");
                    Line(Actions+Stow,111,.87f,Ink.Mist);
                    if (Feedback && Note!=Main) Line(Note,143,.88f,Ink.Brass);
                }
                const auto Show=[](const TOptional<double>& Value,const TCHAR* Unit){
                    if (!Value.IsSet() || !FMath::IsFinite(*Value)) return FString(TEXT("-- "))+Unit;
                    // Keep small measured drops and copper losses distinguishable from an open switch.
                    if (*Value!=0. && FMath::Abs(*Value)<.01)
                        return FString::Printf(TEXT("%.3g m%s"),*Value*1000.,Unit);
                    return FString::Printf(TEXT("%.3f %s"),*Value,Unit);
                };
                if (C.Number>0 && C.Number<=C.Count && C.Count<=6)
                {
                    Line(FString::Printf(TEXT("%s   %d/%d   %s    %.2f mm\u00b2    %.1f mm OD    %.4f \u03a9"),
                        Bundle ? TEXT("Cable") : TEXT("Wire"),C.Number,C.Count,*C.Colour,
                        C.AreaMM2,C.DiameterMM,C.Ohms),-111,.88f,Ink.Brass);
                    Line(FString::Printf(TEXT("A  %s      B  %s"),*C.EndA,*C.EndB),-79,.9f,Ink.Ivory);
                    if (C.Amps.IsSet() || C.DropV.IsSet() || C.LossW.IsSet())
                        Line(FString::Printf(TEXT("A to B    %s     %s     %s loss"),*Show(C.Amps,TEXT("A")),
                        *Show(C.DropV,TEXT("V")),*Show(C.LossW,TEXT("W"))),-47,1.05f,Ink.Mist);
                }
            }
            DrawPanel();
            Offer.Visible=Relevant;
            return true;
        }
        if (Cable && Cable->Mode==ECableMode::Terminal && !Adjusting())
        {
            const auto CutKey=Label(PC,Key::Start);
            if (!CutKey.IsEmpty())
            {
                const auto StowFirst=EditingNow ? Label(PC,Key::Cancel)+TEXT("   Stow to inspect or delete     ") : FString();
                Line(StowFirst+TEXT("Shift+")+CutKey+TEXT("   Wire cutter"),-47,.95f,Ink.Brass);
            }
        }
        if (Seen.Phase==EDevicePhase::Place)
            Line(TEXT("Ground rig    /    Crank, generator, switch and lamp"),-47,.95f,Ink.Brass);
        Line(Main,47,1.f,Ink.Ivory);
        // Keep the action or denial at the reticle. Idle control and wiring details come
        // from this same offer, including current only when measured.
        const bool Detail=Wiring && !DetailLine.IsEmpty() && DetailLine!=Main &&
            (!(Board || Connecting || Cable) || !Main.Contains(DetailLine));
        float Offset=80.f;
        if (Detail)
        {
            Line(DetailLine,Offset,.9f,Ink.Ivory);
            Offset+=32.f;
        }
        if (!Hints.IsEmpty())
        {
            Line(Hints,Offset,.84f,Ink.Mist);
            Offset+=32.f;
        }
        if (Feedback && Note!=Main && (!Detail || Note!=DetailLine))
            Line(Note,Offset,.88f,Ink.Brass);
        DrawPanel();
        Offer.Visible=Relevant && (!Main.IsEmpty() || EditingNow);
        return Relevant;
    }
};
}

void AWayfinderHUD::ConfigureDevices(const TArray<FKey>& Logical)
{
    CancelDevice();
    DevicePrompt.Reset();
    if (Logical.Num()==int32(WayfinderII::EDeviceInput::Cancel)+1)
        DevicePrompt=MakeShared<WayfinderII::FDevicePrompt>(Logical);
}
bool AWayfinderHUD::InspectingCable() const { return DevicePrompt && DevicePrompt->Inspecting(); }
bool AWayfinderHUD::CutterActive() const { return DevicePrompt && DevicePrompt->Cutting(); }
bool AWayfinderHUD::CutterInput(WayfinderII::EDeviceInput Action)
{
    using Key=WayfinderII::EDeviceInput;
    if (Action!=Key::DeleteSection && Action!=Key::ConfirmDelete && Action!=Key::KeepSection) return false;
    return (CutterActive() || InspectingCable()) && DeviceInput(Action);
}
bool AWayfinderHUD::DeviceActive() const { return DevicePrompt && DevicePrompt->Editing(); }
void AWayfinderHUD::CancelDevice()
{
    GroundEntry.Reset();
    CableMouse.Cancel();
    ConductorPressed=0;
    DragByMouse=false;
    if (DevicePrompt) DevicePrompt->Clear();
    PutAwayCutter();
}
bool AWayfinderHUD::CaptureConductorKey(FKey Key,EInputEvent Event)
{
    const uint8 Bit=Key==EKeys::Left ? 1 : 2;
    const bool Held=(ConductorHeld&Bit)!=0;
    if (Event==IE_Released)
    {
        ConductorHeld&=uint8(~Bit);
        return Held;
    }
    if (Event!=IE_Pressed) return Held;
    ConductorHeld&=uint8(~Bit);
    const auto* PC=Session ? Session->PC.Get() : nullptr;
    if (!PC || !DevicePrompt || !DevicePrompt->SelectableCore(*PC) || !DeviceReady()) return false;
    ConductorHeld|=Bit;
    ConductorPressed|=Bit;
    return true;
}

bool AWayfinderHUD::CaptureCableClick(EInputEvent Event)
{
    if (Event==IE_Released) return CableMouse.Release();
    if (Event!=IE_Pressed && Event!=IE_DoubleClick) return CableMouse.Captured;
    auto* PC=Session ? Session->PC.Get() : nullptr;
    // A new physical press following a lost release must never complete the old drag.
    if (CableMouse.Captured && !CableMouse.Pending.Down) CableMouse.Captured=false;
    return CableMouse.Press(PC && DevicePrompt && DevicePrompt->CableVisible(*PC) &&
        PC->BoundKey(EKeys::LeftMouseButton)==EKeys::LeftMouseButton && DeviceReady() &&
        !FFieldAccess::Read(*PC).BlocksNewInteraction());
}

bool AWayfinderHUD::DeviceAdjusting() const { return DevicePrompt && DevicePrompt->Adjusting(); }
void AWayfinderHUD::AdjustDevice(bool Released)
{
    if (!DeviceAdjusting()) return;
    if (!DeviceReady() || FScreenshotRequest::IsScreenshotRequested()) { CancelDevice(); return; }
    DevicePrompt->Adjust(*Session->PC.Get(),Released);
}

bool AWayfinderHUD::DeviceReady() const
{
    auto* PC=Session ? Session->PC.Get() : nullptr;
    auto* View=Viewport.Get();
    if (!PC || !DevicePrompt || !View || !Session->Preferences.IsValid() || Session->HUD.Get()!=this ||
        PC->GetHUD()!=this || PC->GetNetMode()!=NM_Standalone || !PC->GetPawn() ||
        PC->GetViewTarget()!=PC->GetPawn() || Session->FrontDoor ||
        !bShowHUD || CleanView || GuideOpen || Menu || Workshop || Wheel || ConstructionActive() ||
        PC->IsPaused() || PC->bShowMouseCursor || View->IgnoreInput() || !FSlateApplication::IsInitialized() ||
        !FSlateApplication::Get().IsActive()) return false;
    const auto Window=View->GetGameViewportWidget();
    if (!Window || !Window->HasKeyboardFocus() || !Window->HasMouseCapture()) return false;
    const auto Gear=FFieldAccess::Read(*PC);
    // Allow an explicit UI proof frame to show the current draft. Photo
    // capture, camera holds and physical input remain independent gates.
    const bool Proof=FScreenshotRequest::IsScreenshotRequested() && FScreenshotRequest::ShouldShowUI() &&
        CaptureFrame!=GFrameCounter && !GIsHighResScreenshot && !GIsDumpingMovie;
    return Gear.Local && !Gear.Active() && !Gear.InspectReserved && !Gear.CommandDown &&
        (!Gear.CaptureFrame || Proof);
}
bool AWayfinderHUD::DrawDevice()
{
    if (!DeviceReady() || !Canvas || Canvas->ClipX<320 || Canvas->ClipY<240 || !GEngine)
    { CancelDevice(); return false; }
    if (GroundEntry.IsSet())
    {
        const auto Request=GroundEntry.GetValue();
        auto* PC=Session->PC.Get();
        auto* Island=Session->Island();
        FVector Eye,Direction;
        // The board camera was detached last frame. Ignore its ray and the
        // discontinuity frame. Never simulate Use or carry the click into play.
        if (PC!=Request.Player.Get() || !Request.Body.IsValid() || Request.Body.Get()!=PC->GetPawn() ||
            !Island || Island->WorldId!=Request.WorldId || DeviceActive() || CutterOwner.IsValid() ||
            PC->GrappleInHand() || PC->IsRefittingReel() || FScreenshotRequest::IsScreenshotRequested() ||
            GFrameCounter<Request.Frame || GFrameCounter-Request.Frame>8 ||
            FPlatformTime::Seconds()>Request.Deadline)
            GroundEntry.Reset();
        else if (GFrameCounter>Request.Frame && GazeInteraction::Centre(*PC,Eye,Direction))
        {
            GroundEntry.Reset();
            DevicePrompt->Input(*PC,WayfinderII::EDeviceInput::Start,true);
        }
    }
    return DevicePrompt->Paint(*Session,*Canvas);
}
bool AWayfinderHUD::DeviceInput(WayfinderII::EDeviceInput Action)
{
    if (!DeviceReady()) { const bool WasActive=DeviceActive(); CancelDevice(); return WasActive; }
    if (FScreenshotRequest::IsScreenshotRequested()) return true;
    return DevicePrompt->Input(*Session->PC.Get(),Action);
}
#else
void AWayfinderHUD::ConfigureDevices(const TArray<FKey>&) {}
bool AWayfinderHUD::DeviceInput(WayfinderII::EDeviceInput) {return false;}
bool AWayfinderHUD::DeviceReady() const {return false;}
bool AWayfinderHUD::InspectingCable() const {return false;}
bool AWayfinderHUD::CutterActive() const {return false;}
bool AWayfinderHUD::CutterInput(WayfinderII::EDeviceInput) {return false;}
bool AWayfinderHUD::DeviceActive() const {return false;}
bool AWayfinderHUD::DeviceAdjusting() const {return false;}
void AWayfinderHUD::AdjustDevice(bool) {}
bool AWayfinderHUD::CaptureCableClick(EInputEvent) {return false;}
bool AWayfinderHUD::DrawDevice() {return false;}
bool AWayfinderHUD::CaptureConductorKey(FKey,EInputEvent) {return false;}
void AWayfinderHUD::CancelDevice() {}
#endif
