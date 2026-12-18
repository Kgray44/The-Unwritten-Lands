#include "WayfinderMenu.h"
#if WAYFINDER_HAS_JOURNEY
#include "../Exploration/ExplorerJourney.h"
#include "../Equipment/FieldCamera.h"
#include "Containers/StringConv.h"
#include "GameFramework/Character.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

// Store integer references only for this open book. One pass on entry,
// then one lookup per visible cell instead of walking history on every pan.
struct FChartIndex
{
    TMap<FIntPoint,TArray<FIntPoint>> Legs;
    TMap<FIntPoint,TArray<FGuid>> Places;
    TMap<FGuid,TArray<int32>> Notes;
    TMap<FGuid,TArray<int32>> Photos;
    int32 Count=0;
    explicit FChartIndex(const Journey::FTrail& Book)
    {
        Count=Book.Entries.Num();
        int32 Last=INDEX_NONE;
        for (int32 I=0;I<Count;++I)
        {
            const auto& E=Book.Entries[I];
            if (E.Kind==Journey::EEvent::Photo) Photos.FindOrAdd(E.Place).Add(I);
            if (E.Kind==Journey::EEvent::Note || E.Kind==Journey::EEvent::Together)
                Notes.FindOrAdd(E.Place).Add(I);
            if (E.Kind!=Journey::EEvent::Step && E.Kind!=Journey::EEvent::Start && E.Kind!=Journey::EEvent::Break) continue;
            if (E.Kind==Journey::EEvent::Step && Last!=INDEX_NONE && E.Trip==Book.Entries[Last].Trip)
                Legs.FindOrAdd(Journey::FTrail::Cell(E.At)).Add(FIntPoint(Last,I));
            Last=I;
        }
        for (const auto& Place:Book.Places)
            Places.FindOrAdd(Journey::FTrail::Cell(Place.Value.At)).Add(Place.Key);
    }
};

namespace FieldChart
{
static constexpr int32 Widths[]={20,40,80,160,320};
// Slate gets physical keys before the walking controller remaps them.
// Use the entire movement layout when those keys are letters. Mouse,
// modifiers, Tab and Space must stay available to the rest of the book.
struct FPanKeys
{
    FKey Travel[4]={EKeys::W,EKeys::A,EKeys::S,EKeys::D};
    FKey Physical[4];
    explicit FPanKeys(const AHorizonController* PC)
    {
        bool UseTravel=PC!=nullptr;
        for (int32 I=0;UseTravel && I<4;++I)
        {
            Physical[I]=PC->BoundKey(Travel[I]);
            const FString Name=Physical[I].ToString();
            UseTravel=Name.Len()==1 && Name[0]>='A' && Name[0]<='Z';
        }
        if (!UseTravel)
            for (int32 I=0;I<4;++I) Physical[I]=Travel[I];
    }
    FString Label() const
    {
        return Physical[0].ToString()+TEXT(" ")+Physical[1].ToString()+TEXT(" ")+
            Physical[2].ToString()+TEXT(" ")+Physical[3].ToString();
    }
    FKey Direction(FKey Pressed) const
    {
        for (int32 I=0;I<4;++I)
            if (Pressed==Physical[I]) return Travel[I];
        return FKey();
    }
};

static constexpr double ZoomShift(int32 Before,int32 After)
{
    return 1.-double(Widths[After])/Widths[Before];
}
static_assert(ZoomShift(0,0)==0. && ZoomShift(1,0)==.5 && ZoomShift(2,3)==-1.);

static TOptional<FVector> SurveyedPin(const UExplorerJourney* Source,const AIsland* Island,const Journey::FRegion& Region)
{
    if (!Source || !Island || !Island->Ready || Island->WorldId!=Region.World ||
        Source->Book.Region!=Region || !Source->Pin.IsSet()) return {};
    const FVector Position=*Source->Pin;
    if (!Source->Explored(Region.World,Island->GetActorLocation()+Position*100.)) return {};
    return Position;
}
static FLinearColor Colour(uint8 R,uint8 G,uint8 B)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B));
}
static FLinearColor Ink(bool High) { return High ? FLinearColor::White : Colour(20,52,60); }
static FLinearColor Red(bool High) { return High ? Colour(255,202,116) : Colour(146,53,27); }

// Keep the sight line clear and the sampled readings in view while the
// left page changes its help for the selected instrument. Never trace in paint.
static TSharedRef<SWidget> InstrumentSheet(UExplorerJourney& JourneySource,bool High,
    const TSharedRef<STextBlock>& Readings)
{
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Paper=High ? FLinearColor::Black : Colour(242,232,205);
    auto Rule=[White,High]{
        return SNew(SBox).HeightOverride(1)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink(High).CopyWithNewOpacity(.4f)).Padding(0) ];
    };
    const FString Time=FDateTime::UtcNow().ToString(TEXT("%H:%M:%S UTC"));
    const auto List=SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SHorizontalBox)
            + SHorizontalBox::Slot()
            [ SNew(STextBlock).Text(FText::FromString(TEXT("FIELD READINGS")))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold",13)).ColorAndOpacity(Red(High)) ]
            + SHorizontalBox::Slot().AutoWidth()
            [ SNew(STextBlock).Text(FText::FromString(Time))
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",13)).ColorAndOpacity(Ink(High)) ] ]
        + SVerticalBox::Slot().AutoHeight().Padding(0,16,0,18)[ Rule() ]
        + SVerticalBox::Slot().AutoHeight()[ Readings ];

    // A companion signal may lapse before the next deliberate refresh.
    // Drop that row without resampling the world or moving action focus.
    const TWeakObjectPtr<UExplorerJourney> Source=&JourneySource;
    auto Bearing=[&](bool Shared,const TOptional<FVector>& Point){
        if (!Point) return;
        const FString Text=(Shared ? TEXT("Shared signal     ") : TEXT("Personal pin     "))+JourneySource.Direction(*Point);
        List->AddSlot().AutoHeight()
            [ SNew(SVerticalBox)
                .Visibility_Lambda([Source,Shared,Point,Region=JourneySource.Book.Region]{
                    const auto* Live=Source.Get();
                    return Live && Live->Book.Region==Region && (Shared ? Live->SharedPin : Live->Pin)==Point
                        ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
                })
                + SVerticalBox::Slot().AutoHeight().Padding(0,16,0,14)[ Rule() ]
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(STextBlock).Text(FText::FromString(Text)).WrapTextAt(424)
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold",15)).ColorAndOpacity(Red(High)) ] ];
    };
    Bearing(false,JourneySource.Pin);
    Bearing(true,JourneySource.SharedPin);
    return SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Center).Visibility(EVisibility::HitTestInvisible)
        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Right)
            [ SNew(SBox).WidthOverride(496)
                [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Paper).Padding(FMargin(36,30))
                    [ List ] ] ] ];
}

