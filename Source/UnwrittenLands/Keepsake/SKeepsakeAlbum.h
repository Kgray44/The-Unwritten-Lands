#pragma once

#include "BookControls.h"
#include "FieldPage.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

namespace Keepsake
{
// A single open leaf, with a print pocket and specimen mount. Wayfinder
// retains menu focus, input mappings, audio, local bookmark and return target.
class SKeepsakeAlbum final : public SLeafWidget
{
public:
    using FRequest = TFunction<void(Choice)>;
    SLATE_BEGIN_ARGS(SKeepsakeAlbum) {}
        SLATE_ARGUMENT(FRequest, RequestAction)
        SLATE_ARGUMENT(TOptional<FSlateFontInfo>, Handwriting)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        RequestAction = Args._RequestAction;
        Script = Args._Handwriting;
        SetCanTick(false);
        SetClipping(EWidgetClipping::ClipToBounds);
    }

    // Called for an acknowledged edition or grant change, never every tick.
    // Live is from RequestFrame after a fresh grant lookup. The comparison
    // happens here, never on the worker. Revoke before a turn or profile swap.
    void Present(Desk Next, const FrameTicket& Live, const FPageDecode* Decoded, int Direction,
                 bool ReducedMotion, bool HighContrast, bool Typeset, const FText& Earliest = FText::GetEmpty())
    {
        ClearPrint();
        Model = Next.Page.Open ? Next : Desk{};
        CheckTime = Model.Page.Own ? Earliest : FText::GetEmpty();
        const auto* Approved = VisiblePrint(Live,Decoded);
        Contrast = HighContrast;
        UseScript = !Typeset && !Contrast && Script.IsSet();
        const bool Linked = Model.Page.Print == Picture::Photograph || Model.Page.Print == Picture::Reproduction;
        if (Linked && Approved)
        {
            const auto Size = Approved->Size;
            if (Size.X > 0 && Size.Y > 0 && Size.X <= FieldAtlas::MaxEdge && Size.Y <= FieldAtlas::MaxEdge &&
                Approved->BGRA.Num() == int64(Size.X)*Size.Y*4)
            {
                auto* Image = UTexture2D::CreateTransient(Size.X,Size.Y,PF_B8G8R8A8,NAME_None,Approved->BGRA);
                if (Image)
                {
                    Texture.Reset(Image);
                    if (!Image->GetResource()) Image->UpdateResource();
                    Photo = MakeShared<FSlateImageBrush>(Image,FVector2D(Size.X,Size.Y));
                    Ratio = float(Size.X)/float(Size.Y);
                }
            }
        }
        if (Linked && !Photo) Model.Page.Print = Picture::Unavailable;
        Selected = Focus(Model,Selected,0);
        Flip.Begin(Direction,ReducedMotion || !Model.Page.Open || !Model.Page.Own);
        if (Flip.Moving() && !Running)
        {
            Running = true;
            RegisterActiveTimer(0.f,FWidgetActiveTimerDelegate::CreateSP(this,&SKeepsakeAlbum::Animate));
        }
        Invalidate(EInvalidateWidgetReason::Paint);
    }

    void Revoke() { Present({},{},nullptr,0,true,Contrast,true); }

    bool Invoke(Intent What)
    {
        const auto C = Command(Model,What);
        if (C == Choice::None || !RequestAction) return false;
        if (C == Choice::Exit) Revoke();
        RequestAction(C);
        return true;
    }

    bool SupportsKeyboardFocus() const override { return true; }
    FVector2D ComputeDesiredSize(float) const override { return {920,540}; }

    FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
    {
        const auto K = E.GetKey();
        if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right)
        {
            if (!E.IsRepeat()) Invoke(Intent::Leave);
        }
        else if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom)
        {
            if (!E.IsRepeat()) Invoke(Selected);
        }
        else if (K == EKeys::PageUp || K == EKeys::Gamepad_LeftShoulder) Invoke(Intent::Previous);
        else if (K == EKeys::PageDown || K == EKeys::Gamepad_RightShoulder) Invoke(Intent::Next);
        else if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left) Select(Focus(Model,Selected,-1));
        else if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right) Select(Focus(Model,Selected,1));
        else return FReply::Unhandled();
        return FReply::Handled();
    }

    FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
        Pressed = Hit(G,E);
        if (Pressed != Intent::Count) Select(Pressed);
        return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);
    }
    FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
        const auto At = Pressed;
        Pressed = Intent::Count;
        if (At != Intent::Count && Hit(G,E) == At) Invoke(At);
        return FReply::Handled();
    }
    void OnFocusLost(const FFocusEvent& E) override
    {
        Pressed = Intent::Count;
        SLeafWidget::OnFocusLost(E);
    }

    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                  int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2f Size(G.GetLocalSize());
        const float S = FMath::Min(Size.X/920.f,Size.Y/540.f);
        if (S <= 0.f) return Layer;
        const FVector2f O = (Size - FVector2f(920,540)*S)*.5f;
        const auto Tone = [](uint8 Red,uint8 Green,uint8 Blue){return FLinearColor::FromSRGBColor(FColor(Red,Green,Blue));};
        const auto Ink = Contrast ? FLinearColor::Black : Tone(28,53,44);
        const auto Paper = Contrast ? FLinearColor::White : Tone(242,234,211);
        const auto Edge = Contrast ? Ink : Tone(172,147,107);
        const auto Rust = Contrast ? Ink : Tone(132,56,35);
        const auto White = FCoreStyle::Get().GetBrush("WhiteBrush");
        auto Box = [&](int Z,float X,float Y,float W,float H,FLinearColor C,const FSlateBrush* Brush=nullptr)
        {
            FSlateDrawElement::MakeBox(Out,Layer+Z,G.ToPaintGeometry(FVector2f(W,H)*S,
                FSlateLayoutTransform(O+FVector2f(X,Y)*S)),Brush ? Brush : White,ESlateDrawEffect::None,C);
        };
        auto Line = [&](int Z,TArray<FVector2f> Points,FLinearColor C,float W)
        {
            for (auto& P : Points) P = O + P*S;
            FSlateDrawElement::MakeLines(Out,Layer+Z,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,C,true,W*S);
        };
        auto Text = [&](float X,float Y,const FString& Label,int Pt,FLinearColor C,bool Hand=false)
        {
            auto Face = Hand && UseScript ? Script.GetValue() :
                FCoreStyle::GetDefaultFontStyle(Hand && !Contrast ? "Italic" : "Regular",Pt);
            Face.Size = FMath::Max(10,FMath::RoundToInt(Pt*S));
            FSlateDrawElement::MakeText(Out,Layer+7,G.ToPaintGeometry(Size,FSlateLayoutTransform(O+FVector2f(X,Y)*S)),
                Label,Face,ESlateDrawEffect::None,C);
        };

        // Book cloth, deckled fore-edge, binding thread and paper grain.
        Box(0,5,6,910,524,Ink);
        Box(1,15,12,890,509,Edge);
        Box(2,19,14,882,506,Paper);
        for (int I=0; I<7; ++I)
        {
            const float Offset = float(I)*1.5f;
            Box(3,453+Offset,14,1.6f,433,Ink.CopyWithNewOpacity(.14f-.014f*FMath::Abs(3-I)));
        }
        for (int I=0; I<6; ++I)
            Line(4,{{456,54.f+I*67},{464,64.f+I*67}},Edge,1.4f);
        if (!Contrast)
            for (int I=0; I<34; ++I)
            {
                const float X = 36.f+(83*I)%812, Y = 28.f+(47*I)%409;
                Line(3,{{X,Y},{X+7,Y-.8f},{X+13,Y}},Edge.CopyWithNewOpacity(.13f),.8f);
            }
        const auto& Page = Model.Page;
        if (!Page.Open)
        {
            Text(320,204,TEXT("This page is closed"),23,Ink,true);
        }
        else
        {
            Text(62,41,TEXT("Field album"),25,Ink,true);
            Box(3,61,100,352,269,Edge);
            Box(4,62,101,350,267,Contrast ? Paper : Tone(227,217,192));
            if (Photo)
            {
                const float W = FMath::Min(332.f,248.f*Ratio), H = W/Ratio;
                Box(5,237-W/2,234-H/2,W,H,FLinearColor::White,Photo.Get());
            }
            else Text(94,212,Page.Print == Picture::Unavailable ? TEXT("Picture unavailable") :
                      TEXT("A pocket for a print"),17,Ink,true);
            for (float X : {61.f,413.f})
                for (float Y : {100.f,369.f})
                    Line(6,{{X+(X<200 ? 22 : -22),Y},{X,Y+(Y<200 ? 22 : -22)}},Ink,2.f);
            if (Photo) Text(63,386,Page.Print == Picture::Reproduction ?
                TEXT("Reproduction of a page") : TEXT("Photograph"),17,Ink,true);

            if (Page.Specimen != Mount::Empty)
            {
                const TCHAR* Names[] = {TEXT("Spring"),TEXT("Summer"),TEXT("Autumn"),TEXT("Winter")};
                const int Index = FMath::Clamp(int(Page.When),0,3);
                Text(496,43,FString::Printf(TEXT("%s  ·  Day %llu  ·  Year %llu"),Names[Index],
                    static_cast<unsigned long long>(Page.Day),static_cast<unsigned long long>(Page.Year)),18,Ink,true);
                Text(496,81,Page.KnownMill ? TEXT("The mill at Willowbend") : TEXT("Place unknown"),16,Rust);
                if (Page.Specimen == Mount::Original)
                {
                    // A pressed yarrow silhouette held by two narrow paper straps.
                    const auto Stem = Contrast ? Ink : Tone(88,97,51);
                    Line(4,{{640,351},{663,310},{678,250},{672,199},{702,154}},Stem,2.7f);
                    for (int I=0; I<4; ++I)
                    {
                        const float X=663.f+I*4, Y=306.f-I*24, D=(I%2 ? 1.f : -1.f);
                        Line(4,{{X,Y},{X+D*66,Y-39}},Stem,1.7f);
                        for (int J=1; J<=9; ++J)
                        {
                            FVector2f At(X+D*6*J,Y-3.55f*J);
                            Line(4,{At+FVector2f(0,-14),At,At+FVector2f(D*15,4)},Stem,1.6f);
                        }
                    }
                    for (int I=0; I<9; ++I)
                    {
                        const float X=608.f+I*19,Y=145.f+2*(I-4)*(I-4);
                        Line(4,{{674,214},{X,Y}},Stem,1.3f);
                        for (int J=0; J<6; ++J)
                        {
                            const float A=J*1.0472f,U=X+9*FMath::Cos(A),V=Y+7*FMath::Sin(A);
                            Line(5,{{U-4,V},{U,V-4},{U+4,V},{U,V+4},{U-4,V}},Stem,1.3f);
                            Box(6,U-1.5f,V-1.5f,3,3,Edge);
                        }
                    }
                    Box(6,651,279,40,9,Edge);
                    Box(6,630,333,36,9,Edge);
                    Text(497,364,TEXT("Pressed flower  ·  Original"),17,Ink,true);
                }
                else Text(497,211,TEXT("Flower  ·  Journal reference"),16,Ink,true);
                if (Page.GathererCredited) Text(497,399,Page.Own ? TEXT("Gathered by you") :
                    TEXT("Gathered by the owner"),14,Ink);
            }
            if (Page.Own && (Model.State == Stage::Paused || Model.State == Stage::Pressing))
            {
                if (Page.Specimen == Mount::Empty) Text(500,175,TEXT("Between the sheets"),21,Ink,true);
                Text(498,277,Model.State == Stage::Paused ? TEXT("Press paused") :
                    Model.Ready ? TEXT("Ready to mount") : TEXT("Still drying"),17,Rust);
                if (Model.State == Stage::Pressing && !Model.Ready && !CheckTime.IsEmpty())
                    Text(498,315,CheckTime.ToString(),15,Ink);
            }
        }
        if (Flip.Moving())
        {
            const float U=Flip.Edge(),X=30+852*U,Fold=FMath::Sin(U*UE_PI);
            for (int I=0; I<12; ++I)
            {
                const float DX=(I-6)*7.f*Fold;
                Line(8,{{X+DX,17},{X+DX+9*Fold,208},{X+DX-4*Fold,440}},
                     I<5 ? Ink.CopyWithNewOpacity(.025f*I*Fold) : Paper.CopyWithNewOpacity(Fold),8*Fold);
            }
        }
        Box(9,40,450,840,1,Edge);
        for (int I=0; I<int(Intent::Count); ++I)
        {
            const auto Item = Intent(I);
            const auto C = Command(Model,Item);
            if (C == Choice::None) continue;
            const float X = StopX(I);
            const bool Active = Item == Selected && HasKeyboardFocus();
            if (Active)
            {
                Box(5,X,502,StopX(I+1)-X-10,3,Rust);
                Line(6,{{X-9,479},{X-4,484},{X-9,489}},Rust,2.f);
            }
            Text(X+2,466,Caption(C),14,Active ? Rust : Ink);
        }
        return Layer+9;
    }
