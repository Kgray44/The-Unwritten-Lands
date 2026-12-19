#include "ForestEdge.h"
// Native Slate art for the in-world pause page. No scene capture or additional viewport.
namespace WayfinderII::Pause
{
// Keep the semantic row intact. The icon is decorative, including on
// older diagnostic offers or a future action without a dedicated drawing.
enum class Sign { Resume, Return, New, Valley, Together, Gesture, Book, Camera, Coat, Build, Bench, Settings, Exit, Waypoint };
static Sign Icon(const FString& Label)
{
    if (Label==TEXT("Continue Journey")) return Sign::Return;
    if (Label==TEXT("Begin New Journey") || Label==TEXT("New world")) return Sign::New;
    if (Label==TEXT("Explore Verdant Valleys")) return Sign::Valley;
    if (Label==TEXT("Journey Together")) return Sign::Together;
    if (Label==TEXT("Gestures") || Label==TEXT("Field actions")) return Sign::Gesture;
    if (Label.Contains(TEXT("Journal"))) return Sign::Book;
    if (Label==TEXT("Through the Lens")) return Sign::Camera;
    if (Label==TEXT("Wardrobe")) return Sign::Coat;
    if (Label==TEXT("Build")) return Sign::Build;
    if (Label==TEXT("Workshop")) return Sign::Bench;
    if (Label==TEXT("Settings")) return Sign::Settings;
    if (Label==TEXT("Exit")) return Sign::Exit;
    return Sign::Waypoint;
}

class SSign final : public SLeafWidget
{
    Sign Shape=Sign::Waypoint;
    FLinearColor Ink;
public:
    SLATE_BEGIN_ARGS(SSign) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,Sign InShape,FLinearColor Tint)
    {
        Shape=InShape;
        Ink=Tint;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override {return {26,26};}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                  int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const FVector2f Size(G.GetLocalSize());
        const float Scale=FMath::Min(Size.X,Size.Y)/28.f;
        const auto Offset=Size*.5f-FVector2f(14,14)*Scale;
        const auto Colour=Ink*Style.GetColorAndOpacityTint();
        auto Line=[&](TArray<FVector2f> Points,float Weight=1.65f)
        {
            for (auto& P:Points) P=P*Scale+Offset;
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Colour,true,Weight*Scale);
        };
        auto Ring=[&](float X,float Y,float R)
        {
            TArray<FVector2f> P;
            P.Reserve(17);
            for (int I=0;I<=16;++I)
            {
                const float A=UE_PI*I/8.f;
                P.Add(FVector2f(X+R*FMath::Cos(A),Y+R*FMath::Sin(A)));
            }
            Line(MoveTemp(P));
        };
        switch (Shape)
        {
        case Sign::Resume:
            Line({{5,4},{15,14},{5,24}},3.f);
            Line({{14,4},{24,14},{14,24}},3.f);
            break;
        case Sign::Return:
            Line({{10,3},{4,9},{10,15}});
            Line({{5,9},{17,9},{22,12},{24,17},{21,22},{16,24},{7,24}});
            break;
        case Sign::New:
            Line({{4,24},{4,6},{17,6},{17,24},{4,24}});
            Line({{8,6},{8,24}});
            Line({{13,15},{25,15}},2.5f);
            Line({{19,9},{19,21}},2.5f);
            break;
        case Sign::Valley:
            Line({{1,23},{11,5},{17,15},{21,9},{27,23},{1,23}});
            Line({{7,13},{11,15},{14,11}}); Line({{13,21},{17,15}});
            break;
        case Sign::Together:
            Ring(10,9,4); Ring(20,11,3);
            Line({{2,23},{4,17},{10,15},{16,17},{18,23}});
            Line({{18,16},{21,16},{25,18},{26,23}});
            break;
        case Sign::Gesture:
            Line({{8,25},{3,16},{3,13},{6,14},{9,18},{7,7},{9,6},{12,13},{12,3},{14,3},{15,13},{18,5},{20,6},{19,15},{23,10},{25,12},{21,22},{18,25},{8,25}});
            break;
        case Sign::Book:
            Line({{14,7},{9,5},{2,5},{2,21},{9,21},{14,23},{19,21},{26,21},{26,5},{19,5},{14,7},{14,23}});
            Line({{20,5},{20,14},{22,12},{24,14},{24,5}});
            break;
        case Sign::Camera:
            Line({{2,9},{8,9},{10,5},{18,5},{20,9},{26,9},{26,23},{2,23},{2,9}});
            Ring(14,15,5); Line({{21,12},{23,12}});
            break;
        case Sign::Coat:
            Line({{10,3},{5,6},{1,15},{5,17},{8,12},{6,25},{22,25},{20,12},{23,17},{27,15},{23,6},{18,3},{14,9},{10,3},{18,3}});
            Line({{14,9},{14,25}});
            break;
        case Sign::Build:
            Line({{2,14},{14,3},{26,14}}); Line({{6,11},{6,24},{22,24},{22,11}});
            Line({{11,24},{11,15},{17,15},{17,24}});
            break;
        case Sign::Bench:
            Line({{3,22},{15,10},{15,6},{19,3},{22,3},{19,7},{22,10},{26,7},{26,11},{23,14},{18,14},{6,25},{3,22}});
            Line({{4,4},{8,5},{12,10},{10,12},{5,8},{4,4}});
            Line({{16,19},{22,25},{25,22},{19,16}});
            break;
        case Sign::Settings:
            Line({{2,6},{7,6}}); Line({{13,6},{26,6}}); Ring(10,6,3);
            Line({{2,14},{16,14}}); Line({{22,14},{26,14}}); Ring(19,14,3);
            Line({{2,22},{5,22}}); Line({{11,22},{26,22}}); Ring(8,22,3);
            break;
        case Sign::Exit:
            Line({{16,8},{16,4},{4,4},{4,24},{16,24},{16,20}});
            Line({{10,14},{26,14},{20,8}}); Line({{26,14},{20,20}});
            break;
        default: Line({{14,2},{23,11},{14,26},{5,11},{14,2}}); Ring(14,11,3); break;
        }
        return Layer;
    }
};
}
