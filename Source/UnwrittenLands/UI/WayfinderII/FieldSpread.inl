// Both spreads use the original menu rows. Travel, saves, input and hint
// validation remain owned by SWayfinderMenu even while a view is loading.
#include "ContactSheet.h"
#include "Framework/Application/SlateApplication.h"

void SWayfinderMenu::ComposeSpread(bool Valleys)
{
    using namespace Wayfinder;
    const WayfinderII::FFieldInk Ink(*Session);
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    const auto Version=Generation;
    const FVector2D OpenCursor=FSlateApplication::Get().GetCursorPos();
    const bool Contrast=ReadingOptions().HighContrast;
    const float TextScale=FMath::Clamp(Ink.Scale,.90f,1.22f);
    Editor.Reset();
    Description.Reset();
    Markers.SetNum(Rows.Num());
    Highlights.SetNum(Rows.Num());
    Names.SetNum(Rows.Num());
    const auto Label=[&](const FString& Text,FName Face,int Size,FLinearColor InkColor,int Tracking=0){
        return SNew(STextBlock).Font(Type(Face,FMath::RoundToInt(Size*TextScale),Tracking))
            .ColorAndOpacity(InkColor).Text(FText::FromString(Text));
    };
    const auto Rule=[&]{
        return SNew(SBox).HeightOverride(1)[ SNew(SBorder).BorderImage(White)
            .BorderBackgroundColor(Ink.Brass.CopyWithNewOpacity(.45f)).Padding(0) ];
    };
    TArray<TWeakPtr<SBox>> Slots;
    const auto Button=[&](int32 I){
        const auto& Row=Rows[I];
        const bool Plate=Valleys && I>0 && I<=9;
        const bool Bank=Valleys && I>=10;
        const bool Bench=!Valleys && Row.Label==TEXT("Workshop");
        const bool Hero=!Valleys && I==0;
        const int Size=Hero ? 20 : Plate ? 16 : 15;
        const auto Caption=SNew(SHorizontalBox);
        Caption->AddSlot().AutoWidth().VAlign(VAlign_Center)
            [ SNew(SBox).WidthOverride(20)[ SAssignNew(Markers[I],STextBlock)
                .Font(Type("Regular",9)).ColorAndOpacity(Ink.Brass) ] ];
        if (Plate || Bank)
        {
            // Destinations are a title + secondary descriptor, not two
            // competing text widths. Never shrink a long valley name to
            // fit the descriptor; wrap it while retaining readable type.
            Caption->AddSlot().VAlign(VAlign_Center).HAlign(HAlign_Fill)
            [
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()
                    [ SAssignNew(Names[I],STextBlock)
                        .Font(Type("Bold",FMath::Max(15,FMath::RoundToInt(Size*TextScale))))
                        .ColorAndOpacity(Row.Execute ? Ink.Ivory : Ink.Mist)
                        .Text(FText::FromString(Row.Label)).AutoWrapText(true)
                        .ToolTipText(FText::FromString(Row.Label)) ]
                +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
                    [ SNew(STextBlock).Font(Type("Regular",FMath::Max(11,FMath::RoundToInt(11*TextScale))))
                        .ColorAndOpacity(Ink.Mist).Text(FText::FromString(Row.Value)).AutoWrapText(true)
                        .ToolTipText(FText::FromString(Row.Value)) ]
            ];
        }
        else
        {
        Caption->AddSlot().VAlign(VAlign_Center)
            [ SNew(SScaleBox).HAlign(HAlign_Left).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [ SAssignNew(Names[I],STextBlock).Font(Type(Hero || Bench ? "Bold" : "Regular",FMath::RoundToInt(Size*TextScale)))
                    .ColorAndOpacity(Row.Execute ? Ink.Ivory : Ink.Mist)
                    .Text(FText::FromString(Row.Label)) ] ];
        if (Bench || !Row.Execute)
            Caption->AddSlot().AutoWidth().Padding(8,0,0,0).VAlign(VAlign_Center)
                [ Label(Bench ? FString(TEXT("BUILD")) : Row.Value,"Regular",10,Bench ? Ink.Brass : Ink.Mist,Bench ? 100 : 0) ];
        }
        const auto Stack=SNew(SOverlay);
        if (Plate)
        {
            auto Window=SNew(SBox).Clipping(EWidgetClipping::ClipToBounds);
            Slots.Add(Window);
            Stack->AddSlot()[ Window ];
            Stack->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(9)
                [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(.90f))
                    .Padding(FMargin(8,3))[ Label(FString::Printf(TEXT("%02d"),I),"Bold",10,Ink.Ivory,70) ] ];
        }
        Stack->AddSlot().VAlign(Plate ? VAlign_Bottom : VAlign_Fill)
            [ SNew(SBorder).BorderImage(White).Padding(FMargin(11,7)).VAlign(VAlign_Center)
                .BorderBackgroundColor(Plate ? Ink.Deep.CopyWithNewOpacity(Contrast ? 1.f : .92f) :
                    Hero || Bench || Bank ? Ink.Pine : Ink.Ivory.CopyWithNewOpacity(.055f))
                [ Caption ] ];
        return SNew(SButton).ButtonStyle(Flat).IsFocusable(false).IsEnabled(!!Row.Execute)
            .HAlign(HAlign_Fill).VAlign(VAlign_Fill).ContentPadding(0)
            .OnHovered_Lambda([this,I,Version,OpenCursor]{
                // Rebuilding beneath a stationary pointer must never arm travel.
                if (Generation==Version && !FSlateApplication::Get().GetCursorPos().Equals(OpenCursor,1.))
                    FocusRow(I);
            })
            .OnClicked_Lambda([this,I,Version]{ if (Generation==Version) Choose(I); return FReply::Handled(); })
            [ SAssignNew(Highlights[I],SBorder).BorderImage(White).Padding(Plate ? 3 : 2)
                .BorderBackgroundColor(FLinearColor::Transparent)[ Stack ] ];
    };

    auto Body=SNew(SVerticalBox);
    auto Top=SNew(SHorizontalBox);
    Body->AddSlot().AutoHeight().Padding(0,0,0,10)[ Top ];
    Top->AddSlot().VAlign(VAlign_Center)
        [ SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[ Label(Valleys ? FString(TEXT("DESTINATIONS")) : Session->SessionLabel().ToUpper(),"Bold",10,Ink.Brass,180) ]
            +SVerticalBox::Slot().AutoHeight()[ Label(Valleys ? TEXT("Verdant Valleys") :
                Session->PC->IsPaused() ? TEXT("Journey paused") : TEXT("In the field"),"Light",27,Ink.Ivory) ] ];
    if (Valleys)
    {
        FieldBreak=1;
        // The riverbank uses the Wildwood terrain. Keep its alternate
        // stand out of the nine photographed valley slots.

        Top->AddSlot().AutoWidth().VAlign(VAlign_Center)
            [ SNew(SBox).WidthOverride(152).HeightOverride(44)[ Button(0) ] ];
        auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(4));
        for (int I=1;I<=9;++I) Grid->AddSlot((I-1)/3,(I-1)%3)[ Button(I) ];
        Body->AddSlot().FillHeight(1.f)[ Grid ];
        if (Rows.Num()>10)
        {
            auto Alternatives=SNew(SHorizontalBox);
            for (int I=10;I<Rows.Num();++I)
                Alternatives->AddSlot().FillWidth(1.f).Padding(4,5,4,0)
                    [ SNew(SBox).HeightOverride(72)[ Button(I) ] ];
            Body->AddSlot().AutoHeight()[ Alternatives ];
        }
        Body->AddSlot().AutoHeight().Padding(4,10,0,5)
            [ SNew(SScaleBox).HAlign(HAlign_Left).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [ Label(Detail,"Regular",13,Ink.Ivory) ] ];
        Body->AddSlot().AutoHeight().Padding(4,0)
            [ Label(TEXT("Arrows / D-pad    Browse          Enter / A    Travel          Esc / B    Back"),"Regular",11,Ink.Brass) ];

        // One bounded decode at a time, with no widget or UObject access on the worker.
        // The album and the gallery share cancellation on page changes.
        ReadCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
        const auto Weak=TWeakPtr<SWayfinderMenu>(SharedThis(this));
        const FString Root=FPaths::ProjectContentDir()/TEXT("WayfinderViews");
        Async(EAsyncExecution::ThreadPool,[Weak,Root,Slots=MoveTemp(Slots),Stop=ReadCancel,Version]{
            static const TCHAR* const Views[]={TEXT("Cove"),TEXT("Birch"),TEXT("Bluff"),
                TEXT("Shelf"),TEXT("Sound"),TEXT("Gorge"),TEXT("Wildwood"),TEXT("Corrie"),TEXT("Ridge")};
            for (int I=0;I<int(UE_ARRAY_COUNT(Views)) && !Stop->load();++I)
            {
                auto Frame=WayfinderII::DecodePhoto(Root/(FString(Views[I])+TEXT(".png")),*Stop);
                if (!Frame) continue;
                AsyncTask(ENamedThreads::GameThread,[Slot=Slots[I],Stop,I,Photo=MoveTemp(*Frame)]{
                    if (Stop->load()) return;
                    if (auto Box=Slot.Pin()) if (auto View=WayfinderII::ContactImage(Photo,true))
                    {
                        Box->SetContent(View.ToSharedRef());
                        UE_LOG(LogTemp,Display,TEXT("WAYFINDER_VALLEY_PLATE index=%d"),I+1);
                    }
                });
            }
            AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Version]{
                if (auto Menu=Weak.Pin(); Menu && Menu->Generation==Version && Menu->ReadCancel==Stop)
                    Menu->ReadCancel.Reset();
            });
        });
    }
    else
    {
        Top->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(WayfinderII::SHeadland,Ink.Brass) ];
        Body->AddSlot().AutoHeight()[ SNew(SBox).HeightOverride(62)[ Button(0) ] ];
        auto Columns=SNew(SHorizontalBox);
        Body->AddSlot().AutoHeight().Padding(0,20,0,14)[ Columns ];
        for (int Side=0;Side<2;++Side)
        {
            auto Group=SNew(SVerticalBox);
            Columns->AddSlot().Padding(Side ? 10 : 0,0,Side ? 0 : 10,0)[ Group ];
            Group->AddSlot().AutoHeight().Padding(2,0,0,7)
                [ Label(Side ? TEXT("FIELD KIT") : TEXT("JOURNEYS"),"Bold",11,Ink.Brass,155) ];
            Group->AddSlot().AutoHeight().Padding(0,0,0,6)[ Rule() ];
            const int End=Side ? FieldFooter : FieldBreak;
            for (int I=Side ? FieldBreak : 1;I<End;++I)
                Group->AddSlot().AutoHeight().Padding(0,2)[ SNew(SBox).HeightOverride(44)[ Button(I) ] ];
        }
        auto Footer=SNew(SHorizontalBox);
        for (int I=FieldFooter;I<Rows.Num();++I)
            Footer->AddSlot().Padding(I==FieldFooter ? 0 : 10,0,I==FieldFooter ? 10 : 0,0)
                [ SNew(SBox).HeightOverride(42)[ Button(I) ] ];
        Body->AddSlot().AutoHeight()[ Footer ];
        Body->AddSlot().AutoHeight().Padding(2,14,0,2)
            [ SNew(SBox).MinDesiredHeight(58)[ SAssignNew(Description,STextBlock).WrapTextAt(698)
                .Font(Type("Regular",FMath::RoundToInt(13*TextScale))).ColorAndOpacity(Ink.Mist).Text(FText::FromString(Detail)) ] ];
        Body->AddSlot().AutoHeight()[ Label(TEXT("Enter / A    Select          Esc / B    Return"),"Regular",11,Ink.Brass) ];
    }

    ChildSlot.Padding(0).VAlign(VAlign_Fill).HAlign(HAlign_Fill)
        [ SNew(SBorder).BorderImage(White).Padding(Valleys ? 14 : 26)
            .BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(Valleys ? .83f : .19f))
            [ SNew(SScaleBox).HAlign(Valleys ? HAlign_Center : HAlign_Left).VAlign(VAlign_Center).Stretch(EStretch::ScaleToFit)
                [ SNew(SBox).WidthOverride(Valleys ? 1100 : 772)
                    .HeightOverride(Valleys ? FOptionalSize(696) : FOptionalSize())
                    [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(Contrast ? 1.f : .965f))
                        .Padding(Valleys ? FMargin(24,14) : FMargin(30,26))[ Body ] ] ] ] ];
}
