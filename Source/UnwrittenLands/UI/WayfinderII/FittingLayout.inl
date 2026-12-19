// Included by the optional creator surface only.
namespace WayfinderII
{
inline void SFitting::Build()
{
    using namespace Identity;
    const auto KeepAlive=SharedThis(this);
    ++LayoutVersion;
    Focus=FitFocus{Focus.Wanted};
    Buttons.Reset();
    const FString Typed=NameField ? NameField->GetText().ToString() : FString();
    NameField.Reset();
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Sections=SNew(SVerticalBox);
    auto Choices=SNew(SVerticalBox);
    auto Tabs=SNew(SHorizontalBox);
    auto Actions=SNew(SHorizontalBox);
    auto Frames=SNew(SHorizontalBox);
    auto Action=[&](FitControl Command,const TCHAR* Title,TFunction<void()> Fn,bool Enabled=true){
        Actions->AddSlot().AutoWidth().Padding(3)[ Button({Command},Title,MoveTemp(Fn),false,{},Enabled) ];
    };
    static const TCHAR* SlotNames[]={TEXT("Skin"),TEXT("Eyes"),TEXT("Hair"),TEXT("Hair tips"),TEXT("Face width"),
        TEXT("Outer layer"),TEXT("Footwear"),TEXT("Cloak"),TEXT("Hat"),TEXT("Brows"),TEXT("Trail pack"),TEXT("Presets")};
    auto Category=[&](int Id){
        const auto Active=Id<Count ? Data.Option(Id,Data.Draft.Id[Id]) : TOptional<FCreatorOption>();
        const auto Label=Active ? FString(SlotNames[Id])+TEXT("   ·   ")+Active->Label : FString(SlotNames[Id]);
        Sections->AddSlot().AutoHeight().Padding(0,3)
            [ Button({FitControl::Category,Id},Label,[this,Id]{ PointAt(Id); },Slot==Id) ];
    };
    if (Naming)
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
            Tabs->AddSlot().AutoWidth().Padding(3)[ Button({FitControl::Tab,int(Target)},Title,[this,Target]{ Switch(Target); },Panel==Target) ];
        }
        if (Panel==EPanel::Appearance)
        {
            Category(Presets);
            for (auto Id:{Skin,Face,Eyes,Brows,Hair,Cut}) Category(Id);
        }
        if (Panel==EPanel::Clothing) for (auto Id:{Coat,Mantle,Hat,Footwear,TrailPack}) Category(Id);
        if (Slot==Sets)
        {
            Sections->AddSlot().AutoHeight().Padding(3)[ Button({FitControl::Save},TEXT("Save as…"),[this]{ Name(false); },false,{},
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
            Choices->AddSlot().AutoHeight().Padding(5)[ Text(SlotNames[Slot],Ink->Brass,18) ];
            if (Slot==Presets)
            {
                auto Current=Data.Draft;
                Current.Dress({});
                for (int I=0;I<Creator::PresetCount;++I)
                {
                    const auto Preset=Data.Preset(I);
                    if (!Preset) continue;
                    Choices->AddSlot().AutoHeight().Padding(3)
                    [ Button({FitControl::Preset,I},Preset->Label,[this,I]{ Refresh(Fitting.Preset(I)); },Current==Preset->Appearance,
                        Palette(Preset->Appearance,true)) ];
                }
            }
            else
            {
                auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(3));
                for (int I=0;I<Identity::Available[Slot];++I)
                {
                    const auto O=Data.Option(Slot,I);
                    if (!O) continue;
                    TArray<FLinearColor> Swatch;
                    if (O->Swatch) Swatch.Add(O->Swatch.GetValue());
                    FString Label=O->Label;
                    if (Data.Saved.Id[Slot]==I) Label+=TEXT("  •");
                    if (!O->bAvailable) Label+=TEXT("  (unavailable)");
                    TSharedPtr<SWidget> Mark;
                    if (Panel==EPanel::Clothing || !O->Swatch) Mark=SNew(SFittingMark,*O,Ink->Ivory);
                    Grid->AddSlot(I%2,I/2)
                    [ Button({FitControl::Variant,I,Slot},Label,[this,I,Id=Slot]{ Refresh(Fitting.Select(Id,I)); },Data.Draft.Id[Slot]==I,
                        MoveTemp(Swatch),O->bAvailable,Mark) ];
                }
                Choices->AddSlot().AutoHeight()[ Grid ];
                Choices->AddSlot().AutoHeight().Padding(6)[ Text(TEXT("✓  Preview      •  Equipped"),Ink->Mist,11) ];
            }
        }
        static const TCHAR* Views[]={TEXT("Full"),TEXT("Shoulders"),TEXT("Face"),TEXT("Boots")};
        for (int I=0;I<4;++I) Frames->AddSlot().AutoWidth().Padding(2)
            [ Button({FitControl::Frame,I},Views[I],[this,I]{ Creator::SelectFrame(*View,Frame(I)); }) ];
        Action(FitControl::Undo,TEXT("Undo"),[this]{ Refresh(Fitting.Undo()); },Data.UndoStatus==Result::Ok);
        if (Panel==EPanel::Appearance) Action(FitControl::Shuffle,TEXT("Shuffle"),[this]{ Refresh(Fitting.Shuffle()); });
        if (Panel!=EPanel::Outfits) Action(FitControl::Reset,TEXT("Reset"),[this]{
            Refresh(Panel==EPanel::Appearance ? Fitting.ResetAppearance() : Fitting.ResetClothes());
        });
        if (Data.Previous) Action(FitControl::Previous,TEXT("Previous"),[this]{ Refresh(Fitting.Previous()); });
        Action(FitControl::Discard,TEXT("Discard"),[this]{ Leave(false); });
        Action(FitControl::Apply,TEXT("Apply & wear"),[this]{ Refresh(Fitting.Apply()); });
    }

    auto Rail=[&](TSharedRef<SWidget> Body,float Width){
        return SNew(SBox).WidthOverride(Width*Ink->Scale).MaxDesiredHeight(510*Ink->Scale)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink->Deep).Padding(10)
                [ SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
                    +SScrollBox::Slot()[ Body ] ] ];
    };
    auto Bottom=SNew(SVerticalBox);
    Bottom->AddSlot().AutoHeight().HAlign(HAlign_Center)[ SAssignNew(Status,STextBlock)
        .Font(FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(12*Ink->Scale))).ColorAndOpacity(Ink->Brass) ];
    Bottom->AddSlot().AutoHeight().HAlign(HAlign_Center)[ Actions ];
    if (!Naming) Bottom->AddSlot().AutoHeight().HAlign(HAlign_Center)
        [ Text(TEXT("Drag / right stick   Turn      Wheel / Y   Frame      PgUp / PgDn / LB / RB   Tabs"),Ink->Mist,11) ];
    ChildSlot.Padding(18)
    [ SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[ Tabs ] ]
        +SVerticalBox::Slot().FillHeight(1)
        [ SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(.26f).VAlign(VAlign_Center).HAlign(HAlign_Left)
                [ Rail(Sections,270) ]
            +SHorizontalBox::Slot().FillWidth(.48f).HAlign(HAlign_Center).VAlign(VAlign_Bottom)
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[ Frames ] ]
            +SHorizontalBox::Slot().FillWidth(.26f).VAlign(VAlign_Center).HAlign(HAlign_Right)
                [ Rail(Choices,290) ]
        ]
        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,6)
        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink->Deep).Padding(7)[ Bottom ] ] ]
    ];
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