// The key and the chart use the same ink shapes. A missing font glyph
// must never turn the camera frame into an empty replacement character.
enum class ESymbol : uint8 { Walker, Place, Photo, Trail, Water, Band, Personal };

template<class FStroke>
static void Symbol(ESymbol What,FVector2f P,bool High,float Scale,FStroke&& Stroke)
{
    const auto Pen=Ink(High),Ochre=Red(High);
    const auto Lens=High ? Colour(129,222,254) : Colour(14,85,111);
    const auto Sheet=High ? FLinearColor::Black : Colour(242,232,205);
    auto At=[P,Scale](float X,float Y){ return P+FVector2f(X,Y)*Scale; };
    switch (What)
    {
    case ESymbol::Walker:
        Stroke({At(-7,0),At(7,0)},Sheet,6.f);
        Stroke({At(0,-7),At(0,7)},Sheet,6.f);
        Stroke({At(-7,0),At(7,0)},Pen,3.f);
        Stroke({At(0,-7),At(0,7)},Pen,3.f);
        break;
    case ESymbol::Place:
        Stroke({At(0,-11),At(11,0),At(0,11),At(-11,0),At(0,-11)},Ochre,2.4f);
        break;
    case ESymbol::Photo:
        for (float X:{-1.f,1.f})
        for (float Y:{-1.f,1.f})
            Stroke({At(9*X,15*Y),At(19*X,15*Y),At(19*X,6*Y)},Lens,2.5f);
        break;
    case ESymbol::Personal:
        // The foot of the pole is the recorded point. Lift the pennant
        // clear of the player's cross and place diamond at the same spot.
        Stroke({At(0,0),At(0,-27),At(15,-22),At(0,-17)},Sheet,5.f);
        Stroke({At(0,0),At(0,-27),At(15,-22),At(0,-17)},Pen,2.f);
        Stroke({At(3,-24),At(10,-22),At(3,-20)},Ochre,2.4f);
        break;
    case ESymbol::Trail:
        Stroke({At(-9,5),At(-3,0),At(2,1),At(9,-5)},Ochre,2.7f);
        break;
    case ESymbol::Water:
        Stroke({At(-8,0),At(8,0)},Colour(106,164,177),12.f);
        break;
    case ESymbol::Band:
        Stroke({At(-8,0),At(8,0)},Pen,1.5f);
        break;
    }
}

class SChartSymbol final : public SLeafWidget
{
    ESymbol What=ESymbol::Walker;
    bool High=false;
public:
    SLATE_BEGIN_ARGS(SChartSymbol) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,ESymbol InSymbol,bool Contrast) { What=InSymbol; High=Contrast; }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(26,24); }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const float S=What==ESymbol::Photo ? .52f : What==ESymbol::Place ? .76f : 1.f;
        const bool Flag=What==ESymbol::Personal;
        Symbol(What,Flag ? FVector2f(7,21) : FVector2f(13,12),High,Flag ? .67f : S,[&](TArray<FVector2f> Points,FLinearColor C,float W){
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,
                C*Style.GetColorAndOpacityTint(),true,W);
        });
        return Layer;
    }
};

