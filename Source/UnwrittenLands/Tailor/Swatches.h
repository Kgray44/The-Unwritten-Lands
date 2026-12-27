#pragma once

#include "NativeFitting.h"
#include "FittingInput.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Styling/CoreStyle.h"

namespace Tailor
{
// Illustration slot of the existing SFitting button. Focus ring, activation,
// text scale, high contrast and user navigation belong to its parent.
// Fixed weave with stitched selvage. No animation, timer or thumbnail scene.
class SClothSample final : public SLeafWidget
{
    FLinearColor Base,Thread;
    float Scale=1.f;
    Grain Direction{};
public:
    SLATE_BEGIN_ARGS(SClothSample) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,const Design& Sample,FLinearColor InThread,float InScale)
    {
        Base=DyeColor(Sample.Color.Rgb);
        Thread=InThread;
        Scale=InScale;
        Direction=Sample.Shape.Down;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override { return {104.*Scale,48.*Scale}; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const FVector2f Size(G.GetLocalSize());
        if (Size.X<8 || Size.Y<8) return Layer;
        const auto Tint=Style.GetColorAndOpacityTint();
        auto Stroke=[&](FVector2f A,FVector2f B,FLinearColor Color,float Width)
        {
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),TArray<FVector2f>{A,B},
                ESlateDrawEffect::None,Color*Tint,true,Width);
        };
        Stroke({0,Size.Y*.5f},{Size.X,Size.Y*.5f},Base,Size.Y);
        ++Layer;
        const bool Vertical=Direction==Grain::WarpDown;
        for (int I=1; I<24; ++I)
        {
            const float U=float(I)/24.f;
            const float X=U*Size.X, Y=U*Size.Y;
            Stroke(Vertical ? FVector2f(X,0) : FVector2f(0,Y),
                Vertical ? FVector2f(X,Size.Y) : FVector2f(Size.X,Y),
                (I%2 ? FLinearColor::White : FLinearColor::Black).CopyWithNewOpacity(.13f),1.f);
        }
        ++Layer;
        for (int I=0;I<10;++I)
        {
            const float X=(float(I)+.15f)*Size.X/10.f;
            Stroke({X,.8f*Size.Y},{X+Size.X*.065f,.8f*Size.Y},Thread,1.6f*Scale);
        }
        return Layer;
    }
};

struct FNamedBath
{
    FString Name;
    Bath Dye;
};

// Call in SFitting's coat section, only while a local bench quote exists.
// Offer appends to SFitting's focus list, remembering a stable (Action,Lot).
// Bind the same action dispatcher to the owner's remapped shortcuts.
// No raw keys, new input context, top-level modal or new camera.
template<class OfferButton>
void OfferCloth(const TryOn& Draft,TConstArrayView<FNamedBath> Palette,const Piece& Stock,
    Advice Fit,bool Presented,SwatchKeys& Keys,FLinearColor Thread,float Scale,OfferButton&& Offer)
{
    if (!Draft.Open) return;
    const auto& P=Draft.Choice.Shape;
    const auto L=Cut(P,Stock.Width,Stock.Length);
    auto Button=[&](Action A,FString Name,bool Selected=false,bool Enabled=true)
    {
        if (const auto Focus=Keys.Resolve(A))
            Offer(*Focus,A,Bath{},MoveTemp(Name),Selected,Enabled,TSharedPtr<SWidget>{});
    };
    for (const auto& Sample:Palette)
    {
        const Design Option{P,Sample.Dye};
        TSharedPtr<SWidget> Patch=SNew(SClothSample,Option,Thread,Scale);
        if (const auto Focus=Keys.Resolve(Action::Dye,Sample.Dye.Lot))
            Offer(*Focus,Action::Dye,Sample.Dye,Sample.Name,Draft.Choice.Color==Sample.Dye,
                Sample.Dye.Covers(1),Patch);
    }
    Button(Action::Compare,Draft.Original ? TEXT("Show new dye") : TEXT("Before dye"),Draft.Original);
    Button(Action::DepthNext,Draft.Page==Depth::Simple ? TEXT("Edit construction") :
        Draft.Page==Depth::Construction ? TEXT("Inspect pattern") : TEXT("Back to simple"));
    if (Draft.Page!=Depth::Simple && P.Product==Use::Jacket)
    {
        Button(Action::Pockets,TEXT("Patch pockets"),P.Pockets);
        Button(Action::Lining,TEXT("Canvas lining"),P.Lined);
    }
    const int Low=P.Product==Use::Jacket ? 500 : 200, High=P.Product==Use::Jacket ? 1000 : 5000;
    Button(Action::Shorter,TEXT("Shorten 2 cm"),false,P.Length>=Low+20);
    Button(Action::Longer,TEXT("Lengthen 2 cm"),false,P.Length<=High-20);
    Button(Action::Undo,TEXT("Undo alteration"),false,Draft.Undo.has_value());
    Button(Action::Cancel,TEXT("Leave cloth uncut"));
    const bool Ready=CanCut(Draft,Stock,Fit,Presented);
    Button(Action::Confirm,FString::Printf(TEXT("Cut %d mm  ·  %.2f m²  ·  one dye"),P.Length,L.Sewn/1.e6),
        false,Ready);
}

