#include "WorldPreview.h"
#include "WorldSheet.h"
#include "ContactSheet.h"
#include "Headland.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"

namespace WayfinderII
{
// The same 128 samples span the whole map. An eight-cell ruler therefore
// measures 128 metres. Only the generator's optional arrival point is marked.
class SSurveyFrame final : public SLeafWidget
{
    TOptional<FVector2D> Spawn;
    FLinearColor Paper,Dark;
public:
    SLATE_BEGIN_ARGS(SSurveyFrame) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TOptional<FVector2D> UV,const FFieldInk& Ink)
    {
        Spawn=UV;
        Paper=Ink.Brass;
        Dark=Ink.Deep;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override {return {420.,420.};}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const float W=G.GetLocalSize().X,H=G.GetLocalSize().Y;
        auto Stroke=[&](const TArray<FVector2f>& Line)
        {
            for (int Pass=0;Pass<2;++Pass)
            {
                TArray<FVector2f> Points=Line;
                FSlateDrawElement::MakeLines(Out,Layer+Pass,G.ToPaintGeometry(),MoveTemp(Points),
                    ESlateDrawEffect::None,(Pass ? Paper : Dark)*Style.GetColorAndOpacityTint(),true,Pass ? 2.f : 5.f);
            }
        };
        Stroke({{17,32},{17,12},{12,22},{17,18},{22,22},{17,12}});
        Stroke({{12,46},{12,37},{21,46},{21,37}});
        Stroke({{16,H-21},{16,H-16},{16+W/16,H-16},{16+W/16,H-21}});
        if (Spawn.IsSet())
        {
            const float X=Spawn->X*W,Y=Spawn->Y*H;
            Stroke({{X,Y-10},{X+8,Y},{X,Y+10},{X-8,Y},{X,Y-10}});
            Stroke({{X-2,Y},{X+2,Y}});
        }
        return Layer+1;
    }
};

class SWorldPreview final : public SCompoundWidget
{
    enum class Choice : uint8 { Back, Roll, Begin, Saved };
    using Stage=WorldSheet::Stage;
    WorldSheet Sheet;
    TSharedPtr<FWayfinderSession> Owner;
    TWeakObjectPtr<AHorizonController> Player;
    TWeakObjectPtr<AWayfinderHUD> HUD;
    FWorldActions Actions;
    FString Title,Summary;
    TOptional<FVector2D> Spawn;
    TSharedPtr<SWidget> Map;
    TArray<Choice> Order;
    Choice Selected=Choice::Back;
    bool Stick=false;
    uint64 LayoutId=0;

