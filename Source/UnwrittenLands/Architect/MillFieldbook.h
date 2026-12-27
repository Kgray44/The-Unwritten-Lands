#pragma once
#include "../Homestead/HomeRepair.h"
#include "../Horizon.h"
#include "../UI/WayfinderII/FieldInk.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"

// The existing Wayfinder placement surface owns capture, commands, labels
// and cancellation. This read-only sheet can never receive focus or a click.
class SMillFieldbook final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMillFieldbook) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,AHorizonController* Owner,const TSharedPtr<FHomeRepairTool>& Draft)
    {
        Controller=Owner;
        Model=Draft;
        SetVisibility(EVisibility::HitTestInvisible);
        SetCanTick(false);
        ForceVolatile(true);
    }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle&,bool) const override
    {
        auto* PC=Controller.Get();
        const auto Tool=Model.Pin();
        const auto* HUD=PC ? Cast<AWayfinderHUD>(PC->GetHUD()) : nullptr;
        if (!Tool || !Tool->Book.Open() || !HUD || !HUD->Session || !HUD->Session->Preferences.IsValid() ||
            HUD->CleanView || HUD->IsFieldMenuOpen() || HUD->IsGestureWheelOpen() || PC->IsPaused() ||
            HUD->GuideOpen || HUD->CaptureFrame==GFrameCounter || PC->bShowMouseCursor ||
            (FScreenshotRequest::IsScreenshotRequested() && !FScreenshotRequest::ShouldShowUI())) return Layer;
        const auto& P=Tool->View;
        const auto& C=P.Fit;
        const auto I=Tool->Book.View();
        const WayfinderII::FFieldInk Ink(*HUD->Session);
        const FVector2f Size(Geo.GetLocalSize());
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        if (W<=0 || H<=0 || Size.X<400 || Size.Y<280) return Layer;
        const float S=FMath::Min3(Size.X/710.f,Size.Y/420.f,FMath::Max(1.f,Ink.Scale));
        const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(13*S));
        const auto Box=[&](FVector2f At,FVector2f Ext,FLinearColor Tint)
        {
            FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(Ext,FSlateLayoutTransform(At)),
                FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Tint);
        };
        const auto Text=[&](FVector2f At,const FString& Label,FLinearColor Tint)
        {
            FSlateDrawElement::MakeText(Out,++Layer,Geo.ToPaintGeometry(FVector2f(540,30)*S,FSlateLayoutTransform(At)),
                Label,Font,ESlateDrawEffect::None,Tint);
        };
        const auto Stroke=[&](FVector2f A,FVector2f B,FLinearColor Tint,float Thick)
        {
            TArray<FVector2f> Ends{A,B};
            FSlateDrawElement::MakeLines(Out,++Layer,Geo.ToPaintGeometry(),MoveTemp(Ends),ESlateDrawEffect::None,Tint,true,Thick*S);
        };
        const FVector2f Paper(22*S,22*S);
        Box(Paper,FVector2f(535,89)*S,Ink.Ivory);
        Box(Paper,FVector2f(5,89)*S,C.Ready() ? Ink.Pine : Ink.Deep);
        Text(Paper+FVector2f(17,7)*S,FString::Printf(TEXT("MILL   /   %d of %d mm      L %.0f    R %.0f mm"),
            I.Draft.Size.Length,I.Seen.Stock.Length,C.Left.Along,C.Right.Along),Ink.Deep);
        Text(Paper+FVector2f(17,33)*S,Tool->Message,Ink.Deep);
        FString Next=Tool->Book.Bypass() ? TEXT("Free    ·    Aim along the timber to mark length") :
            TEXT("Align for free adjustment    ·    Cancel keeps the timber");
        if (P.CanAlign)
            Next=P.Alternative.X ? FString::Printf(TEXT("Socket    ·    Shift %+d mm for a clear fit"),P.Alternative.X) :
                FString(TEXT("Align to Socket for a checked fit"));
        Text(Paper+FVector2f(17,59)*S,Next,Ink.Pine);
        const auto Mark=[&](HomeSpan::Point Q,bool Failed,const TCHAR* End)
        {
            FVector2D Pixel;
            if (!PC->ProjectWorldLocationToScreen(Tool->Origin+HomeRepair::Vector(Q),Pixel,true)) return;
            const FVector2f At(float(Pixel.X*Size.X/W),float(Pixel.Y*Size.Y/H));
            if (At.X<14*S || At.X>Size.X-14*S || At.Y<14*S || At.Y>Size.Y-145*S) return;
            const FVector2f X(9*S,0),Y(0,9*S);
            const FVector2f Rim[]={At-X,At-Y,At+X,At+Y,At-X};
            for (int J=1; J<5; ++J)
            {
                Stroke(Rim[J-1],Rim[J],Ink.Deep,6);
                Stroke(Rim[J-1],Rim[J],Failed ? Ink.Brass : Ink.Ivory,2);
            }
            if (Failed)
            {
                for (int J=-1;J<=1;++J) Stroke(At-X+Y+X*float(J),At+X-Y+X*float(J),Ink.Brass,2);
                const FVector2f Tag(FMath::Clamp(At.X-64*S,6*S,Size.X-146*S),At.Y+16*S);
                Box(Tag,FVector2f(140,27)*S,Ink.Deep);
                Text(Tag+FVector2f(6,2)*S,End,Ink.Brass);
            }
        };
        const auto Bad=[&](const HomeSpan::Contact& End)
        {
            return End.Along<I.Seen.Seats.Minimum || End.Across<I.Seen.Seats.MinWidth;
        };
        const auto Label=[&](const HomeSpan::Contact& End)
        {
            if (C.Reason==HomeSpan::Block::Turn) return TEXT("Turn to align");
            if (End.Along<I.Seen.Seats.Minimum) return TEXT("End too short");
            return TEXT("Off centre");
        };
        if (C.Reason!=HomeSpan::Block::Aim && C.Reason!=HomeSpan::Block::Invalid)
        {
            if (Tool->LeftVisible) Mark(P.Left,Bad(C.Left),Label(C.Left));
            if (Tool->RightVisible) Mark(P.Right,Bad(C.Right),Label(C.Right));
            if (C.Reason==HomeSpan::Block::Collision && Tool->Obstruction.IsSet())
            {
                const FVector Here=Tool->Obstruction.GetValue();
                Mark({Here.X,Here.Y,Here.Z},true,TEXT("Space in use"));
            }
        }
        return Layer;
    }
private:
    TWeakObjectPtr<AHorizonController> Controller;
    TWeakPtr<FHomeRepairTool> Model;
};