inline FString Guidance(const TryOn& D,const Piece& S,Advice Fit)
{
    const auto& P=D.Choice.Shape;
    const auto L=Cut(P,S.Width,S.Length);
    if (D.Original) return TEXT("Showing the previous dye. Your alterations are still here.");
    if (L.Error==Problem::Width) return L.At==Part::LeftArm ?
        TEXT("Both sleeves need a wider strip. Keep the grain running down.") : TEXT("Choose a wider piece.");
    if (L.Error==Problem::Yardage) return P.Lined ? TEXT("Try it without the lining.") : TEXT("Choose a longer piece.");
    if (L.Error!=Problem::None) return TEXT("Check the matched edges and direction of the cloth.");
    if (!D.Choice.Color.Covers(L.Sewn)) return TEXT("Choose a dye bath large enough for these panels.");
    switch (Fit)
    {
    case Advice::TryRidge: return TEXT("Choose the Ridge tunic to try this dye.");
    case Advice::RollCape: return TEXT("Roll the cape to clear the straps.");
    case Advice::OriginalStrap: return TEXT("Try the original strap route.");
    case Advice::OuterStrap: return TEXT("Try the outer strap route.");
    case Advice::MoreEase: return TEXT("Try a roomier cut.");
    case Advice::ShorterHem: return TEXT("Shorten the hem for sitting.");
    case Advice::DifferentSleeve: return TEXT("Try another sleeve size.");
    case Advice::FoldWing: return TEXT("Fold the wing and check the harness again.");
    case Advice::StowPack: return TEXT("Stow the pack and check the harness again.");
    case Advice::MissingContact: return TEXT("Check the fit on the moving wearer first.");
    default: break;
    }
    if (D.Page==Depth::PatternDesign)
        return FString::Printf(TEXT("%d panels · %d mm seams · %d offcuts · %.3f m² waste"),
            L.Count,P.Allowance,L.Returned,L.Waste/1.e6);
    return FString::Printf(TEXT("%d mm long · %s down · %.0f g dry cloth"),P.Length,
        P.Down==Grain::WarpDown ? TEXT("warp") : TEXT("weft"),L.Sewn*S.Cloth.Gsm/1.e6);
}