// The paper has no terrain source. Snapshot only the private book's observed
// samples and clipped routes. No level query or file access during paint.
class SSurvey final : public SLeafWidget
{
    struct FCell { FVector2f P; FLinearColor Fill; uint8 Edges; };
    struct FLine { FVector2f A,B; };
    struct FMark { FVector2f P; FGuid Id; bool Selected; };
    TArray<FCell> Tiles;
    TArray<FLine> Paths;
    TArray<FMark> Marks;
    FVector2f Player;
    TOptional<FVector2f> Photograph;
    TOptional<FVector2f> Pennant;
    TFunction<void(FVector2D,FGuid,int32)> Navigate;
    float Pixels=1.f;
    bool High=false;
public:
    using FNavigation=TFunction<void(FVector2D,FGuid,int32)>;
    SLATE_BEGIN_ARGS(SSurvey) {}
        SLATE_ARGUMENT(bool, HighContrast)
        SLATE_ARGUMENT(FGuid, Selection)
        SLATE_ARGUMENT(TOptional<FVector>, PersonalPin)
        SLATE_ARGUMENT(FNavigation, OnNavigate)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args,const UExplorerJourney* Source,const FChartIndex* Index,FVector2D Centre,int32 Width,
        TOptional<FVector> Photo)
    {
        using namespace Journey;
        SetClipping(EWidgetClipping::ClipToBounds);
        Navigate=Args._OnNavigate;
        High=Args._HighContrast;
        Pixels=552.f/Width;
        auto Project=[&](FVector P){ return FVector2f(276.f+(P.Y-Centre.Y)*Pixels,172.f-(P.X-Centre.X)*Pixels); };
        auto Visible=[](FVector2f P,float Gap=0.f){
            return P.X>=-Gap && P.Y>=-Gap && P.X<=552.f+Gap && P.Y<=344.f+Gap;
        };
        Player=Project(Source->Here());
        if (Photo) Photograph=Project(*Photo);
        if (Args._PersonalPin) Pennant=Project(*Args._PersonalPin);
        const auto& Book=Source->Book;
        // Only mark a height-band boundary with samples on both sides.
        // Shore and creek indicate observed wet cells, never inferred coast.
        auto Sample=[&](FIntPoint Key)->const Journey::FEntry*{
            const auto* SampleIndex=Book.Survey.Find(Key);
            return SampleIndex && Book.Entries.IsValidIndex(*SampleIndex) ? &Book.Entries[*SampleIndex] : nullptr;
        };
        const int32 North=FMath::FloorToInt(Centre.X/4.),East=FMath::FloorToInt(Centre.Y/4.);
        for (int32 X=North-Width/12-1; X<=North+Width/12+1; ++X)
        for (int32 Y=East-Width/8-1; Y<=East+Width/8+1; ++Y)
        {
            const auto* E=Sample({X,Y});
            if (!E) continue;
            const FVector2f P=Project(FVector(4*X+2,4*Y+2,0));
            if (!Visible(P,2.f*Pixels)) continue;
            const bool Wet=E->Feature==EFeature::Creek || E->Feature==EFeature::Shore;
            auto Boundary=[&](const Journey::FEntry* Other){
                return Other && FMath::FloorToInt(E->At.Z/2.)!=FMath::FloorToInt(Other->At.Z/2.);
            };
            const uint8 Edges=(Boundary(Sample({X+1,Y})) ? 1 : 0) | (Boundary(Sample({X,Y+1})) ? 2 : 0);
            const auto Fill=Wet ? Colour(106,164,177) : Colour(142,161,119);
            Tiles.Add(FCell{P,Fill.CopyWithNewOpacity(High ? .43f : .58f),Edges});
            if (const auto* Links=Index->Legs.Find({X,Y}))
                for (int32 I=Links->Num()-1;I>=0 && Paths.Num()<1536;--I)
                {
                    const auto Pair=(*Links)[I];
                    Paths.Add(FLine{Project(Book.Entries[Pair.X].At),Project(Book.Entries[Pair.Y].At)});
                }
            if (const auto* IDs=Index->Places.Find({X,Y}))
                for (const auto& Id:*IDs)
                {
                    if (Marks.Num()>=127) break;
                    if (Id!=Args._Selection) Marks.Add(FMark{Project(Book.Places[Id].At),Id,false});
                }
        }
        if (const auto* E=Book.Places.Find(Args._Selection)) Marks.Add(FMark{Project(E->At),Args._Selection,true});
    }
    FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        const FVector2f P(G.AbsoluteToLocal(Event.GetScreenSpacePosition()));
        FGuid Closest;
        float Best=14.f*14.f;
        for (const auto& Mark:Marks)
        {
            const float D=(Mark.P-P).SizeSquared();
            if (D<Best) { Closest=Mark.Id; Best=D; }
        }
        Navigate(FVector2D(172.f-P.Y,P.X-276.f)/Pixels,Closest,0);
        return FReply::Handled();
    }
    FReply OnMouseWheel(const FGeometry& G,const FPointerEvent& Event) override
    {
        if (Event.GetWheelDelta()!=0.f)
        {
            const FVector2f P(G.AbsoluteToLocal(Event.GetScreenSpacePosition()));
            Navigate(FVector2D(172.f-P.Y,P.X-276.f)/Pixels,FGuid(),Event.GetWheelDelta()>0 ? -1 : 1);
        }
        return FReply::Handled();
    }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(552,344); }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const auto Tint=Style.GetColorAndOpacityTint();
        const auto Pen=Ink(High),Ochre=Red(High);
        auto Line=[&](TArray<FVector2f> Points,FLinearColor C,float W=1.f){
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,C*Tint,true,W);
        };
        const auto Grid=Pen.CopyWithNewOpacity(.18f);
        for (int32 I=0;I<=8;++I) Line({{I*69.f,0},{I*69.f,344}},Grid);
        for (int32 I=-2;I<=2;++I) Line({{0,172+I*69.f},{552,172+I*69.f}},Grid);
        ++Layer;
        const FVector2f Half(2*Pixels,2*Pixels);
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        for (const auto& Tile:Tiles)
        {
            const auto A=Tile.P-Half,B=Tile.P+Half;
            FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(Half*2.f,FSlateLayoutTransform(A)),
                White,ESlateDrawEffect::None,Tile.Fill*Tint);
            if (Tile.Edges&1) Line({A,{B.X,A.Y}},Pen.CopyWithNewOpacity(.6f));
            if (Tile.Edges&2) Line({{B.X,A.Y},B},Pen.CopyWithNewOpacity(.6f));
        }
        ++Layer;
        for (const auto& Path:Paths) Line({Path.A,Path.B},Ochre,2.7f);
        for (const auto& Mark:Marks)
        {
            const auto A=Mark.P;
            if (Mark.Selected) Symbol(ESymbol::Place,A,High,1.f,Line);
            else Line({{A.X,A.Y-6},{A.X+6,A.Y},{A.X,A.Y+6},{A.X-6,A.Y},{A.X,A.Y-6}},Pen,2.f);
        }
        ++Layer;
        if (Photograph) Symbol(ESymbol::Photo,*Photograph,High,1.f,Line);
        if (Pennant && Pennant->X>=0 && Pennant->X<=552 && Pennant->Y>=0 && Pennant->Y<=344)
        {
            ++Layer;
            Symbol(ESymbol::Personal,*Pennant,High,1.f,Line);
            ++Layer;
        }
        // When panned away from the player, indicate the bearing back.
        // Keep the marker visibly inside the paper even at a corner.
        const FVector2f Mid(276,172);
        const auto Delta=Player-Mid;
        const float Outside=FMath::Max(FMath::Abs(Delta.X)/255.f,FMath::Abs(Delta.Y)/151.f);
        if (FMath::Abs(Delta.X)>276.f || FMath::Abs(Delta.Y)>172.f)
        {
            const auto Aim=Delta.GetSafeNormal();
            const FVector2f Across(-Aim.Y,Aim.X);
            const auto Pivot=Mid+Delta/Outside;
            const auto Tip=Pivot+Aim*15.f;
            Line({Tip-Aim*7.f+Across*6.f,Tip,Tip-Aim*7.f-Across*6.f},Pen,2.5f);
            Symbol(ESymbol::Walker,Pivot,High,1.f,Line);
        }
        else Symbol(ESymbol::Walker,Player,High,1.f,Line);
        Line({{0,0},{552,0},{552,344},{0,344},{0,0}},Pen.CopyWithNewOpacity(.5f));
        return Layer;
    }
};
}