private:
    static float StopX(int I)
    {
        constexpr float Positions[]{48,166,274,461,624,786,890};
        return Positions[I];
    }
    static const TCHAR* Caption(Choice C)
    {
        switch (C)
        {
        case Choice::Back: return TEXT("Previous");
        case Choice::Forward: return TEXT("Next");
        case Choice::Press: return TEXT("Press flower");
        case Choice::Pause: return TEXT("Pause press");
        case Choice::Resume: return TEXT("Resume");
        case Choice::Release: return TEXT("Take out");
        case Choice::MountHere: return TEXT("Mount here");
        case Choice::MoveHere: return TEXT("Move here");
        case Choice::Offer: return TEXT("Share page");
        case Choice::Exit: return TEXT("Leave");
        default: return TEXT("");
        }
    }
    Intent Hit(const FGeometry& G,const FPointerEvent& Event) const
    {
        const FVector2f Size(G.GetLocalSize());
        const float S = FMath::Min(Size.X/920.f,Size.Y/540.f);
        if (S <= 0) return Intent::Count;
        const FVector2f Pos(G.AbsoluteToLocal(Event.GetScreenSpacePosition()));
        const auto P = (Pos - (Size-FVector2f(920,540)*S)*.5f)/S;
        if (P.Y >= 452 && P.Y <= 513)
            for (int I=0; I<int(Intent::Count); ++I)
                if (P.X >= StopX(I) && P.X < StopX(I+1) && Command(Model,Intent(I)) != Choice::None)
                    return Intent(I);
        return Intent::Count;
    }
    void Select(Intent Item)
    {
        Selected = Item;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    void ClearPrint()
    {
        Pressed = Intent::Count;
        Photo.Reset();
        Texture.Reset();
    }
    EActiveTimerReturnType Animate(double,float Dt)
    {
        Flip.Advance(Dt);
        Invalidate(EInvalidateWidgetReason::Paint);
        Running = Flip.Moving();
        return Running ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
    }
    Desk Model{};
    Turn Flip{};
    Intent Selected = Intent::Work, Pressed = Intent::Count;
    bool Running = false, Contrast = false, UseScript = false;
    float Ratio = 1.f;
    TOptional<FSlateFontInfo> Script;
    FText CheckTime;
    FRequest RequestAction;
    TStrongObjectPtr<UTexture2D> Texture;
    TSharedPtr<FSlateImageBrush> Photo;
};
}
