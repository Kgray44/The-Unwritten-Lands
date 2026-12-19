#pragma once

#include "FieldInk.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

namespace WayfinderII
{
// A broken horizon, low sun and two coastal birds. All strokes stay small
// beside the living coast. No imported texture or full-screen material.
class SHeadland final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SHeadland) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor Color) { Ink=Color; SetCanTick(false); }
    FVector2D ComputeDesiredSize(float) const override { return {184,62}; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const FLinearColor Color=Ink*Style.GetColorAndOpacityTint();
        auto Draw=[&](TArray<FVector2f> P,float Width){
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Color,true,Width);
        };
        TArray<FVector2f> Sun;
        for (int I=0;I<=32;++I)
        {
            float A=UE_PI*I/32.f;
            Sun.Add({72.f-20.f*FMath::Cos(A),42.f-20.f*FMath::Sin(A)});
        }
        Draw(MoveTemp(Sun),1.6f);
        Draw({{2,43},{24,39},{32,32},{46,36},{61,43},{102,43},{124,37},{132,33},{145,39},{175,42}},2.f);
        Draw({{34,48},{98,48}},1.3f);
        Draw({{65,52},{84,52}},1.6f);
        Draw({{69,56},{76,56}},1.4f);
        Draw({{99,16},{109,17},{115,21},{122,14},{135,10}},2.3f);
        Draw({{140,21},{147,24},{152,22},{159,22}},1.6f);
        return Layer;
    }
private:
    FLinearColor Ink;
};
}
