#pragma once
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
namespace WayfinderII::Pause
{
class SForestEdge final : public SLeafWidget
{
    float Fraction=.5f;
    bool Contrast=false;
public:
    SLATE_BEGIN_ARGS(SForestEdge) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,float InFraction,bool Bold)
    {
        Fraction=InFraction;
        Contrast=Bold;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                  int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const FVector2f Size(G.GetLocalSize());
        const float W=Size.X*Fraction;
        const auto Dark=Contrast ? FLinearColor::Black : FLinearColor::FromSRGBColor(FColor(6,19,19));
        const auto Pine=Contrast ? Dark : FLinearColor::FromSRGBColor(FColor(13,44,37));
        const auto Ink=Style.GetColorAndOpacityTint();
        TArray<FSlateGradientStop> Stops;
        auto Stop=[&](float X,FLinearColor Tint,float Alpha)
        {
            Stops.Emplace(FVector2f(X,0.f),Tint.CopyWithNewOpacity(Alpha)*Ink);
        };
        Stop(0,Dark,1);
        Stop(W*.65f,Pine,Contrast ? 1.f : .96f);
        Stop(W,Dark,Contrast ? 1.f : .91f);
        Stop(W+Size.X*.058f,Dark,.55f);
        Stop(W+Size.X*.135f,Dark,.095f);
        Stop(W+Size.X*.19f,Dark,0.f);
        FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),MoveTemp(Stops),Orient_Vertical);
        if (Contrast) return Layer;
        // Decorative contour strokes occupy the margin, never the playable view.
        for (int J=0;J<9;++J)
        {
            TArray<FVector2f> Points;
            Points.Reserve(33);
            for (int I=0;I<=32;++I)
            {
                const float T=I/32.f;
                const float Bend=.035f*FMath::Sin(8*T+.18f*J)+.013f*FMath::Cos(20*T+.32f*J);
                Points.Add(FVector2f(W*(.90f+J*.022f+Bend),Size.Y*T));
            }
            FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,FLinearColor(.68f,.81f,.64f,J==4 ? .105f : .044f)*Ink,true,1.f);
        }
        return Layer+1;
    }
};

}