    bool Live() const
    {
        return Sheet.State!=Stage::Closed && Owner && Player.IsValid() && HUD.IsValid() &&
            Owner->PC==Player && Owner->HUD==HUD && Player->GetHUD()==HUD.Get() &&
            HUD->Session==Owner && HUD->IsFieldMenuOpen() && Owner->Preferences.IsValid() && Owner->Solo();
    }
    void Drop(bool Close)
    {
        if (Sheet.State==Stage::Closed) return;
        const bool Pending=Sheet.State==Stage::Loading;
        const uint64 Released=Sheet.Release(Close);
        Map.Reset();
        Spawn.Reset();
        if ((Pending || Released) && Actions.Cancel) Actions.Cancel(Released);
    }
    void Request()
    {
        if (!Live() || Sheet.State==Stage::Loading) return;
        Drop(false);
        const uint64 Id=Sheet.Begin();
        if (!Id) return;
        Title=TEXT("New world");
        Summary=TEXT("Surveying the landscape…");
        Layout();
        if (!Actions.Request || !Actions.Start || !Actions.Cancel)
        {
            Sheet.Finish(Id,0);
            Summary=TEXT("World generation is unavailable.");
            Layout();
            return;
        }
        const auto Weak=TWeakPtr<SWorldPreview>(SharedThis(this));
        Actions.Request([Weak,Id,Release=Actions.Cancel](FWorldPreview Data,FString Error)
        {
            auto Self=Weak.Pin();
            if (!Self || !Self->Sheet.Awaiting(Id) || !Self->Live())
            {
                if (Data.Ticket && (!Self || Data.Ticket!=Self->Sheet.Ticket)) Release(Data.Ticket);
                return;
            }
            Self->Receive(Id,MoveTemp(Data),MoveTemp(Error));
        });
    }
    void Receive(uint64 Id,FWorldPreview Data,FString Error)
    {
        const auto UV=Data.SpawnUV.Get(FVector2D::ZeroVector);
        if (Error.IsEmpty() && Data.Ticket && WorldSheet::Shape(Data.WidthMetres,Data.Pixels.Num(),
            Data.SpawnUV.IsSet(),UV.X,UV.Y))
        {
            FieldAtlas::FFrame Frame;
            Frame.Size=FIntPoint(128,128);
            Frame.BGRA.SetNumUninitialized(128*128*4);
            for (int I=0;I<Data.Pixels.Num();++I)
            {
                const auto C=Data.Pixels[I];
                Frame.BGRA[4*I]=C.B;
                Frame.BGRA[4*I+1]=C.G;
                Frame.BGRA[4*I+2]=C.R;
                Frame.BGRA[4*I+3]=255;
            }
            Map=ContactImage(Frame);
        }
        if (Map)
        {
            Sheet.Finish(Id,Data.Ticket);
            Spawn=Data.SpawnUV;
            Title=Data.Title.IsEmpty() ? FString(TEXT("New world")) : Data.Title.Left(60);
            Summary=Data.Summary.Left(180);
        }
        else
        {
            Sheet.Finish(Id,0);
            if (Data.Ticket) Actions.Cancel(Data.Ticket);
            Summary=Error.IsEmpty() ? FString(TEXT("The landscape preview could not be shown.")) : Error.Left(180);
        }
        Layout();
    }
    void Choose(Choice What,uint64 Page)
    {
        if (Page!=LayoutId || Sheet.State==Stage::Closed || !Order.Contains(What)) return;
        const auto KeepAlive=SharedThis(this);
        (void)KeepAlive;
        if (What==Choice::Back || What==Choice::Saved)
        {
            Drop(true);
            if (What==Choice::Saved && Actions.Saved) Actions.Saved();
            else if (Actions.Back) Actions.Back();
            return;
        }
        if (!Live()) {Drop(true);if (Actions.Back) Actions.Back();return;}
        if (What==Choice::Roll) {Request();return;}
        if (Map && Actions.Start)
        {
            const uint64 Ticket=Sheet.Take(Sheet.Generation);
            if (Ticket) Actions.Start(Ticket);
        }
    }
    void Step(int Direction)
    {
        if (Order.Num()) Selected=Order[(Order.IndexOfByKey(Selected)+Order.Num()+Direction)%Order.Num()];
    }
    void Layout()
    {
        if (!Live()) return;
        const uint64 Page=++LayoutId;
        const FFieldInk Ink(*Owner);
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
        const auto Font=[&](FName Face,int Points)
        {
            return FCoreStyle::GetDefaultFontStyle(Face,FMath::RoundToInt(Points*FMath::Clamp(Ink.Scale,.9f,1.3f)));
        };
        const auto Label=[&](const FString& Text,int Size,FLinearColor Colour,float Wrap=0.f)
        {
            return SNew(STextBlock).Font(Font("Regular",Size)).ColorAndOpacity(Colour).WrapTextAt(Wrap)
                .Text(FText::FromString(Text));
        };
        const auto Chart=SNew(SOverlay);
        if (Map)
        {
            Chart->AddSlot()[Map.ToSharedRef()];
            Chart->AddSlot()[SNew(SSurveyFrame,Spawn,Ink).Visibility(EVisibility::HitTestInvisible)];
        }
        else
        {
            Chart->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[SNew(SHeadland,Ink.Brass)]
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [Label(Sheet.State==Stage::Loading ? TEXT("Preparing map") : TEXT("No preview"),12,Ink.Ivory)] ];
        }
        const auto Options=SNew(SVerticalBox);
        Order.Reset();
        Selected=Choice::Back;
        const FVector2D OpenCursor=FSlateApplication::Get().GetCursorPos();
        const auto Add=[&](Choice What,const FString& Name)
        {
            Order.Add(What);
            Options->AddSlot().AutoHeight().Padding(0,3)
                [ SNew(SBox).HeightOverride(44)
                    [ SNew(SButton).ButtonStyle(Flat).IsFocusable(false)
                        .ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
                        .OnHovered_Lambda([this,What,Page,OpenCursor]{
                            if (LayoutId==Page && !FSlateApplication::Get().GetCursorPos().Equals(OpenCursor,1.)) Selected=What;
                        })
                        .OnClicked_Lambda([this,What,Page]{ Choose(What,Page); return FReply::Handled(); })
                        [ SNew(SBorder).BorderImage(White).Padding(2)
                            .BorderBackgroundColor_Lambda([this,What,Ink]{
                                return Selected==What ? Ink.Brass : Ink.Mist.CopyWithNewOpacity(.24f);
                            })
                            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Pine)
                                .Padding(FMargin(14,0)).VAlign(VAlign_Center)
                                [ SNew(STextBlock).Font(Font("Bold",13)).ColorAndOpacity(Ink.Ivory)
                                    .Text_Lambda([this,What,Name]{
                                        return FText::FromString((Selected==What ? FString(TEXT("›   ")) : FString())+Name);
                                    }) ] ] ] ] ];
        };
        // A completed request never moves keyboard focus onto an action
        // that can leave the current world.
        Add(Choice::Back,TEXT("Cancel"));
        if (Sheet.State==Stage::Preview) Add(Choice::Begin,TEXT("Start and save arrival"));
        if (Sheet.State!=Stage::Loading && Actions.Request && Actions.Cancel && Actions.Start)
            Add(Choice::Roll,Map ? TEXT("Another layout") : TEXT("Try again"));
        if (Actions.Saved) Add(Choice::Saved,TEXT("Saved journeys"));
        const auto Caption=Map ? (Spawn.IsSet() ? TEXT("128 m      Diamond marks your arrival") : TEXT("128 m      North is up")) :
            TEXT("Your current journey is unchanged.");
        const auto Columns=SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()
                        [SNew(SBox).WidthOverride(424).HeightOverride(424)
                            [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Brass).Padding(2)[Chart]]]
                    +SVerticalBox::Slot().AutoHeight().Padding(4,10,0,0)[Label(Caption,11,Ink.Mist)] ]
            +SHorizontalBox::Slot().Padding(32,0,0,0).VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[Label(TEXT("NEW WORLD     /     2,048 m across"),11,Ink.Brass)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,10)
                        [SNew(SBox).HeightOverride(50)
                            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                                .HAlign(HAlign_Left)
                                [SNew(STextBlock).Font(Font("Light",27)).ColorAndOpacity(Ink.Ivory)
                                    .Text(FText::FromString(Title))]]]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                        [Label(Summary,13,Ink.Ivory,390.f)]
                    +SVerticalBox::Slot().AutoHeight()[Options]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)
                        [Label(TEXT("Starting leaves this journey. Unsaved progress will be lost. Earlier saves stay in your journal."),12,Ink.Mist,390.f)] ];
        ChildSlot
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(.65f)).Padding(16)
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                    [ SNew(SBox).WidthOverride(916)
                        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep).Padding(28)
                            [ SNew(SVerticalBox)
                                +SVerticalBox::Slot().AutoHeight()[Columns]
                                +SVerticalBox::Slot().AutoHeight().Padding(0,20,0,0)
                                    [Label(TEXT("Arrows / D-pad   Browse         Enter / A   Select         Esc / B   Back"),11,Ink.Brass)] ] ] ] ] ];
    }