#if WITH_EDITOR
bool SWayfinderMenu::ReviewInstruments() const
{
    const auto Sheet=ReviewBody.Pin();
    if (Page!=EFieldPage::Instruments || !Folio || !Sheet || Sheet->GetText().IsEmpty() ||
        !Description || Description->GetText().EqualTo(Sheet->GetText())) return false;
    const auto& Layout=GetCachedGeometry();
    const auto& Body=Sheet->GetCachedGeometry();
    const FVector2D Start=Body.GetAbsolutePositionAtCoordinates(FVector2D(0,0));
    const FVector2D End=Body.GetAbsolutePositionAtCoordinates(FVector2D(1,1));
    const FVector2D Middle=Layout.GetAbsolutePositionAtCoordinates(FVector2D(.5,0));
    const FVector2D Limit=Layout.GetAbsolutePositionAtCoordinates(FVector2D(1,1));
    return Start.X>Middle.X && Start.Y>=Middle.Y && End.X<=Limit.X && End.Y<=Limit.Y &&
        End.X>Start.X && End.Y>Start.Y;
}
#endif

void SWayfinderMenu::OfferSurvey()
{
    auto* J=UExplorerJourney::Find(Session->PC.Get());
    if (!J) return;
    SurveyRegion=J->Book.Region;
    Add(TEXT("Map & discoveries"),[this]{ OpenSurvey(); },J->Book.Places.Num()==1 ? TEXT("1 place") : FString::Printf(TEXT("%d places"),J->Book.Places.Num()));
    Rows.Last().Hint=J->Summary();
    Add(TEXT("Instruments"),[this]{
        FromPhotograph=false;
        SurveyStatus.Reset();
        Show(EFieldPage::Instruments);
    });
    Rows.Last().Hint=TEXT("Inspect your surroundings, use the lantern or look through field glasses.");
}

void SWayfinderMenu::OpenSurvey(bool FromPhoto,int32 PhotoEntry)
{
    auto* J=UExplorerJourney::Find(Session->PC.Get());
    if (!J || J->Book.Region!=SurveyRegion) return;
    SurveyRow=Focus;
    FromPhotograph=FromPhoto;
    PhotoOnly=FromPhoto;
    // The album may show an older photograph of a place with many prints.
    // Resolve its position in the newest-first picker once, on arrival.
    if (FromPhoto && PhotoEntry!=INDEX_NONE)
    {
        ChartIndex=MakeShared<FChartIndex>(J->Book);
        if (const auto* Photos=ChartIndex->Photos.Find(J->Selected))
        {
            const int32 At=Photos->IndexOfByKey(PhotoEntry);
            if (At!=INDEX_NONE)
            {
                ImagePlace=J->Selected;
                PlaceImage=Photos->Num()-1-At;
                PhotoOnly=false;
            }
        }
    }
    if (!FromPhoto) PhotoPoint.Reset();
    Centre=FVector2D(PhotoPoint.Get(J->Here()));
    SurveyStatus.Reset();
    Show(EFieldPage::Survey);
}

bool SWayfinderMenu::ChartKey(FKey Key,bool Stick)
{
    if (!Stick) Key=FieldChart::FPanKeys(Session->PC.Get()).Direction(Key);
    const int32 Step=FieldChart::Widths[ChartZoom]/4;
    if (Key==EKeys::W) Centre.X+=Step;
    else if (Key==EKeys::S) Centre.X-=Step;
    else if (Key==EKeys::A) Centre.Y-=Step;
    else if (Key==EKeys::D) Centre.Y+=Step;
    else return false;
    Centre.X=FMath::Clamp(Centre.X,-4096.,4096.);
    Centre.Y=FMath::Clamp(Centre.Y,-4096.,4096.);
    Show(Page,Focus);
    return true;
}

