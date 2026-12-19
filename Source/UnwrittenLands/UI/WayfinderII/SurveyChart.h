#pragma once

#include "FieldInk.h"
#include "../../Exploration/JourneyMap.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "SurveyPage.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"

namespace WayfinderII
{
class SSurveyChart final : public SCompoundWidget
{
    TSharedPtr<FWayfinderSession> Session;
    Journey::FMapAccess Access;
    Journey::FMapSheet Sheet;
    Journey::FMapLive Current;
    TOptional<Journey::FMapRecord> Record;
    TFunction<void()> Back;
    FVector2D Centre=FVector2D::ZeroVector;
    FVector2D Down=FVector2D::ZeroVector;
    float Zoom=4.f;
    bool Loaded=false,Dragging=false;
    int SelectedPlace=INDEX_NONE;
    SurveyPage Page;
    TSharedPtr<SBox> Reader;
    TSharedPtr<SScrollBox> Scroll;
    TSharedPtr<std::atomic<bool>,ESPMode::ThreadSafe> Stop;
    TOptional<FVector> Lens;
    float Bearing=0.f;
    FVector2D SavedCentre=FVector2D::ZeroVector;
    void CloseReader()
    {
        if (Stop) Stop->store(true);
        Stop.Reset();
        Lens.Reset();
        if (Page.Index>=0) Centre=SavedCentre;
        Page.Index=-1;
        Record.Reset();
        Scroll.Reset();
        if (Reader) Reader->SetContent(SNullWidget::NullWidget);
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    void Turn(int Step);
    void ShowRecord(const FString& Title,const FString& Text,TSharedPtr<SWidget> Picture={});
    void RequestPrint(int Index);
    void Leave()
    {
        if (Page.Index>=0) CloseReader();
        else { Clear(); Back(); }
    }
    static FVector2D Plane(FVector Point) { return {Point.Y,-Point.X}; }
    FVector2D At(FVector Point,FVector2D Size) const { return FVector2D(Size.X*(Page.Index>=0 ? .23 : .5),Size.Y*.5)+(Plane(Point)-Centre)*Zoom; }
    void Clear()
    {
        CloseReader();
        Current={};
        Sheet={};
        SelectedPlace=INDEX_NONE;
        Loaded=false;
        Access={};
    }
    bool Sync()
    {
        using namespace Journey;
        auto* PC=Session->PC.Get();
        const auto Live=Access.Live(PC);
        if (Live.State==EMapState::Unavailable || !Session->HUD.IsValid() || !Session->HUD->IsFieldMenuOpen())
        { Clear(); return false; }
        const bool Changed=!Loaded || Live.Revision!=Current.Revision;
        const bool Redraw=Changed || Live.Selected!=Current.Selected || Live.State!=Current.State ||
            Live.Walker!=Current.Walker || Live.PersonalPin!=Current.PersonalPin;
        if (Changed && !Access.Read(PC,Sheet)) { Clear(); return false; }
        if (Changed || Live.Selected!=Current.Selected)
        {
            CloseReader();
            SelectedPlace=Sheet.Places.IndexOfByPredicate([&](const auto& Place){ return Place.Id==Live.Selected; });
        }
        if (!Loaded)
        {
            if (Live.Walker) Centre=Plane(*Live.Walker);
            else if (Sheet.Bounds) Centre=FVector2D(2.*(Sheet.Bounds->Max.Y+Sheet.Bounds->Min.Y+1),
                -2.*(Sheet.Bounds->Max.X+Sheet.Bounds->Min.X+1));
        }
        Current=Live;
        Loaded=true;
        if (Redraw) Invalidate(EInvalidateWidgetReason::Paint);
        return true;
    }
    EActiveTimerReturnType Check(double,float)
    {
        if (Sync()) return EActiveTimerReturnType::Continue;
        Invalidate(EInvalidateWidgetReason::Paint);
        return EActiveTimerReturnType::Stop;
    }
    static bool Inside(double Y,double H) { return Y>=85. && Y<H-80.; }
    static bool InChart(FVector2D P,FVector2D Size)
    {
        return Inside(P.Y,Size.Y) && P.X>=0 && P.X<Size.X;
    }
    void Pick(int I)
    {
        if (!Sheet.Places.IsValidIndex(I)) return;
        const auto Id=Sheet.Places[I].Id;
        const bool Again=Current.Selected==Id;
        if (Access.Activate(Session->PC.Get(),Id) && Sync() && Sheet.Places.IsValidIndex(SelectedPlace))
        {
            Centre=Plane(Sheet.Places[SelectedPlace].At);
            if (Again) Turn(0);
        }
    }
    void Magnify(float Factor,FVector2D Offset)
    {
        const float Old=Zoom;
        Zoom=FMath::Clamp(Zoom*Factor,.5f,32.f);
        Centre+=Offset*(1./Old-1./Zoom);
        Invalidate(EInvalidateWidgetReason::Paint);
    }
public:
    ~SSurveyChart() override { if (Stop) Stop->store(true); }
    SLATE_BEGIN_ARGS(SSurveyChart) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FWayfinderSession> Player,Journey::FMapAccess Bound,TFunction<void()> Close)
    {
        Session=Player;
        Access=Bound;
        Back=MoveTemp(Close);
        SetClipping(EWidgetClipping::ClipToBounds);
        SetCanTick(false);
        ChildSlot.Padding(0,85,0,80)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(.46f)[SNullWidget::NullWidget]
            +SHorizontalBox::Slot().FillWidth(.54f)[SAssignNew(Reader,SBox)]
        ];
        Sync();
        RegisterActiveTimer(.4f,FWidgetActiveTimerDelegate::CreateSP(this,&SSurveyChart::Check));
    }
    FVector2D ComputeDesiredSize(float) const override { return {720,440}; }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
    {
        const auto K=E.GetKey();
        if (K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right || K==EKeys::F10)
        { if (!E.IsRepeat()) Leave(); return FReply::Handled(); }
        if (Page.Index>=0)
        {
            if (K==EKeys::Left || K==EKeys::Gamepad_DPad_Left || K==EKeys::Gamepad_LeftShoulder) Turn(-1);
            if (K==EKeys::Right || K==EKeys::Gamepad_DPad_Right || K==EKeys::Gamepad_RightShoulder) Turn(1);
            if (Scroll && (K==EKeys::Up || K==EKeys::Gamepad_DPad_Up))
                Scroll->SetScrollOffset(FMath::Max(0.f,Scroll->GetScrollOffset()-42.f));
            if (Scroll && (K==EKeys::Down || K==EKeys::Gamepad_DPad_Down))
                Scroll->SetScrollOffset(FMath::Min(Scroll->GetScrollOffsetOfEnd(),Scroll->GetScrollOffset()+42.f));
            return FReply::Handled();
        }
        if (!E.IsRepeat() && (K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Left))
        { Turn(0); return FReply::Handled(); }
        if (!Loaded) return FReply::Handled();
        const double Delta=48./Zoom;
        if (K==EKeys::Up || K==EKeys::Gamepad_DPad_Up) Centre.Y-=Delta;
        if (K==EKeys::Down || K==EKeys::Gamepad_DPad_Down) Centre.Y+=Delta;
        if (K==EKeys::Left || K==EKeys::Gamepad_DPad_Left) Centre.X-=Delta;
        if (K==EKeys::Right || K==EKeys::Gamepad_DPad_Right) Centre.X+=Delta;
        if (K==EKeys::PageUp || K==EKeys::Gamepad_RightShoulder) Magnify(1.4f,FVector2D::ZeroVector);
        if (K==EKeys::PageDown || K==EKeys::Gamepad_LeftShoulder) Magnify(1.f/1.4f,FVector2D::ZeroVector);
        if ((K==EKeys::Home || K==EKeys::Gamepad_FaceButton_Top) && Current.Walker) Centre=Plane(*Current.Walker);
        if ((K==EKeys::Tab || K==EKeys::Gamepad_FaceButton_Bottom) && Sheet.Places.Num())
        {
            Pick((SelectedPlace+1)%Sheet.Places.Num());
        }
        Invalidate(EInvalidateWidgetReason::Paint);
        return FReply::Handled();
    }
    FReply OnMouseWheel(const FGeometry& G,const FPointerEvent& E) override
    {
        if (Page.Index>=0) return FReply::Handled();
        Magnify(E.GetWheelDelta()>0 ? 1.25f : .8f,G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5);
        return FReply::Handled();
    }
    FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()==EKeys::RightMouseButton) { Leave(); return FReply::Handled().ReleaseMouseCapture(); }
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Handled();
        Down=G.AbsoluteToLocal(E.GetScreenSpacePosition());
        if (Page.Index>=0)
        {
            const auto Size=G.GetLocalSize();
            const float Scale=Session->Preferences.IsValid() ? Session->Preferences->Options.Scale*.01f : 1.f;
            if (Down.Y<85. || (Down.Y>=Size.Y-40. && Down.X<22+132*Scale)) CloseReader();
            else if (Down.Y>=Size.Y-80. && Down.Y<Size.Y-40.)
            {
                if (Down.X<22+116*Scale) Turn(-1);
                else if (Down.X>Size.X-130*Scale) Turn(1);
            }
            return FReply::Handled();
        }
        if (Down.Y<85.) { Turn(0); return FReply::Handled(); }
        Dragging=false;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
    {
        if (!HasMouseCapture() || Page.Index>=0) return FReply::Unhandled();
        auto P=G.AbsoluteToLocal(E.GetScreenSpacePosition());
        if (Dragging || (P-Down).Size()>4.)
        {
            Dragging=true;
            Centre-=(P-Down)/Zoom;
            Down=P;
            Invalidate(EInvalidateWidgetReason::Paint);
        }
        return FReply::Handled();
    }
    FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent&) override
    {
        if (Page.Index<0 && !Dragging && HasMouseCapture() && Inside(Down.Y,G.GetLocalSize().Y))
        {
            int Index=INDEX_NONE;
            double D=20.;
            for (int I=0;I<Sheet.Places.Num();++I)
            {
                const auto P=At(Sheet.Places[I].At,G.GetLocalSize());
                if (!InChart(P,FVector2D(G.GetLocalSize()))) continue;
                const double Test=(P-Down).Size();
                if (Test<D) { Index=I; D=Test; }
            }
            Pick(Index);
        }
        return FReply::Handled().ReleaseMouseCapture();
    }
    int32 OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& Out,
        int32 L,const FWidgetStyle& Style,bool Enabled) const override
    {
        if (!Session->HUD.IsValid() || !Session->Preferences.IsValid()) return L;
        const FFieldInk Ink(*Session);
        const FVector2f Size(G.GetLocalSize());
        auto Box=[&](int Z,FVector2f Pos,FVector2f Extent,FLinearColor C){
            FSlateDrawElement::MakeBox(Out,L+Z,G.ToPaintGeometry(Extent,FSlateLayoutTransform(Pos)),
                FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,C);
        };
        auto Stroke=[&](int Z,TArray<FVector2f> Path,FLinearColor C,float Width){
            FSlateDrawElement::MakeLines(Out,L+Z,G.ToPaintGeometry(),MoveTemp(Path),ESlateDrawEffect::None,C,true,Width);
        };
        auto Label=[&](FString S,float X,float Y,int Pt,FLinearColor C){
            FSlateDrawElement::MakeText(Out,L+7,G.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2f(X,Y))),S,
                FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(Pt*Ink.Scale)),ESlateDrawEffect::None,C);
        };
        Box(0,{0,0},Size,Ink.Deep);
        const auto Live=Access.Live(Session->PC.Get());
        if (!Loaded || !Session->HUD->IsFieldMenuOpen() || Live.State==Journey::EMapState::Unavailable ||
            Live.Selected!=Current.Selected || Live.Revision!=Current.Revision)
        { Label(TEXT("Survey unavailable   ·   Esc / B   Return"),26,28,16,Ink.Ivory); return L+7; }
        auto Plot=[&](FVector Point){ return FVector2f(At(Point,FVector2D(Size))); };
        auto Visible=[&](FVector2f P,float Edge){ return P.X>=-Edge && P.Y>=-Edge && P.X<=Size.X+Edge && P.Y<=Size.Y+Edge; };
        for (auto& C:Sheet.Cells)
        {
            const auto P=Plot(FVector(C.Key.X*4.+4.,C.Key.Y*4.,0.));
            if (!Visible(P,Zoom*4)) continue;
            const bool Water=C.Value.Feature==Journey::EFeature::Creek || C.Value.Feature==Journey::EFeature::Shore;
            Box(1,P,{4*Zoom,4*Zoom},Water ? FLinearColor(.05,.21,.28) : FLinearColor(.12,.21,.16));
        }
        for (const auto& Leg:Sheet.Legs)
        {
            const auto A=Plot(Leg.From),B=Plot(Leg.To);
            if (Visible(A,(A-B).Size())) Stroke(2,{A,B},Ink.Mist,1.7f);
        }
        for (const auto& Place:Sheet.Places)
        {
            auto P=Plot(Place.At);
            if (!InChart(FVector2D(P),FVector2D(Size))) continue;
            const bool Active=Place.Id==Current.Selected;
            const float Radius=Active ? 1.35f : 1.f;
            auto Mark=[&](TArray<FVector2f> Points){
                for (auto& Q:Points) Q=P+Q*Radius;
                Stroke(3,Points,Ink.Deep,5);
                Stroke(4,MoveTemp(Points),Active ? Ink.Ivory : Ink.Brass,2.2f);
            };
            using Feature=Journey::EFeature;
            switch (Place.Feature)
            {
            case Feature::Waymark: Mark({{-4,9},{-4,-9},{8,-6},{-4,-1}}); break;
            case Feature::HighGround: Mark({{-10,6},{-1,-9},{4,0},{7,-3},{12,6},{-10,6}}); break;
            case Feature::Arch: Mark({{-9,7},{-8,-3},{-4,-8},{4,-8},{8,-3},{9,7},{4,7},{3,0},{0,-2},{-3,0},{-4,7},{-9,7}}); break;
            case Feature::Creek: Mark({{3,-10},{-3,-6},{-2,-2},{3,1},{4,6},{-3,10}}); break;
            case Feature::Shore:
                Mark({{-10,-1},{-5,-4},{0,-1},{5,-4},{10,-1}});
                Mark({{-10,5},{-5,2},{0,5},{5,2},{10,5}});
                break;
            case Feature::Grove:
                Mark({{-8,4},{0,-10},{8,4},{-8,4}});
                Mark({{0,4},{0,10}});
                break;
            default: Mark({{0,8},{8,0},{0,-8},{-8,0},{0,8}}); break;
            }
            if (Active)
            {
                Mark({{-10,-13},{-15,-13},{-15,-8}});
                Mark({{10,13},{15,13},{15,8}});
            }
        }
        if (Current.Walker)
        {
            auto P=Plot(*Current.Walker);
            if (Visible(P,8)) { Box(4,P-FVector2f(5,5),{10,10},Ink.Ivory); Box(4,P-FVector2f(2,2),{4,4},Ink.Deep); }
        }
        if (Current.PersonalPin)
        {
            auto P=Plot(*Current.PersonalPin);
            if (Visible(P,16)) Stroke(4,{P,P-FVector2f(0,16),P+FVector2f(10,-12),P-FVector2f(0,8)},Ink.Brass,3);
        }
        if (Lens)
        {
            const auto P=Plot(*Lens);
            const float Angle=FMath::DegreesToRadians(Bearing);
            const FVector2f Dir(FMath::Sin(Angle),-FMath::Cos(Angle)),Side(-Dir.Y,Dir.X);
            const TArray<FVector2f> Arrow={P+Dir*16.f,P-Dir*7.f+Side*8.f,P,P-Dir*7.f-Side*8.f,P+Dir*16.f};
            Stroke(5,Arrow,Ink.Deep,6);
            Stroke(5,Arrow,Ink.Ivory,2);
        }
        Box(5,{0,0},{Size.X,85},Ink.Deep);
        Box(5,{0,Size.Y-80},{Size.X,80},Ink.Deep);
        const int Characters=FMath::Clamp(int((Size.X-312)/(24*Ink.Scale)),5,34);
        const auto* Entry=Sheet.Places.IsValidIndex(SelectedPlace) ? &Sheet.Places[SelectedPlace] : nullptr;
        Label(Entry ? Entry->Title.Left(Characters) : FString(TEXT("My survey")),26,12,18,Ink.Ivory);
        if (Entry)
        {
            const TCHAR* Feature=TEXT("Place");
            switch (Entry->Feature)
            {
            case Journey::EFeature::Waymark: Feature=TEXT("Waymark"); break;
            case Journey::EFeature::Shore: Feature=TEXT("Shore"); break;
            case Journey::EFeature::Creek: Feature=TEXT("Creek"); break;
            case Journey::EFeature::HighGround: Feature=TEXT("High ground"); break;
            case Journey::EFeature::Grove: Feature=TEXT("Grove"); break;
            case Journey::EFeature::Arch: Feature=TEXT("Arch"); break;
            default: break;
            }
            if (Record) Label(FString::Printf(TEXT("%s   ·   %d notes   ·   %d photos"),Feature,Record->Notes.Num(),Record->Photos.Num()),26,49,12,Ink.Brass);
            else Label(FString(Feature)+TEXT("    /    Read record"),26,49,12,Ink.Brass);
        }
        else Label(Sheet.Cells.IsEmpty() ? TEXT("No ground surveyed yet") : TEXT("Private   ·   Blank areas are unexplored"),26,49,12,Ink.Mist);
        const int Metres=Zoom>=12.f ? 4 : Zoom>=3.f ? 16 : 64;
        float X=Size.X-44.f-Metres*Zoom;
        Stroke(6,{{X,45},{X,51},{Size.X-44,51},{Size.X-44,45}},Ink.Ivory,2);
        Label(FString::Printf(TEXT("%d m"),Metres),X,16,12,Ink.Ivory);
        Label(TEXT("N"),Size.X-32,11,14,Ink.Brass);
        if (Page.Index>=0 && Record)
        {
            const int Pages=Record->Photos.Num()+Record->Notes.Num()+1;
            if (Pages>1)
            {
                Label(TEXT("<   Previous"),22,Size.Y-69,12,Ink.Brass);
                Label(TEXT("Next   >"),Size.X-116*Ink.Scale,Size.Y-69,12,Ink.Brass);
                Label(FString::Printf(TEXT("%d / %d"),Page.Index+1,Pages),Size.X*.5f-48*Ink.Scale,Size.Y-69,12,Ink.Ivory);
            }
            Label(TEXT("Esc / B   Map"),22,Size.Y-38,12,Ink.Brass);
            Label(Pages>1 ? TEXT("Left / Right   Page     Up / Down   Read") : TEXT("Up / Down   Read"),
                22+145*Ink.Scale,Size.Y-38,12,Ink.Mist);
            return SCompoundWidget::OnPaint(Args,G,Clip,Out,L+8,Style,Enabled);
        }
        Label(Size.X<590*Ink.Scale ? TEXT("Drag / D-pad   Pan    LB / RB   Zoom    A   Places") :
            TEXT("Drag / D-pad   Pan       Wheel / LB / RB   Zoom       Tab / A   Places"),22,Size.Y-69,12,Ink.Ivory);
        Label(Entry ? TEXT("Enter / X   Read     Home / Y   Locate     Esc / B   Journal") : TEXT("Home / Y   Locate me       Esc / B   Journal"),22,Size.Y-38,12,Ink.Mist);
        return L+7;
    }
};
}
