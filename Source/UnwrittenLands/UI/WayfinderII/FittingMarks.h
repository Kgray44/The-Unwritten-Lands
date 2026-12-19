#pragma once
#include "../../Identity/CreatorFitting.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

namespace WayfinderII
{
// The cut of each garment is read beside its dye. The actual cloth stays
// on the live preview character. No secondary scene or generated thumbnail.
class SFittingMark final : public SLeafWidget
{
    Identity::FCreatorOption Option{};
    FLinearColor Outline;
public:
    SLATE_BEGIN_ARGS(SFittingMark) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,Identity::FCreatorOption InOption,FLinearColor InOutline)
    {
        Option=InOption;
        Outline=InOutline;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override { return {46,42}; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        using namespace Identity;
        using Point=FVector2f;
        const Point Size(G.GetLocalSize());
        const float S=FMath::Min(Size.X/48.f,Size.Y/44.f);
        const auto Color=Outline*Style.GetColorAndOpacityTint();
        auto Stroke=[&](TArray<Point> Points,float Width=2.f){
            for (auto& P:Points) P=Size*.5f+P*S;
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Color,true,FMath::Max(1.f,S*Width));
        };
        const int Id=Option.Item;
        if (Option.bRemoves)
        {
            Stroke({{-10,-10},{10,10}});
            Stroke({{10,-10},{-10,10}});
        }
        else switch (Option.Slot)
        {
        case Coat:
        {
            const float Hem=Id==0 ? 18.f : 12.f;
            Stroke({{-7,-17},{-16,-12},{-21,4},{-14,7},{-10,-2},{-12,Hem},{12,Hem},
                    {10,-2},{14,7},{21,4},{16,-12},{7,-17},{0,-10},{-7,-17}});
            Stroke({{-10,5},{10,5}});
            if (Id) Stroke({{0,-10},{0,Hem}});
            else Stroke({{-4,5},{-1,10},{-4,15}});
            break;
        }
        case Mantle:
            Stroke({{-6,-17},{-12,-11},{-20,14},{-12,17},{0,19},{12,17},{20,14},{12,-11},{6,-17},{-6,-17}});
            Stroke({{-10,-11},{0,-6},{10,-11}});
            Stroke({{0,-6},{-6,16}});
            Stroke({{0,-6},{7,16}});
            break;
        case Footwear:
        {
            const float Top=Id==1 ? 0.f : -17.f;
            Stroke({{-15,Top},{-2,Top},{-1,1},{5,6},{15,8},{18,12},{18,15},{-15,15},{-15,Top}});
            Stroke({{-15,11},{16,11}});
            if (Id!=1) Stroke({{-15,-11},{-2,-11}});
            Stroke({{-7,2},{0,1}});
            break;
        }
        case Hat:
        {
            const float Edge=Id==1 ? 22.5f : Id==3 ? 21.2f : Id==4 ? 19.6f : 17.3f;
            Stroke({{-14,5},{-12,-6},{-9,-10},{0,-9},{9,-10},{12,-6},{14,5}});
            const float Tip=Id==4 ? -3.f : Id==3 ? 8.f : 4.f;
            Stroke({{-Edge,4},{-14,3},{0,5},{14,3},{Edge,Tip},{13,9},{0,11},{-13,9},{-Edge,4}});
            Stroke({{-13,-1},{0,1},{13,-1}});
            break;
        }
        case TrailPack:
            Stroke({{-14,13},{-14,-9},{-9,-15},{9,-15},{14,-9},{14,13},{10,17},{-10,17},{-14,13}});
            Stroke({{-6,-15},{-4,-19},{4,-19},{6,-15}});
            Stroke({{-14,-7},{0,-2},{14,-7}});
            Stroke({{-8,11},{-8,3},{8,3},{8,11},{-8,11}});
            break;
        case Face:
        {
            const float W=Id==1 ? 11.f : Id==2 ? 16.f : 13.f;
            Stroke({{0,-18},{W*.7f,-16},{W,-8},{W,4},{W*.7f,12},{4,17},{-4,17},{-W*.7f,12},
                    {-W,4},{-W,-8},{-W*.7f,-16},{0,-18}});
            break;
        }
        case Cut:
        {
            const float End=Id==1 ? 5.f : Id==2 ? 18.f : 11.f;
            Stroke({{-14,End},{-12,-6},{-7,-14},{0,-17},{10,-12},{14,End}});
            Stroke({{-9,End-3},{-6,-4},{2,-9},{7,End}});
            break;
        }
        case Brows:
            for (float Sign:{-1.f,1.f})
            {
                Stroke({{4*Sign,-1},{12*Sign,-5},{19*Sign,-2}},Id==1 ? 1.4f : Id==2 ? 4.f : 2.6f);
                Stroke({{5*Sign,7},{10*Sign,4},{16*Sign,5}},1.25f);
            }
            break;
        default: break;
        }
        return Layer;
    }
};
}