// The same rectangles that reach Artisan. Stock length runs left to right
// so a narrow wardrobe column can show both sleeves and the full remnant.
class SCuttingTable final : public SLeafWidget
{
    Layout Plan;
    FLinearColor Face,Edge,Remnant;
    int Width=1,Length=1;
    float Scale=1.f;
public:
    SLATE_BEGIN_ARGS(SCuttingTable) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,const Design& D,const Piece& S,FLinearColor Seam,FLinearColor Spare,float Size)
    {
        Plan=Cut(D.Shape,S.Width,S.Length);
        Width=S.Width;
        Length=S.Length;
        Face=DyeColor(D.Color.Rgb);
        Edge=Seam;
        Remnant=Spare;
        Scale=Size;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override { return {240.*Scale,106.*Scale}; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        if (Plan.Error!=Problem::None) return Layer;
        const FVector2f Size(G.GetLocalSize());
        const float Unit=FMath::Min(Size.X/float(Length),Size.Y/float(Width));
        const auto Start=(Size-FVector2f(float(Length),float(Width))*Unit)*.5f;
        auto Patch=[&](Rect R,FLinearColor Tint)
        {
            const auto Origin=Start+FVector2f(float(R.Y),float(R.X))*Unit;
            const auto Extent=FVector2f(float(R.Length),float(R.Width))*Unit;
            if (Extent.X<=1 || Extent.Y<=1) return;
            FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(Extent-FVector2f(1,1),FSlateLayoutTransform(Origin)),
                FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Tint*Style.GetColorAndOpacityTint());
        };
        Patch({0,0,Width,Length},Edge.CopyWithNewOpacity(.22f));
        ++Layer;
        for (int I=0;I<Plan.Count;++I)
            Patch(Plan.Panels[I].Cut,Plan.Panels[I].Lining ? Face.CopyWithNewOpacity(.55f) : Face);
        for (int I=0;I<Plan.Returned;++I) Patch(Plan.Offcuts[I],Remnant);
        return Layer;
    }
};

// Place this group in the coat section of SFitting. Pass the existing
// Button and Text factories, so the group's buttons join the same focus
// history, layout version checks, scroll viewport and keyboard/pad path.
template<class InkStyle,class MakeButton,class MakeText,class OnPress>
TSharedRef<SWidget> FittingGroup(const TryOn& Draft,TConstArrayView<FNamedBath> Palette,
    const Quote& Painted,Advice Fit,bool Presented,SwatchKeys& Keys,const InkStyle& Ink,
    MakeButton&& Button,MakeText&& Text,OnPress Dispatch)
{
    auto Group=SNew(SVerticalBox);
    auto Samples=SNew(SUniformGridPanel);
    auto Actions=SNew(SUniformGridPanel);
    TSharedPtr<SWidget> ConfirmButton;
    int Swatches=0,Controls=0;
    const auto& Stock=Painted.Source;
    OfferCloth(Draft,Palette,Stock,Fit,Presented && Painted.Style==Draft.Choice,Keys,Ink.Ivory,Ink.Scale,
        [&](WayfinderII::FitKey Focus,Action A,Bath Dye,FString Name,bool Selected,bool Enabled,TSharedPtr<SWidget> Art)
        {
            auto Press=[Dispatch,A,Dye,Painted]() mutable { Dispatch(A,Dye,Painted); };
            auto Control=Button(Focus,MoveTemp(Name),MoveTemp(Press),Selected,TArray<FLinearColor>{},Enabled,Art);
            if (A==Action::Dye)
            {
                Samples->AddSlot(Swatches%2,Swatches/2)[Control];
                ++Swatches;
            }
            else if (A==Action::Confirm) ConfirmButton=Control;
            else
            {
                Actions->AddSlot(Controls%2,Controls/2)[Control];
                ++Controls;
            }
        });
    Group->AddSlot().AutoHeight()[Samples];
    Group->AddSlot().AutoHeight().Padding(0,6)[Text(Guidance(Draft,Stock,Fit),Ink.Ivory,15)];
    if (Draft.Page!=Depth::Simple)
        Group->AddSlot().AutoHeight()[SNew(SCuttingTable,Draft.Choice,Stock,Ink.Brass,Ink.Pine,Ink.Scale)];
    Group->AddSlot().AutoHeight()[Actions];
    if (ConfirmButton) Group->AddSlot().AutoHeight().Padding(0,4)[ConfirmButton.ToSharedRef()];
    return Group;
}
}
