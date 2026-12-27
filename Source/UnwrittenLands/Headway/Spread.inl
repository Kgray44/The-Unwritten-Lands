// A fixed binding and two independently scrolling leaves. Never shrink the
// handwriting to fit a long entry. Selection remains with Wayfinder's focus owner.
namespace Headway
{
void FJournal::Compose(SWayfinderMenu& Menu)
{
    auto& View=*Menu.Curiosity;
    const WayfinderII::FFieldInk Ink(*Menu.Session);
    const auto* Paper=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    auto Font=[&Ink](FName Face,int32 Size){
        return FCoreStyle::GetDefaultFontStyle(Face,FMath::RoundToInt(Ink.Scale*Size));
    };
    auto Text=[&](const FString& Words,int32 Size,FLinearColor Tint,FName Style="Regular"){
        return SNew(STextBlock).Text(FText::FromString(Words)).Font(Font(Style,Size))
            .AutoWrapText(true).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
            .LineHeightPercentage(1.16f).ColorAndOpacity(Tint);
    };
    Menu.Markers.Reset();
    Menu.Highlights.Reset();
    Menu.Names.Reset();
    Menu.Editor.Reset();
    const uint32 Version=Menu.Generation;
    const auto Weak=Menu.SharedThis(&Menu).ToWeakPtr();
    const bool Writing=Menu.Page==EFieldPage::Write;
    const bool Visible=View.Current(*Menu.Session);
    auto Actions=SNew(SVerticalBox);
    auto Margin=SNew(SVerticalBox);
    auto Lines=SNew(SVerticalBox);
    Actions->AddSlot().AutoHeight()[Text(Menu.Kicker,12,Ink.Brass,"Bold")];
    Actions->AddSlot().AutoHeight().Padding(0,6,0,8)[Text(Menu.Title,23,Ink.Ivory,"Light")];
    if (Visible && Writing && !View.Discard)
    {
        Menu.ComposeEditor(Actions);
        Menu.Editor->SetFont(Font("Regular",17));
        Menu.Editor->SetWrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
        Menu.Editor->SetWrapTextAt(320.f);
    }
    Actions->AddSlot().FillHeight(1)[SAssignNew(Menu.ChapterScroll,SScrollBox).AnimateWheelScrolling(false)];
    for (int32 I=0; I<Menu.Rows.Num(); ++I)
    {
        const auto& Row=Menu.Rows[I];
        auto& Marker=Menu.Markers.AddDefaulted_GetRef();
        auto& Highlight=Menu.Highlights.AddDefaulted_GetRef();
        auto& Label=Menu.Names.AddDefaulted_GetRef();
        auto Arrow=[&,I,Version,Weak,Flat](int32 Direction){
            return SNew(SButton).ButtonStyle(Flat).IsFocusable(false).ContentPadding(FMargin(12,4))
                .Visibility(Row.Change ? EVisibility::Visible : EVisibility::Collapsed)
                .OnClicked_Lambda([Weak,Version,I,Direction]{
                    if (auto M=Weak.Pin(); M && M->Generation==Version)
                    {
                        M->FocusMenu();
                        auto Action=M->Rows[I].Change;
                        if (Action) Action(Direction);
                    }
                    return FReply::Handled();
                })[Text(Direction<0 ? TEXT("‹") : TEXT("›"),20,Ink.Brass)];
        };
        auto Value=Text(Row.Value,13,Ink.Brass);
        if (Writing && Row.Change) View.DialLabel=Value;
        Menu.ChapterScroll->AddSlot().Padding(0,2)
        [ SNew(SButton).ButtonStyle(Flat).IsFocusable(false).ContentPadding(0)
            .HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            .OnHovered_Lambda([Weak,Version,I]{
                if (auto M=Weak.Pin(); M && M->Generation==Version && M->HasKeyboardFocus()) M->FocusRow(I);
            })
            .OnClicked_Lambda([Weak,Version,I]{
                if (auto M=Weak.Pin(); M && M->Generation==Version)
                {
                    M->FocusMenu();
                    M->Choose(I);
                }
                return FReply::Handled();
            })
            [ SAssignNew(Highlight,SBorder).BorderImage(Paper).Padding(FMargin(6,8))
                .BorderBackgroundColor(FLinearColor::Transparent)
                [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [ SNew(SBox).WidthOverride(28)[SAssignNew(Marker,STextBlock).Font(Font("Bold",11)).ColorAndOpacity(Ink.Brass)] ]
                    + SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [ SAssignNew(Label,STextBlock).Text(FText::FromString(Row.Label)).Font(Font("Regular",16))
                        .AutoWrapText(true).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).ColorAndOpacity(Ink.Ivory) ]
                    + SHorizontalBox::Slot().AutoWidth()[Arrow(-1)]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Value]
                    + SHorizontalBox::Slot().AutoWidth()[Arrow(1)] ] ] ];
    }
    Actions->AddSlot().AutoHeight().Padding(0,10,0,0)[Text(Menu.Detail,15,Ink.Brass)];
    const FString Guide=Writing && !View.Discard ?
        TEXT("Enter finishes typing. A opens the letter dial. Use ← → to turn, A to write and X to erase.") :
        TEXT("Enter / A   Choose      Esc / B   Back\nPage keys / LB / RB   Scroll the page");
    Actions->AddSlot().AutoHeight().Padding(0,10,0,0)[Text(Guide,12,Ink.Mist)];

    // Keep the print on its own mount. An unavailable image leaves the text in place.
    const auto* Entry=Visible ? View.Entry() : nullptr;
    if (Visible && View.Image)
    {
        auto Mounts=SNew(SHorizontalBox);
        auto Mount=[&](const TSharedPtr<SWidget>& Photo){
            Mounts->AddSlot().Padding(4,0)
                [ SNew(SBorder).BorderImage(Paper).BorderBackgroundColor(Ink.Ivory).Padding(6)
                    [ Photo.ToSharedRef() ] ];
        };
        Mount(View.Image);
        if (View.Comparing && View.Companion) Mount(View.Companion);
        Margin->AddSlot().FillHeight(View.ReadingPrint ? 2.5f : 1.f).Padding(0,0,0,14)[Mounts];
    }
    Margin->AddSlot().FillHeight(1)[SAssignNew(View.Scroll,SScrollBox).AnimateWheelScrolling(false)
        + SScrollBox::Slot()[Lines]];
    if (Entry)
    {
        const TCHAR* Ribbon=Entry->Status==State::Dismissed ? TEXT("SET ASIDE") :
            Entry->Status==State::Complete ? TEXT("ANSWERED") : TEXT("A QUESTION");
        Lines->AddSlot().AutoHeight()[Text(Ribbon,13,Ink.Brass,"Bold")];
        Lines->AddSlot().AutoHeight().Padding(0,12,0,16)
            [Text(PrivateNotes::Wide(Entry->Lines.front()),22,Ink.Ivory)];
        if (View.Block)
        {
            Lines->AddSlot().AutoHeight()[Text(TEXT("ON RETURN"),13,Ink.Brass,"Bold")];
            Lines->AddSlot().AutoHeight().Padding(0,8)
                [Text(PrivateNotes::Wide(Entry->Lines[View.Block]),18,Ink.Ivory)];
        }
        if (!Entry->Intention.empty())
        {
            Lines->AddSlot().AutoHeight().Padding(0,8)[Text(TEXT("NEXT TIME"),13,Ink.Brass,"Bold")];
            Lines->AddSlot().AutoHeight().Padding(0,8)[Text(PrivateNotes::Wide(Entry->Intention),18,Ink.Ivory)];
        }
        if (!Entry->Site.empty()) Lines->AddSlot().AutoHeight()[Text(TEXT("Linked to your sighting"),14,Ink.Mist)];
    }
    else if (Visible)
    {
        Lines->AddSlot().AutoHeight()[Text(Writing ? TEXT("BESIDE THIS PRINT") : TEXT("IN THIS JOURNEY"),13,Ink.Brass,"Bold")];
        Lines->AddSlot().AutoHeight().Padding(0,12)[Text(Writing ?
            TEXT("Keep a thought in your own words. Add another line when you come back.") :
            TEXT("Choose a question or open a photograph to begin one."),20,Ink.Ivory)];
    }
    Menu.ChildSlot
    [ SNew(SBorder).BorderImage(Paper).BorderBackgroundColor(Ink.Deep).Padding(FMargin(32,24))
        .Visibility_Lambda([Weak,Version,Visible]{
            auto M=Weak.Pin();
            return M && M->Generation==Version && M->Curiosity && (!Visible || M->Curiosity->Bound(*M->Session)) ?
                EVisibility::Visible : EVisibility::Collapsed;
        })
        [ SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(.46f).Padding(0,0,22,0)[Actions]
            + SHorizontalBox::Slot().AutoWidth()
                [ SNew(SBox).WidthOverride(2)[SNew(SBorder).BorderImage(Paper).BorderBackgroundColor(Ink.Brass).Padding(0)] ]
            + SHorizontalBox::Slot().FillWidth(.54f)
                [ SNew(SBorder).BorderImage(Paper).BorderBackgroundColor(Ink.Pine).Padding(FMargin(28,22))[Margin] ] ] ];
}
}
