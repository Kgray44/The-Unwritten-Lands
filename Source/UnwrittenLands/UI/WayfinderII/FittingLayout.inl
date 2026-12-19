// Included by the live creator surface only.
namespace WayfinderII
{
inline void SFitting::Build()
{
    using namespace Identity;
    const auto KeepAlive=SharedThis(this);
    NewCards=false;
    ++LayoutVersion;
    Focus=FitFocus{Focus.Wanted};
    Buttons.Reset();
    const FString Typed=NameField ? NameField->GetText().ToString() : FString();
    NameField.Reset();
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Sections=SNew(SVerticalBox);
    auto Categories=SNew(SUniformGridPanel).SlotPadding(FMargin(2));
    int Column=0;
    auto Secondary=SNew(SHorizontalBox);
    auto Choices=SNew(SVerticalBox);
    auto Tabs=SNew(SHorizontalBox);
    auto Actions=SNew(SHorizontalBox);
    auto Frames=SNew(SHorizontalBox);
    auto Action=[&](FitControl Command,const TCHAR* Title,TFunction<void()> Fn,bool Enabled=true){
        const bool Extra=Command==FitControl::Shuffle || Command==FitControl::Reset || Command==FitControl::Previous;
        (Extra ? Secondary : Actions)->AddSlot().FillWidth(Command==FitControl::Apply ? 1.6f : 1.f).Padding(3)[ Button({Command},Title,MoveTemp(Fn),false,{},Enabled) ];
    };
    const TCHAR* SlotNames[]={TEXT("Skin"),TEXT("Eyes"),TEXT("Hair"),
        Data.bPortraitForms ? TEXT("Hair style") : TEXT("Hair tips"),
        Data.bPortraitForms ? TEXT("Face shape") : TEXT("Face width"),
        TEXT("Outerwear"),TEXT("Footwear"),TEXT("Cloak"),TEXT("Hat"),TEXT("Brows"),TEXT("Pack"),TEXT("Presets")};
    auto Category=[&](int Id){
        const int Columns=Panel==EPanel::Appearance ? 4 : 3;
        Categories->AddSlot(Column%Columns,Column/Columns)
            [ Button({FitControl::Category,Id},SlotNames[Id],[this,Id]{ PointAt(Id); },Slot==Id) ];
        ++Column;
    };
    if (ConfirmExit)
    {
        Choices->AddSlot().AutoHeight().Padding(0,10)
            [ Text(TEXT("Discard all unsaved changes?"),Ink->Ivory,16) ];
        Action(FitControl::CancelName,TEXT("Keep editing"),[this]{ BackOrDiscard(); });
        Action(FitControl::Discard,TEXT("Discard"),[this]{ Leave(false); });
    }
    else if (Naming)
    {
        Choices->AddSlot().AutoHeight().Padding(10)[ Text(Renaming ? TEXT("Rename outfit") : TEXT("Name your outfit"),Ink->Ivory,17) ];
        Choices->AddSlot().AutoHeight().Padding(10)
            [ SAssignNew(NameField,SEditableTextBox).Text(FText::FromString(!Typed.IsEmpty() ? Typed :
                Renaming && Data.Outfits.IsValidIndex(Outfit) ? Data.Outfits[Outfit].Name : FString()))
                .SelectAllTextWhenFocused(true)
                .OnTextCommitted_Lambda([Weak=SharedThis(this).ToWeakPtr(),Version=LayoutVersion](const FText&,ETextCommit::Type How){
                    auto Self=Weak.Pin();
                    if (Self && FitActionCurrent(Self->Closed,Self->LayoutVersion,Version) &&
                        Self->Naming && How==ETextCommit::OnEnter) Self->SaveName();
                }) ];
        Action(FitControl::SaveName,TEXT("Keep in draft"),[this]{ SaveName(); });
        Action(FitControl::CancelName,TEXT("Cancel"),[this]{ CancelName(); });
    }
    else
    {
        for (auto Target:{EPanel::Appearance,EPanel::Clothing,EPanel::Outfits})
        {
            const auto* Title=Target==EPanel::Appearance ? TEXT("Appearance") :
                Target==EPanel::Clothing ? TEXT("Wardrobe") : TEXT("Outfits");
            Tabs->AddSlot().FillWidth(Target==EPanel::Appearance ? 1.4f : 1.f).Padding(2)[ Button({FitControl::Tab,int(Target)},FString(Title).ToUpper(),[this,Target]{ Switch(Target); },Panel==Target) ];
        }
        if (Panel==EPanel::Appearance)
        {
            Category(Presets);
            for (auto Id:{Skin,Face,Eyes,Brows,Hair,Cut}) Category(Id);
        }
        if (Panel==EPanel::Clothing) for (auto Id:{Coat,Mantle,Hat,Footwear,TrailPack}) Category(Id);
        if (Slot==Sets)
        {
            Sections->AddSlot().AutoHeight().Padding(3)[ Button({FitControl::Save},TEXT("Save new outfit"),[this]{ Name(false); },false,{},
                Data.Outfits.Num()<FProfile::Capacity) ];
            if (Data.Outfits.IsValidIndex(Outfit))
            {
                Sections->AddSlot().AutoHeight().Padding(3)[ Button({FitControl::Rename,Outfit},TEXT("Rename"),[this]{ Name(true); }) ];
                auto Worn=Data.Draft;
                Worn.Dress(Data.Outfits[Outfit].Clothes);
                Sections->AddSlot().AutoHeight().Padding(3)[ Button({FitControl::Replace,Outfit},TEXT("Update from preview"),
                    [this,Id=Outfit]{
                        Focus.Wanted={FitControl::Outfit,Id};
                        Refresh(Fitting.Replace(Id));
                    },false,{},Worn!=Data.Draft) ];
                Sections->AddSlot().AutoHeight().Padding(3)[ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                        [ Text(Data.Outfits[Outfit].Name,Ink->Brass,12) ] ];
            }
            if (Data.Outfits.IsEmpty()) Choices->AddSlot().AutoHeight().Padding(10)
                [ Text(TEXT("No saved outfits"),Ink->Mist) ];
            for (int I=0;I<Data.Outfits.Num();++I)
            {
                const auto& Set=Data.Outfits[I];
                auto Worn=Data.Draft;
                Worn.Dress(Set.Clothes);
                const bool Wearing=Worn==Data.Draft;
                Choices->AddSlot().AutoHeight().Padding(3)
                [ Button({FitControl::Outfit,I},Set.Name,[this,I]{
                    const auto R=Fitting.TryOn(I);
                    if (R==Result::Ok) Outfit=I;
                    Refresh(R);
                },I==Outfit && Wearing,Palette(Set.Clothes,false),Data.CanFit(Set.Clothes),OutfitMarks(Set.Clothes)) ];
            }
        }
        else
        {
            auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(4));
            if (Slot==Presets)
            {
                auto Current=Data.Draft;
                Current.Dress({});
                for (int I=0;I<Creator::PresetCount;++I)
                {
                    const auto Preset=Data.Preset(I);
                    if (!Preset) continue;
                    Grid->AddSlot(I%3,I/3)
                    [ Button({FitControl::Preset,I},Preset->Label,[this,I]{ Refresh(Fitting.Preset(I)); },Current==Preset->Appearance,
                        Palette(Preset->Appearance,true),true,Card(Portraits->Preset(I))) ];
                }
            }
            else
            {
                const int Columns=Identity::Available[Slot]==2 ? 2 : 3;
                for (int I=0;I<Identity::Available[Slot];++I)
                {
                    const auto O=Data.Option(Slot,I);
                    if (!O) continue;
                    TArray<FLinearColor> Swatch;
                    if (O->Swatch) Swatch.Add(O->Swatch.GetValue());
                    FString Label=O->Label;
                    if (!O->bAvailable) Label+=TEXT("  (unavailable)");
                    auto Mark=Card(Portraits->Option(ESlot(Slot),I));
                    if (!Mark && (Panel==EPanel::Clothing || !O->Swatch)) Mark=SNew(SFittingMark,*O,Ink->Ivory);
                    Grid->AddSlot(I%Columns,I/Columns)
                    [ Button({FitControl::Variant,I,Slot},Label,[this,I,Id=Slot]{ Refresh(Fitting.Select(Id,I)); },Data.Draft.Id[Slot]==I,
                        MoveTemp(Swatch),O->bAvailable,Mark) ];
                }
            }
            Choices->AddSlot().AutoHeight()[ Grid ];
            if (Slot!=Presets)
            {
                const auto Worn=Data.Option(Slot,Data.Saved.Id[Slot]);
                const auto Preview=Data.Option(Slot,Data.Draft.Id[Slot]);
                if (Worn && Preview)
                {
                    FString Summary=FString(TEXT("Wearing  "))+Worn->Label;
                    if (Worn->Item!=Preview->Item) Summary+=FString(TEXT("     /     Trying  "))+Preview->Label;
                    Choices->AddSlot().AutoHeight().Padding(0,8)[ Text(Summary,Ink->Mist,13) ];
                }
            }
        }
        static const TCHAR* Views[]={TEXT("Full"),TEXT("Shoulders"),TEXT("Face"),TEXT("Boots")};
        for (int I=0;I<4;++I) Frames->AddSlot().FillWidth(1).Padding(2)
            [ Button({FitControl::Frame,I},Views[I],[this,I]{ Creator::SelectFrame(*View,Frame(I)); }) ];
        Action(FitControl::Undo,TEXT("Undo"),[this]{ Refresh(Fitting.Undo()); },Data.UndoStatus==Result::Ok);
        if (Panel==EPanel::Appearance) Action(FitControl::Shuffle,TEXT("Shuffle"),[this]{ Refresh(Fitting.Shuffle()); });
        if (Panel!=EPanel::Outfits) Action(FitControl::Reset,TEXT("Reset"),[this]{
            Refresh(Panel==EPanel::Appearance ? Fitting.ResetAppearance() : Fitting.ResetClothes());
        });
        if (Data.Previous) Action(FitControl::Previous,TEXT("Previous"),[this]{ Refresh(Fitting.Previous()); });
        Action(FitControl::Discard,TEXT("Back"),[this]{ BackOrDiscard(); });
        Action(FitControl::Apply,TEXT("APPLY LOOK"),[this]{ Refresh(Fitting.Apply()); });
    }