bool SWayfinderMenu::SaveObservation(const FString& Text)
{
    auto* J=UExplorerJourney::Find(Session->PC.Get());
    if (Text.IsEmpty() || Text.Len()>(Naming ? 40 : 180) || Text.Contains(TEXT("\n")) || Text.Contains(TEXT("\r")))
        NoteError=Naming ? TEXT("Enter a name of 1 to 40 characters.") : TEXT("Enter one line of 1 to 180 characters.");
    else if (!J || J->Book.Region!=SurveyRegion || J->Selected!=EditingPlace)
        NoteError=TEXT("The selected place changed. Your draft is still here.");
    else if (!J->Write(Naming ? Journey::EEvent::Name : Journey::EEvent::Note,Text,EditingPlace))
        NoteError=TEXT("Could not save to this place. Your draft is still here.");
    else
    {
        EditingPlace.Invalidate();
        SurveyStatus=Naming ? TEXT("Place renamed.") : TEXT("Note saved with this place.");
        Show(EFieldPage::Survey,DraftRow);
        return true;
    }
    return false;
}

void SWayfinderMenu::Survey()
{
    using namespace FieldChart;
    auto Current=[this]()->UExplorerJourney*{
        auto* Found=UExplorerJourney::Find(Session->PC.Get());
        return Found && Found->Book.Region==SurveyRegion ? Found : nullptr;
    };
    auto* J=Current();
    Title=Page==EFieldPage::Survey ? TEXT("Field map") : TEXT("Instruments");
    Kicker=TEXT("JOURNAL     /     WINDWARD");
    if (!J)
    {
        Detail=TEXT("This island is no longer available.");
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    if (Page==EFieldPage::Shore)
    {
        Title=TEXT("At the water’s edge");
        Detail=TEXT("Choose an action or return to the instruments.");
#if defined(JOURNEY_SHORE_READING) && JOURNEY_SHORE_READING
        // Journey decides whether the object is ours and whether a bearing
        // is visible. Never reuse the previous text when either changes.
        const FString Reading=J->ShoreReading();
        const bool Running=Session->PC->GetNetMode()!=NM_Standalone || !Session->PC->IsPaused();
        if (Running || !Reading.IsEmpty())
        {
            ShoreStatus=SNew(STextBlock).Text(FText::FromString(Reading)).WrapTextAt(452)
                .Font(FCoreStyle::GetDefaultFontStyle("Bold",15)).ColorAndOpacity(Session->HUD->Brass)
                .Visibility(EVisibility::HitTestInvisible);
        }
        if (Running)
        {
            const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
            const TWeakObjectPtr<UExplorerJourney> Source=J;
            RegisterActiveTimer(.25f,FWidgetActiveTimerDelegate::CreateLambda(
                [Weak,Source,Region=SurveyRegion,Version=Generation](double,float){
                    const auto Menu=Weak.Pin();
                    if (!Menu || Menu->Generation!=Version || Menu->Page!=EFieldPage::Shore || !Menu->ShoreStatus ||
                        !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen())
                        return EActiveTimerReturnType::Stop;
                    const auto* PC=Menu->Session->PC.Get();
                    const auto* Live=Source.Get();
                    const bool Same=PC && Live && PC->GetPawn() && PC->GetPawn()==Live->GetOwner() &&
                        Menu->SurveyRegion==Region && Live->Book.Region==Region;
                    const FString Value=Same ? Live->ShoreReading() : FString();
                    if (Menu->ShoreStatus->GetText().ToString()!=Value)
                        Menu->ShoreStatus->SetText(FText::FromString(Value));
                    return Same ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
                }));
        }
#endif
        auto Offer=[this,Current,J](ETrailAction Action,const TCHAR* Label,const TCHAR* Hint){
            FString Why;
            const bool Available=J->CanAct(Action,Why);
            Add(Label,[this,Current,Action]{
                auto* Live=Current();
                FString Reason;
                if (!Live || !Live->CanAct(Action,Reason))
                {
                    Show(Page,Focus);
                    return;
                }
                Session->HUD->CloseFieldMenu();
                Live->Act(Action);
            },Available ? TEXT("") : TEXT("Unavailable"));
            Rows.Last().Hint=Available ? FString(Hint) : Why;
        };
        if (J->HasStone())
        {
            Offer(ETrailAction::Throw,TEXT("Shallow throw"),TEXT("Look towards the water before opening the menu. Your aim sets the angle."));
            Offer(ETrailAction::Drop,TEXT("Drop stone"),TEXT("Release the stone close to your feet."));
        }
        else
        {
            Offer(ETrailAction::Gather,TEXT("Gather loose stone"),TEXT("Pick up a stone from the shallows or retrieve one nearby."));
            Offer(ETrailAction::Driftwood,TEXT("Float a twig"),TEXT("Release a twig into the water and watch where the current takes it."));
            Offer(ETrailAction::Move,TEXT("Nudge object"),TEXT("Gently move your nearby stone or twig."));
        }
        if (Session->PC->GetNetMode()!=NM_Standalone)
        {
            Offer(ETrailAction::Beacon,TEXT("Signal my position"),TEXT("Send your current position to nearby visible companions. Your journal stays private."));
#if defined(JOURNEY_SHARED_VISIT)
            Offer(ETrailAction::ShareCreek,TEXT("Share creek here"),TEXT("Signal this creek and your position to nearby companions. Your notes and photographs stay private."));
            if (J->CanRememberVisit())
            {
                Add(TEXT("Remember shared visit"),[this,Current,Place=J->Selected]{
                    auto* Live=Current();
                    const bool Saved=Live && Live->Selected==Place && Live->CanRememberVisit() && Live->RememberVisit();
                    Show(Page,Focus);
                    Description->SetText(FText::FromString(Saved
                        ? TEXT("Visit saved. Open this creek’s place notes on the map to read it.")
                        : TEXT("Visit unavailable. Check the selected creek and the companion’s signal.")));
                });
                Rows.Last().Hint=TEXT("Add a private note to this recorded creek. Nothing is sent to your companion.");
            }
#endif
        }
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    if (Page==EFieldPage::Instruments)
    {
        const bool Contrast=Session->Preferences->Options.HighContrast;
        const auto Readings=SNew(STextBlock).Text(FText::FromString(J->Inspect())).WrapTextAt(424)
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",16)).ColorAndOpacity(Ink(Contrast))
            .LineHeightPercentage(1.48f);
        Folio=InstrumentSheet(*J,Contrast,Readings);
#if WITH_EDITOR
        ReviewBody=Readings;
#endif
        Detail=TEXT("Refresh readings to take another measurement.");
        Add(TEXT("Refresh readings"),[this]{ Show(Page,Focus); });
        Rows.Last().Hint=TEXT("Sample the ground, wind and view again. The time on the page is in UTC.");
        Add(TEXT("Shoreline actions"),[this]{ InstrumentRow=Focus; Show(EFieldPage::Shore); });
        Rows.Last().Hint=TEXT("Check which actions are available here by the water.");
        Add(TEXT("Mark my position"),[this,Current]{
            if (auto* Instrument=Current()) Instrument->TemporaryPin();
            Show(Page,Focus);
        },TEXT("10 min"));
        Rows.Last().Hint=TEXT("Keep one private bearing for ten minutes. Mark again to move it. Only surveyed ground gets a map flag.");
        const auto* Walker=Session->PC->GetCharacter();
        const auto* Camera=Walker ? Walker->FindComponentByClass<UFieldCamera>() : nullptr;
        if (!Camera || Camera->CameraPhase()==0)
        {
            Add(J->Lit() ? TEXT("Put away lantern") : TEXT("Light lantern"),[this,Current]{
                if (auto* Instrument=Current())
                {
                    Instrument->Lantern();
                    Session->HUD->CloseFieldMenu();
                    if (!Instrument->Status.IsEmpty()) Session->HUD->Notify(Instrument->Status);
                }
            });
            Rows.Last().Hint=J->Lit() ? TEXT("Put away the lantern and return to your walk.")
                : TEXT("Carry a light while you walk. Return here to put it away.");
            if (UFreeGazeCamera::Find(Session->PC.Get()))
            {
                auto Look=[this,Current](float Angle){
                    if (auto* Instrument=Current())
                    {
                        Session->HUD->CloseFieldMenu();
                        Instrument->Optics(Angle);
                        if (!Instrument->Status.IsEmpty()) Session->HUD->Notify(Instrument->Status);
                    }
                };
                Add(TEXT("Field glasses"),[Look]{ Look(18.f); },TEXT("18°"));
                Rows.Last().Hint=TEXT("Raise the glasses for a wider view. Open the menu again to lower them.");
                Add(TEXT("Spyglass"),[Look]{ Look(7.f); },TEXT("7°"));
                Rows.Last().Hint=TEXT("Raise the spyglass for a closer view. Open the menu again to lower it.");
            }
        }
        else Rows[0].Hint=TEXT("Take another reading. Stow the field camera to use the lantern and optics.");
        Add(TEXT("Back"),[this]{ Back(); });
        Rows.Last().Hint=TEXT("Return to the Explorer’s Journal.");
        return;
    }

    const auto& Book=J->Book;
    if (!ChartIndex || ChartIndex->Count!=Book.Entries.Num()) ChartIndex=MakeShared<FChartIndex>(Book);
    // A verified surveyed lens point need not have a discovery. Never show
    // another place's name, notes or photos until the player selects one.
    const FGuid Selection=PhotoOnly ? FGuid() : J->Selected;
    const auto* Place=Book.Places.Find(Selection);
    const auto* Records=ChartIndex->Notes.Find(Selection);
    if (Page==EFieldPage::PlacePhoto)
    {
        Title=Place ? Place->Text : TEXT("Place photograph");
        Detail=ImageCaption;
        Add(TEXT("Back to map"),[this]{ Back(); });
        return;
    }
    if (Page==EFieldPage::SurveyNote)
    {
        Title=TEXT("Place notes");
        Detail=TEXT("This place no longer has a readable entry.");
        if (Place && Records && !Records->IsEmpty())
        {
            SurveyNote=FMath::Clamp(SurveyNote,0,Records->Num()-1);
            const auto& Entry=Book.Entries[(*Records)[SurveyNote]];
            NotePage(Entry.Kind==Journey::EEvent::Together ? TEXT("SHARED VISIT") : TEXT("PLACE NOTE"),
                Place->Text,Entry.Text,FDateTime(Entry.Utc),true);
            Detail=Records->Num()>1 ? TEXT("Turn the page to read other entries for this place.") :
                TEXT("Return to this discovery on the map.");
            if (Records->Num()>1)
                Choice(TEXT("Entry"),[this,N=Records->Num()](int32 D){
                    SurveyNote=(SurveyNote+D+N)%N;
                    Show(Page,Focus);
                },FString::Printf(TEXT("%d / %d"),SurveyNote+1,Records->Num()));
        }
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    if (!Book.ReadOnly)
    {
        Add(J->HasTrip() ? TEXT("End expedition") : TEXT("Start expedition"),[this,Current]{
            auto* Live=Current();
            SurveyStatus=Live && Live->ToggleTrip() ? Live->Summary() : TEXT("Could not change the expedition.");
            Show(Page,Focus);
        });
        auto Record=[this,Current](bool Mark){
            auto* Live=Current();
            if (Live && Live->Record(Mark))
            {
                PhotoOnly=false;
                Centre=FVector2D(Live->Here());
                SurveyStatus=TEXT("Place recorded. Your walk is being traced privately.");
            }
            else SurveyStatus=TEXT("Could not record this place.");
            Show(Page,Focus);
        };
        Add(TEXT("Record this place"),[Record]{ Record(false); });
        Add(TEXT("Add personal mark"),[Record]{ Record(true); });
    }
    if (!Book.Order.IsEmpty())
    {
        auto Locate=[this,Current,Picker=Rows.Num()](int32 D){
            auto* Live=Current();
            if (!Live || Live->Book.Order.IsEmpty()) return;
            const auto Id=Cycle(Live->Book.Order,PhotoOnly ? FGuid() : Live->Selected,D);
            if (Live->SelectPlace(Id))
            {
                PhotoOnly=false;
                Centre=FVector2D(Live->Book.Places[Id].At);
            }
            SurveyStatus.Reset();
            Show(Page,Picker);
        };
        const bool Many=Book.Order.Num()>1;
        FString PlaceLabel=Place ? TEXT("Centre on place") : TEXT("Choose");
        if (Place && Many)
        {
            PlaceLabel=Place->Text;
            if (PlaceLabel.Len()>16)
                PlaceLabel=PlaceLabel.Left(StringConv::IsHighSurrogate(PlaceLabel[14]) ? 14 : 15)+TEXT("…");
        }
        Add(TEXT("Discovery"),[Locate]{ Locate(0); },PlaceLabel);
        if (Many) Rows.Last().Change=Locate;
    }
    if (Place && !Book.ReadOnly)
    {
        auto Edit=[this,Current,Id=J->Selected](bool Rename){
            auto* Live=Current();
            if (!Live || Live->Selected!=Id || !Live->Book.Places.Contains(Id)) return;
            EditingPlace=Id;
            Naming=Rename;
            DraftNote=Rename ? Live->Book.Places[Id].Text : FString();
            NoteError.Reset();
            Show(EFieldPage::Write);
            Choose(0);
        };
        Add(TEXT("Name this place"),[Edit]{ Edit(true); });
        Add(TEXT("Write a place note"),[Edit]{ Edit(false); });
    }
    if (Records && !Records->IsEmpty())
        Add(TEXT("Read place notes"),[this,N=Records->Num()]{
            SurveyNote=N-1; MapRow=Focus; Show(EFieldPage::SurveyNote);
        },FString::FromInt(Records->Num()));
#if defined(JOURNEY_PRINT_LINK) && __has_include("../Equipment/FieldAtlas.h")
    if (const auto* Photos=ChartIndex->Photos.Find(J->Selected); Place && Photos && !Photos->IsEmpty())
    {
        const int32 Count=Photos->Num();
        if (J->Selected!=ImagePlace || !Photos->IsValidIndex(PlaceImage))
        {
            ImagePlace=J->Selected;
            PlaceImage=0;
        }
        if (Count>1)
            Choice(TEXT("Photograph"),[this,Count](int32 D){
                PlaceImage=(PlaceImage+D+Count)%Count;
                Show(Page,Focus);
            },FString::Printf(TEXT("%d / %d"),PlaceImage+1,Count));
        const int32 Entry=(*Photos)[Count-1-PlaceImage];
        Add(TEXT("View place photograph"),[this,Entry,Id=J->Selected]{ ViewPlacePhoto(Entry,Id); });
    }
#endif
    const int32 Width=Widths[ChartZoom];
    Choice(TEXT("Map width"),[this](int32 D){
        ChartZoom=(ChartZoom+D+5)%5;
        Show(Page,Focus);
    },FString::Printf(TEXT("%d m"),Width));
    Add(TEXT("Centre on me"),[this,Current]{
        if (auto* Live=Current()) Centre=FVector2D(Live->Here());
        Show(Page,Focus);
    });
    if (PhotoPoint) Add(TEXT("Centre on photograph"),[this]{ Centre=FVector2D(*PhotoPoint); Show(Page,Focus); });
    const auto Personal=SurveyedPin(J,Session->Island(),SurveyRegion);
    if (Personal)
    {
        const TWeakObjectPtr<UExplorerJourney> Source=J;
        auto Active=[this,Source,Personal,Region=SurveyRegion]{
            auto* Live=UExplorerJourney::Find(Session->PC.Get());
            return Live && Live==Source.Get() && SurveyRegion==Region &&
                FieldChart::SurveyedPin(Live,Session->Island(),Region)==Personal;
        };
        Add(TEXT("Centre on pin"),[this,Active,Personal]{
            if (Active()) Centre=FVector2D(*Personal);
            Show(Page,Focus);
        },J->Direction(*Personal));
        // The book may remain open while the host keeps moving. Recheck
        // expiry outside paint and retire the old view on any page change.
        const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
        RegisterActiveTimer(.5f,FWidgetActiveTimerDelegate::CreateLambda([Weak,Active,Version=Generation](double,float){
            const auto Menu=Weak.Pin();
            if (!Menu || Menu->Generation!=Version || Menu->Page!=EFieldPage::Survey ||
                !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen()) return EActiveTimerReturnType::Stop;
            if (Active()) return EActiveTimerReturnType::Continue;
            const float Scale=Menu->GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale();
            Menu->Show(EFieldPage::Survey,Menu->Focus);
            Menu->SlatePrepass(Scale>0.f ? Scale : 1.f);
            return EActiveTimerReturnType::Stop;
        }));
    }
    Add(TEXT("Back"),[this]{ Back(); });
    Detail=SurveyStatus.IsEmpty() ? J->Summary() : SurveyStatus;
    Detail+=FString::Printf(TEXT("\n%s or right stick to pan. Click to centre. Scroll to zoom."),
        *FPanKeys(Session->PC.Get()).Label());
    if (Book.Order.Num()>1) Detail+=TEXT("\nPgUp / PgDn   or   LB / RB   Change discovery");

    const bool High=Session->Preferences->Options.HighContrast;
    const auto Paper=High ? FLinearColor::Black : Colour(242,232,205);
    auto Label=[High](const FString& Text,int Size,bool Accent=false){
        return SNew(STextBlock).Text(FText::FromString(Text)).WrapTextAt(552)
            .ColorAndOpacity(Accent ? Red(High) : Ink(High))
            .Font(FCoreStyle::GetDefaultFontStyle(Accent ? "Bold" : "Regular",Size));
    };
    const auto Caption=SNew(SVerticalBox);
    FString Reading=TEXT("Your position is marked by a cross. Start an expedition to trace a walk.");
    if (Place)
    {
        // The direction refers to the recorded location, while the weather
        // below belongs to the most recent visit. Keep the full place name.
        Caption->AddSlot().AutoHeight().Padding(0,0,0,6)
        [ SNew(SHorizontalBox)
            + SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(0,0,14,0)
            [ SNew(STextBlock).Text(FText::FromString(Place->Text)).WrapTextAt(376)
                .WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
                .ColorAndOpacity(Red(High)).Font(FCoreStyle::GetDefaultFontStyle("Bold",18)) ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [ Label(J->Direction(Place->At),14,true) ] ];
        const auto* Visit=Book.LastVisit.Find(J->Selected);
        const auto& Seen=Visit && Book.Entries.IsValidIndex(*Visit) ? Book.Entries[*Visit] : *Place;
        Reading=FString::Printf(TEXT("Last visit     %+.1f m"),Seen.At.Z);
        if (Seen.HasWeather) Reading+=FString::Printf(TEXT("    ·    Wind %.1f m/s    ·    Rain %.0f%%"),Seen.Wind.Size(),Seen.Rain*100.f);
    }
    else if (PhotoOnly) Reading=TEXT("Camera position\nThis photograph has no linked discovery.");
    else if (J->HasTrip()) Reading=TEXT("Record your first place to add a name, note or photograph.");
    Caption->AddSlot().AutoHeight()[ Label(Reading,14) ];
    if (Place && Records && !Records->IsEmpty())
        Caption->AddSlot().AutoHeight().Padding(0,8,0,0)
        [ SNew(STextBlock).Text(FText::FromString(Book.Entries[Records->Last()].Text))
            .Clipping(EWidgetClipping::ClipToBounds).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
            .ColorAndOpacity(Ink(High)).Font(FCoreStyle::GetDefaultFontStyle("Italic",14)) ];
    auto Navigate=[this,Current,Version=Generation](FVector2D Delta,FGuid Mark,int32 Zoom){
        if (Page!=EFieldPage::Survey || Version!=Generation) return;
        auto* Live=Current();
        if (!Live) return;
        if (Mark.IsValid())
        {
            if (!Live->Book.Places.Contains(Mark) || !Live->SelectPlace(Mark)) return;
            PhotoOnly=false;
            Centre=FVector2D(Live->Book.Places[Mark].At);
        }
        else
        {
            if (Zoom)
            {
                const int32 Next=FMath::Clamp(ChartZoom+Zoom,0,int32(UE_ARRAY_COUNT(Widths))-1);
                if (Next==ChartZoom) return;
                // Keep the same surveyed point underneath the cursor.
                Delta*=ZoomShift(ChartZoom,Next);
                ChartZoom=Next;
            }
            Centre.X=FMath::Clamp(Centre.X+Delta.X,-4096.,4096.);
            Centre.Y=FMath::Clamp(Centre.Y+Delta.Y,-4096.,4096.);
        }
        SurveyStatus.Reset();
        Show(Page,Focus);
    };
    const auto Key=SNew(SHorizontalBox);
    auto Item=[&](ESymbol SymbolId,const TCHAR* Name){
        Key->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SChartSymbol,SymbolId,High) ];
        Key->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(2,0,14,0)[ Label(Name,12) ];
    };
    Item(ESymbol::Walker,TEXT("You"));
    Item(ESymbol::Place,TEXT("Place"));
    if (Personal) Item(ESymbol::Personal,TEXT("Pin"));
    if (PhotoPoint) Item(ESymbol::Photo,TEXT("Photo"));
    Item(ESymbol::Trail,TEXT("Walk"));
    Item(ESymbol::Water,TEXT("Water"));
    Item(ESymbol::Band,TEXT("2 m bands"));
    const auto OffsetMetres=FVector2D(J->Here())-Centre;
    const bool Away=FMath::Abs(OffsetMetres.Y)>Width*.5 || FMath::Abs(OffsetMetres.X)>Width*172./552.;
    const FString ScaleLabel=FString::Printf(TEXT("%.1f m grid"),Width/8.f);
    Folio=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Paper).Padding(FMargin(44,28))
        [ SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()[ Label(TEXT("WINDWARD"),16,true) ]
                + SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
                    [ Label(Away ? TEXT("You are out of view") : TEXT(""),12) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,18,0)[ Label(ScaleLabel,12) ]
                + SHorizontalBox::Slot().AutoWidth()[ Label(TEXT("↑ N"),16,true) ] ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,16,0,12)
            [ SNew(SSurvey,J,ChartIndex.Get(),Centre,Width,PhotoPoint).Selection(Selection).PersonalPin(Personal)
                .HighContrast(High).OnNavigate(MoveTemp(Navigate)) ]
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                .HAlign(HAlign_Left)[ Key ] ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,12,0,12)
            [ SNew(SBox).HeightOverride(1)
                [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(Ink(High).CopyWithNewOpacity(.35f)).Padding(0) ] ]
            + SVerticalBox::Slot().VAlign(VAlign_Top)
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                .HAlign(HAlign_Left)[ SNew(SBox).WidthOverride(552)[ Caption ] ] ] ];
}
#endif