public:
    SLATE_BEGIN_ARGS(SWorldPreview) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FWayfinderSession> Session,FWorldActions In)
    {
        Owner=Session;
        HUD=Session->HUD;
        Player=Session->PC;
        Actions=MoveTemp(In);
        Request();
    }
    ~SWorldPreview() override { Drop(true); }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        const auto K=Event.GetKey();
        if (K==EKeys::Up || K==EKeys::Left || K==EKeys::Gamepad_DPad_Up || K==EKeys::Gamepad_DPad_Left ||
            (K==EKeys::Tab && Event.IsShiftDown())) Step(-1);
        else if (K==EKeys::Down || K==EKeys::Right || K==EKeys::Tab ||
            K==EKeys::Gamepad_DPad_Down || K==EKeys::Gamepad_DPad_Right) Step(1);
        else if (!Event.IsRepeat())
        {
            if (K==EKeys::Enter || K==EKeys::SpaceBar || K==EKeys::Gamepad_FaceButton_Bottom)
                Choose(Selected,LayoutId);
            if (K==EKeys::Escape || K==EKeys::F10 || K==EKeys::Gamepad_FaceButton_Right || K==EKeys::Gamepad_Special_Right)
                Choose(Choice::Back,LayoutId);
        }
        return FReply::Handled();
    }
    FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& Event) override
    {
        if (Event.GetKey()==EKeys::Gamepad_LeftY)
        {
            const float Axis=Event.GetAnalogValue();
            if (FMath::Abs(Axis)<.3f) Stick=false;
            if (!Stick && FMath::Abs(Axis)>.68f) { Step(Axis>0 ? -1 : 1); Stick=true; }
        }
        return FReply::Handled();
    }
};
TSharedRef<SWidget> WorldPreview(TSharedRef<FWayfinderSession> Session,FWorldActions Actions)
{
    return SNew(SWorldPreview,Session,MoveTemp(Actions));
}
}