    // The inspection camera places the subject near 68% of viewport width.
    // Keep all pointer targets outside that area. Navigation and commit stay
    // fixed while only the catalogue scrolls on short screens.
    const FString Heading=ConfirmExit ? TEXT("LEAVE FITTING") : Naming ? TEXT("OUTFIT") :
        Slot==Sets ? TEXT("OUTFITS") : FString(SlotNames[Slot]).ToUpper();
    auto Content=SNew(SVerticalBox);
    if (!Naming && !ConfirmExit)
        Content->AddSlot().AutoHeight().Padding(0,0,0,12)[ Tabs ];
    auto Gallery=SNew(SVerticalBox);
    Gallery->AddSlot().AutoHeight().Padding(4,0,0,10)
        [ SNew(STextBlock).Text(FText::FromString(Heading)).ColorAndOpacity(Ink->Ivory)
            .Font(FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(34*Ink->Scale))) ];
    if (Column) Gallery->AddSlot().AutoHeight().Padding(0,0,0,12)[ Categories ];
    Gallery->AddSlot().AutoHeight()[ Choices ];
    Gallery->AddSlot().AutoHeight()[ Sections ];
    Gallery->AddSlot().AutoHeight().Padding(0,8)[ Secondary ];
    if (!Naming && !ConfirmExit)
    {
        Gallery->AddSlot().AutoHeight().Padding(0,8,0,2)[ Frames ];
        Gallery->AddSlot().AutoHeight().Padding(2,2,2,8)
        [ Button({FitControl::Light},FillLight ? TEXT("Portrait light   /   On") : TEXT("Portrait light   /   Off"),[this]{
            FillLight=!FillLight;
            View->SetPresentation(Player->Preferences->Options.ReducedMotion,FillLight);
            Build();
        },FillLight) ];
    }
    Content->AddSlot().FillHeight(1)
        [ SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
            +SScrollBox::Slot()[ Gallery ] ];
    // Keep both inspection hints visible when the catalogue scrolls at large scales.
    if (!Naming && !ConfirmExit)
    {
        const auto Hint=[&](const TCHAR* Line,int Size)
        {
            Content->AddSlot().AutoHeight().Padding(0,1)
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                    [ Text(Line,Ink->Mist,Size) ] ];
        };
        Hint(TEXT("Drag to turn    /    Scroll to zoom"),12);
        Hint(TEXT("Right stick    Turn & zoom      Y    Frame      LB RB    Tabs"),11);
    }
    Content->AddSlot().AutoHeight().Padding(4,6)
        [ SAssignNew(Status,STextBlock).AutoWrapText(true)
            .Font(FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(13*Ink->Scale))).ColorAndOpacity(Ink->Brass) ];
    Content->AddSlot().AutoHeight()[ Actions ];
    ChildSlot.Padding(0)
    [ SNew(SOverlay)
        +SOverlay::Slot()[ SNew(Pause::SForestEdge,.39f,Player->Preferences->Options.HighContrast).Visibility(EVisibility::HitTestInvisible) ]
        +SOverlay::Slot()
        [ SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(.39f).Padding(FMargin(28,24,26,24))[ Content ]
            +SHorizontalBox::Slot().FillWidth(.61f)[ SNew(SBox).Visibility(EVisibility::HitTestInvisible) ] ] ];
    if (FParse::Param(FCommandLine::Get(),TEXT("unattended")))
        UE_LOG(LogTemp,Display,TEXT("FITTING_VIEW panel=%d slot=%d frame=%d bearing=%d dirty=%d outfits=%d naming=%d discard=%d skin=%d coat=%d eyes=%d"),
            int(Panel),Slot,int(View->Frame),int(View->Bearing),int(Data.bDirty),int(Data.Outfits.Num()),int(Naming),int(ConfirmExit),
            int(Data.Draft.Id[Skin]),int(Data.Draft.Id[Coat]),int(Data.Draft.Id[Eyes]));
    Message();
    if (NameField) FSlateApplication::Get().SetKeyboardFocus(NameField);
    else
    {
        if (Buttons.IsValidIndex(Focus.Best))
            FSlateApplication::Get().SetKeyboardFocus(Buttons[Focus.Best].Widget);
        else FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
    }
}
}
