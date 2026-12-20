// Included in SWayfinderMenu::Compose only for the ordinary in-world Home.
// FocusRow still owns every label, highlight, marker, hint and input target.
using namespace WayfinderII::Pause;
const WayfinderII::FFieldInk Ink(*Session);
const auto* Solid=FCoreStyle::Get().GetBrush("WhiteBrush");
const auto* Plain=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
const bool Contrast=ReadingOptions().HighContrast;
const float TextScale=FMath::Clamp(Ink.Scale,.90f,1.3f);
const float Share=FMath::Clamp(.495f+.20f*(TextScale-1.f),.47f,.555f);
const auto Version=Generation;
const FVector2D OpenCursor=FSlateApplication::Get().GetCursorPos();
Editor.Reset();
Description.Reset();
Markers.SetNum(Rows.Num());
Highlights.SetNum(Rows.Num());
Names.SetNum(Rows.Num());

FString Place=TEXT("In the field");
if (const auto* Island=Session->Island(); Island && Island->Ready && Island->WorldId.IsValid())
{
    if (Island->IsVerdantJourney())
        Place=Verdant::CoveSelection::Name(Island->Recipe.Seed,Island->Digest,Island->Recipe.BankEdition);
    else if (!Island->ReadyValley() &&
        UGameplayStatics::GetCurrentLevelName(Island->GetWorld(),true)==TEXT("L_Windward"))
        Place=TEXT("Windward");
}
const FString State=Session->PC->IsPaused() ? TEXT("PAUSED") : TEXT("WORLD LIVE");
const auto Letter=[&](const FString& Str,int Points,FLinearColor Colour,int Tracking=0)
{
    return SNew(STextBlock).Font(Type("Bold",FMath::RoundToInt(Points*TextScale),Tracking))
        .ColorAndOpacity(Colour).Text(FText::FromString(Str));
};
const auto Hairline=[&](FLinearColor Colour)
{
    return SNew(SBox).HeightOverride(1)
        [ SNew(SBorder).BorderImage(Solid).BorderBackgroundColor(Colour).Padding(0) ];
};
const auto Fit=[](TSharedRef<SWidget> Content)
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        .HAlign(HAlign_Left).VAlign(VAlign_Center)[ Content ];
};

const auto Panel=SNew(SVerticalBox);
Panel->AddSlot().AutoHeight().Padding(0,0,0,16)
[ SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,18,0)
        [ SNew(SRose,Ink.Brass).Visibility(EVisibility::HitTestInvisible) ]
    +SHorizontalBox::Slot().VAlign(VAlign_Center)
        [ SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
                [ Fit(Letter(Session->SessionLabel()+TEXT("    /    ")+State,11,Ink.Brass,150)) ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
                [ SNew(SBox).HeightOverride(58)
                    [ Fit(Letter(Place.ToUpper(),37,Ink.Ivory,-22)) ] ] ] ];

const auto ActionButton=[&](int32 I)
{
    const auto& Row=Rows[I];
    const bool Hero=I==0;
    const bool Available=!!Row.Execute;
    const auto Shape=Hero ? Sign::Resume : Icon(Row.Label);
    const bool Feature=Hero || Shape==Sign::Coat || Shape==Sign::Book || Shape==Sign::Build ||
        Shape==Sign::Bench || Shape==Sign::Settings;
    const auto Shade=Available ? Ink.Ivory : Ink.Mist;
    const auto Accent=Available ? Ink.Brass : Ink.Mist;
    const bool HasValue=!Row.Value.IsEmpty() && (!Available || Row.Value!=TEXT("Solo"));
    const auto Copy=SNew(SVerticalBox);
    Copy->AddSlot().AutoHeight()
        [ SNew(SBox).HeightOverride(Hero ? 49.f : HasValue ? 25.f : 36.f)
            [ Fit(SAssignNew(Names[I],STextBlock)
                .Font(Type(Feature ? "Bold" : "Regular",FMath::RoundToInt((Hero ? 26 : 15)*TextScale),Hero ? 65 : 0))
                .Text(FText::FromString(Hero ? FString(TEXT("RESUME")) : Row.Label)).ColorAndOpacity(Shade)) ] ];
    if (HasValue)
        Copy->AddSlot().AutoHeight()
            [ SNew(SBox).HeightOverride(18)
                [ Fit(SNew(STextBlock).Font(Type("Regular",FMath::RoundToInt(11*TextScale)))
                    .Text(FText::FromString(Row.Value)).ColorAndOpacity(Ink.Mist)) ] ];
    const auto Face=SNew(SHorizontalBox);
    Face->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Hero ? 0.f : 9.f,0,Hero ? 22.f : 12.f,0)
        [ SNew(SBox).WidthOverride(Hero ? 74.f : 28.f).HeightOverride(Hero ? 64.f : 28.f)
            [ SNew(SBorder).BorderImage(Solid).Padding(Hero ? 14.f : 0.f)
                .BorderBackgroundColor(Hero ? Ink.Brass : FLinearColor::Transparent)
                [ SNew(SSign,Shape,Hero ? Ink.Deep : Accent) ] ] ];
    Face->AddSlot().VAlign(VAlign_Center)[ Copy ];
    Face->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4,0,Hero ? 20.f : 7.f,0)
        [ SNew(SBox).WidthOverride(19).HAlign(HAlign_Center)
            [ SAssignNew(Markers[I],STextBlock).ColorAndOpacity(Ink.Brass).Font(Type("Bold",Hero ? 14 : 10)) ] ];
    return SNew(SButton).IsFocusable(false).IsEnabled(Available).ButtonStyle(Plain)
        .ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
        .OnHovered_Lambda([this,I,Version,OpenCursor]{
            if (Generation==Version && !FSlateApplication::Get().GetCursorPos().Equals(OpenCursor,1.))
                FocusRow(I);
        })
        .OnClicked_Lambda([this,I,Version]{
            if (Generation==Version) Choose(I);
            return FReply::Handled();
        })
        [ SNew(SBorder).Padding(0).BorderImage(Solid)
            .BorderBackgroundColor(Hero ? Ink.Pine : FLinearColor::Transparent)
            [ SAssignNew(Highlights[I],SBorder).BorderImage(Solid).Padding(0)
                .BorderBackgroundColor(FLinearColor::Transparent)[ Face ] ] ];
};

