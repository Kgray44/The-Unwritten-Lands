#pragma once

#include "NativeFitting.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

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
    Advice Fit,FLinearColor Thread,float Scale,OfferButton&& Offer)
{
    if (!Draft.Open) return;
    const auto& P=Draft.Choice.Shape;
    const auto L=Cut(P,Stock.Width,Stock.Length);
    auto Button=[&](Action A,FString Name,bool Selected=false,bool Enabled=true)
    {
        Offer(A,Bath{},MoveTemp(Name),Selected,Enabled,TSharedPtr<SWidget>{});
    };
    for (const auto& Sample:Palette)
    {
        const Design Option{P,Sample.Dye};
        TSharedPtr<SWidget> Patch=SNew(SClothSample,Option,Thread,Scale);
        Offer(Action::Dye,Sample.Dye,Sample.Name,Draft.Choice.Color==Sample.Dye,
            Sample.Dye.Covers(1),Patch);
    }
    Button(Action::Compare,Draft.Original ? TEXT("Show my cut") : TEXT("See what I wore"),Draft.Original);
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
    const bool Ready=!Draft.Original && Stock.Cloth.Valid() && L.Error==Problem::None &&
        Draft.Choice.Color.Covers(L.Sewn) && Fit==Advice::Ready;
    Button(Action::Confirm,FString::Printf(TEXT("Cut %d cm  ·  %.2f m²  ·  one dye"),P.Length/10,L.Sewn/1.e6),
        false,Ready);
}

inline FString Guidance(const TryOn& D,const Piece& S,Advice Fit)
{
    const auto& P=D.Choice.Shape;
    const auto L=Cut(P,S.Width,S.Length);
    if (D.Original) return TEXT("Showing your outfit. Your alterations are still here.");
    if (L.Error==Problem::Width) return L.At==Part::LeftArm ?
        TEXT("Both sleeves need a wider strip. Keep the grain running down.") : TEXT("Choose a wider piece.");
    if (L.Error==Problem::Yardage) return P.Lined ? TEXT("Try it without the lining.") : TEXT("Choose a longer piece.");
    if (L.Error!=Problem::None) return TEXT("Check the matched edges and direction of the cloth.");
    if (!D.Choice.Color.Covers(L.Sewn)) return TEXT("Choose a dye bath large enough for these panels.");
    switch (Fit)
    {
    case Advice::RollCape: return TEXT("Roll the cape to clear the straps.");
    case Advice::OuterStrap: return TEXT("Try the outer strap route.");
    case Advice::MoreEase: return TEXT("Try a roomier cut.");
    case Advice::ShorterHem: return TEXT("Shorten the hem for sitting.");
    case Advice::DifferentSleeve: return TEXT("Try another sleeve size.");
    case Advice::StowPack: return TEXT("Stow the pack and check the harness again.");
    case Advice::MissingContact: return TEXT("Check the fit on the moving wearer first.");
    default: break;
    }
    if (D.Page==Depth::PatternDesign)
        return FString::Printf(TEXT("%d panels · %d mm seams · %d offcuts · %.3f m² waste"),
            L.Count,P.Allowance,L.Returned,L.Waste/1.e6);
    return FString::Printf(TEXT("%d cm long · %s down · %.0f g dry cloth"),P.Length/10,
        P.Down==Grain::WarpDown ? TEXT("warp") : TEXT("weft"),L.Sewn*S.Cloth.Gsm/1.e6);
}
}