Panel->AddSlot().AutoHeight()[ Hairline(Ink.Brass) ];
Panel->AddSlot().AutoHeight()[ SNew(SBox).HeightOverride(64)[ActionButton(0)] ];
Panel->AddSlot().AutoHeight()[ Hairline(Ink.Brass) ];
const auto Columns=SNew(SHorizontalBox);
Panel->AddSlot().AutoHeight().Padding(0,18,0,12)[ Columns ];
for (int Side=0;Side<2;++Side)
{
    const auto Group=SNew(SVerticalBox);
    Columns->AddSlot().FillWidth(1).VAlign(VAlign_Top)
        .Padding(Side ? 13.f : 0.f,0,Side ? 0.f : 13.f,0)[ Group ];
    Group->AddSlot().AutoHeight().Padding(8,0,0,6)
        [ Letter(Side ? TEXT("FIELD KIT") : TEXT("JOURNEYS"),10,Ink.Brass,155) ];
    Group->AddSlot().AutoHeight().Padding(0,0,0,4)[ Hairline(Ink.Brass.CopyWithNewOpacity(.43f)) ];
    const int End=Side ? FieldFooter : FieldBreak;
    for (int I=Side ? FieldBreak : 1;I<End;++I)
        Group->AddSlot().AutoHeight().Padding(0,1)
            [ SNew(SBox).HeightOverride(46)[ ActionButton(I) ] ];
}
Panel->AddSlot().AutoHeight()[ Hairline(Ink.Mist.CopyWithNewOpacity(.33f)) ];
const auto Footer=SNew(SHorizontalBox);
for (int I=FieldFooter;I<Rows.Num();++I)
    Footer->AddSlot().FillWidth(1).Padding(I==FieldFooter ? 0.f : 13.f,0,I==FieldFooter ? 13.f : 0.f,0)
        [ SNew(SBox).HeightOverride(46)[ ActionButton(I) ] ];
Panel->AddSlot().AutoHeight().Padding(0,3)[ Footer ];
Panel->AddSlot().AutoHeight()[ Hairline(Ink.Mist.CopyWithNewOpacity(.33f)) ];
// Fixed hint height keeps each button under the pointer while focus changes.
Panel->AddSlot().AutoHeight().Padding(8,4)
    [ SNew(SBox).HeightOverride(64)
        [ Fit(SAssignNew(Description,STextBlock).WrapTextAt(568)
            .Font(Type("Regular",FMath::RoundToInt(13*TextScale))).LineHeightPercentage(1.12f)
            .Text(FText::FromString(Detail)).ColorAndOpacity(Ink.Ivory)) ] ];
Panel->AddSlot().AutoHeight().Padding(8,0)
    [ SNew(SBox).HeightOverride(23)
        [ Fit(Letter(TEXT("Arrows / D-pad    Browse        Enter / A    Select        Esc / B    Return"),11,Ink.Brass)) ] ];

ChildSlot.Padding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
[ SNew(SOverlay)
    +SOverlay::Slot()[ SNew(SForestEdge,Share,Contrast).Visibility(EVisibility::HitTestInvisible) ]
    +SOverlay::Slot()
        [ SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(Share).Padding(FMargin(24,14,12,14))
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Left).VAlign(VAlign_Center)
                    [ SNew(SBox).WidthOverride(600)[Panel] ] ]
            +SHorizontalBox::Slot().FillWidth(1.f-Share)[SNew(SBox).Visibility(EVisibility::HitTestInvisible)] ] ];
