// Included in WayfinderII::SSurveyChart. Use its bound access, modal focus,
// album reader and cancellation token. No input polling or independent tick.
TSharedPtr<SEditableTextBox> NameBox;
FGuid Naming;
int32 NamingRevision=INDEX_NONE,Choice=0;
FString Feedback,ReaderFolder;
TWeakObjectPtr<UWayfinderPreferences> ReaderProfile;
Meridian::Ruler Pencil;
struct FContour { FVector2f A,B; };
TArray<FContour> Lines;
bool Recording=false;
int32 Tool=INDEX_NONE;
bool ShowReport=false; // Local opt-in for this sheet and this grant only.

bool SameReader() const
{
    const auto* Pref=ReaderProfile.Get();
    return Pref && Pref==Session->Preferences.Get() && Pref->GetLocalPlayer() &&
        Session->PC.IsValid() && Pref->GetLocalPlayer()==Session->PC->GetLocalPlayer() &&
        !ReaderFolder.IsEmpty() && Pref->Directory()==ReaderFolder;
}

void BindInk()
{
    ReaderProfile=Session->Preferences.Get();
    if (ReaderProfile.IsValid() && ReaderProfile->GetLocalPlayer())
        ReaderFolder=ReaderProfile->Directory();
}

void ForgetInk()
{
    if (NameBox && Session->HUD.IsValid() && Session->HUD->IsFieldMenuOpen())
        FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
    Feedback.Reset();
    NameBox.Reset();
    Naming.Invalidate();
    ReaderFolder.Reset();
    ReaderProfile.Reset();
    Pencil={};
    Lines.Reset();
    Recording=false;
    Tool=INDEX_NONE;
    ShowReport=false;
}

static bool Water(const Journey::FMapCell& Cell)
{
    using F=Journey::EFeature;
    return Cell.Feature==F::Creek || Cell.Feature==F::Shore ||
        Cell.Water.Last==Journey::ESurfaceSeen::Creek || Cell.Water.Last==Journey::ESurfaceSeen::Coast;
}

void SurveyInk()
{
    // Rebuild once per revision. At most four levels and two segments per
    // level per measured square, bounded by Journey's 32,768-row ceiling.
    Lines.Reset();
    auto Dry=[this](int N,int E)->std::optional<Meridian::Point>{
        const auto* Cell=Sheet.Cells.Find(FIntPoint(N,E));
        if (!Cell || Water(*Cell) || Cell->Water.Varied) return {};
        return Meridian::Metres(Cell->Sample);
    };
    for (const auto& Item:Sheet.Cells)
    {
        Meridian::SurveySquare(Item.Key.X,Item.Key.Y,Dry,[this](auto A,auto B){
            Lines.Add(FContour{{float(A.North),float(A.East)},{float(B.North),float(B.East)}});
        });
    }
}

template<class Pref>
static FString Distance(const Pref& P,double Metres,int Digits)
{
    if constexpr (requires { P.Measurements().DistanceText(Metres,Digits); })
    {
        const auto Text=P.Measurements().DistanceText(Metres,Digits);
        return FString(UTF8_TO_TCHAR(Text.c_str()));
    }
    else return Digits ? FString::Printf(TEXT("%.1f m"),Metres) : FString::Printf(TEXT("%.0f m"),Metres);
}

void Tell(FString Message)
{
    Feedback=MoveTemp(Message);
    Invalidate(EInvalidateWidgetReason::Paint);
}

void FinishName()
{
    NameBox.Reset();
    Naming.Invalidate();
    Reader->SetContent(SNullWidget::NullWidget);
    FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
}

void BeginName()
{
    if (!Sheet.Places.IsValidIndex(SelectedPlace)) { Tell(TEXT("Select a mark first.")); return; }
    if (Current.State==Journey::EMapState::PrivateReadOnly) { Tell(TEXT("Read-only journal.")); return; }
    Naming=Current.Selected;
    NamingRevision=Current.Revision;
    Choice=0;
    const FFieldInk Ink(*Session);
    const auto Font=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(16*Ink.Scale));
    Reader->SetContent(
        SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Ink.Deep).Padding(18).VAlign(VAlign_Center)
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
            [SNew(STextBlock).Text(FText::FromString(TEXT("Name this mark"))).Font(Font).ColorAndOpacity(Ink.Brass)]
            +SVerticalBox::Slot().AutoHeight()
            [SAssignNew(NameBox,SEditableTextBox).Font(Font).SelectAllTextWhenFocused(true)
                .Text(FText::FromString(Sheet.Places[SelectedPlace].Title))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)
            [SNew(STextBlock).AutoWrapText(true).Font(Font).ColorAndOpacity(Ink.Ivory)
                .Text(FText::FromString(TEXT("Type up to 40 characters or choose with D-pad left / right. Enter / A saves. Esc / B cancels.")))]
        ]);
    // Consume the initiating key's text event before focusing the new editor.
    RegisterActiveTimer(0.f,FWidgetActiveTimerDelegate::CreateLambda(
        [Weak=SharedThis(this).ToWeakPtr(),Expected=Naming](double,float){
            const auto Self=Weak.Pin();
            if (Self && Self->NameBox && Self->Naming==Expected && Self->SameReader() &&
                Self->Session->HUD.IsValid() && Self->Session->HUD->IsFieldMenuOpen())
                FSlateApplication::Get().SetKeyboardFocus(Self->NameBox);
            return EActiveTimerReturnType::Stop;
        }));
}

void WriteInk(bool Rename,bool Toggle=false)
{
    const auto Expected=Current.Selected;
    const int32 Revision=Current.Revision;
    FString Draft;
    if (Rename)
    {
        Draft=NameBox->GetText().ToString().TrimStartAndEnd();
        if (Draft.IsEmpty() || Draft.Len()>40) { Tell(TEXT("Use 1–40 characters.")); return; }
        if (Naming!=Expected || NamingRevision!=Revision)
        { FinishName(); Tell(TEXT("Selection changed. Name discarded.")); return; }
        FinishName();
    }
    auto* PC=Session->PC.Get();
    auto* JourneyOwner=UExplorerJourney::Find(PC); // May refresh the book.
    if (!Sync() || !JourneyOwner || Expected!=Current.Selected || Revision!=Current.Revision)
    { Tell(TEXT("The survey changed. Check the sheet.")); return; }
    if (Current.State==Journey::EMapState::PrivateReadOnly)
    { Tell(TEXT("Read-only journal.")); return; }

    const bool Saved=Rename ? JourneyOwner->Write(Journey::EEvent::Name,Draft,Expected) :
        Toggle ? JourneyOwner->ToggleTrip() : JourneyOwner->Record(true);
    const FString Status=JourneyOwner->Status;
    if (!Sync()) return; // A committed mark remains final. Never retry.
    if (!Saved)
    {
        Tell(!Rename && !Toggle && !Status.IsEmpty() ? Status : FString(TEXT("Could not save. Check journal and footing.")));
        return;
    }
    Recording=JourneyOwner->HasTrip();
    if (!Rename && !Toggle && Sheet.Places.IsValidIndex(SelectedPlace))
        Centre=Plane(Sheet.Places[SelectedPlace].At);
    Tell(!Status.IsEmpty() ? Status : FString(Rename ? TEXT("Name saved.") :
        Toggle ? (Recording ? TEXT("Recording this walk.") : TEXT("Walk ended.")) :
        TEXT("Marked. Take a field photo here to attach it.")));
}

void SightInk()
{
    // The first stop is stable after a rename or a later visit.
    const auto* StopAt=Sheet.Stops.FindByPredicate([this](const auto& S){ return S.Place==Current.Selected; });
    if (!StopAt) { Tell(TEXT("Select a recorded mark.")); return; }
    const auto Line=Access.Sight(Session->PC.Get(),Current.Revision,StopAt->VisitRow);
    if (!Line) { Tell(TEXT("No fix. Stand on measured ground.")); return; }
    if (!Line->Bearing) { Tell(TEXT("At the mark · under half a metre.")); return; }
    const auto& Pref=*Session->Preferences.Get();
    const auto Nav=Meridian::ReadNavigation(Pref);
    FString Text=FString::Printf(TEXT("To mark   %03d° true   ·   %s"),*Line->Bearing,
        *Distance(Pref,Line->HorizontalMetres,1));
    if (Nav.TurnHelp && Line->Turn)
        Text+=*Line->Turn==0 ? FString(TEXT("   ·   ahead")) : FString::Printf(TEXT("   ·   %s %d°"),
            *Line->Turn<0 ? TEXT("left") : TEXT("right"),FMath::Abs(*Line->Turn));
    if (Nav.Method==Meridian::Depth::Navigator)
        Text+=TEXT("   ·   rise ")+Distance(Pref,Line->RiseMetres,1);
    Tell(MoveTemp(Text));
}

void OpenOriginal()
{
    if (!SelectedPlaceValid()) return;
    Turn(0);
    if (!Record || !Meridian::FirstPrint(Page,Record->Notes.Num(),Record->Photos.Num()))
    {
        CloseReader();
        Tell(TEXT("No print attached here yet."));
        return;
    }
    Turn(0); // Existing verified reader, never substitute a newer print on failure.
}

FString PrintHeading(int32 Index) const
{
    if (!Record || !Record->Photos.IsValidIndex(Index)) return TEXT("Photograph");
    const auto& Shot=Record->Photos[Index];
    const auto When=FDateTime(Shot.Utc).ToString(TEXT("%d %b %Y   %H:%M:%S UTC"));
    return FString::Printf(TEXT("Print %d of %d   ·   %s"),Index+1,Record->Photos.Num(),*When);
}

void SketchInk()
{
    const Meridian::Point Tip{-Centre.Y,Centre.X,0.};
    if (!Pencil.End && !Tip.Valid()) { Tell(TEXT("Pan back onto the sheet.")); return; }
    Pencil.Place(Tip);
    if (const auto Line=Pencil.Reading<Journey::FSurveyLine>())
    {
        const FString Span=Distance(*Session->Preferences.Get(),Line->Horizontal,1);
        Tell(Line->HasBearing ? FString::Printf(TEXT("Sketch   %03d° true   ·   %s   ·   unverified"),
            Line->Degrees(),*Span) : FString(TEXT("Sketch   ·   points coincide")));
    }
    else Tell(Pencil.Start ? TEXT("Pan or select a mark, then sketch the other end.") : TEXT("Sketch cleared."));
}

bool SelectedPlaceValid()
{
    if (Sheet.Places.IsValidIndex(SelectedPlace)) return true;
    Tell(TEXT("Select a mark first."));
    return false;
}

enum class EInk { Mark, Name, Print, Sight, Sketch, Track, Read, Walk, None };

void ToggleReport()
{
    if (!Sync()) return;
    Tool=INDEX_NONE;
    ShowReport=Current.CreekExcerpt.IsSet() && !ShowReport;
    Tell(ShowReport ? TEXT("Shared creek · hatched area only · hide with J or View then Y") :
        Current.CreekExcerpt ? TEXT("Shared area hidden.") : TEXT("No shared creek report."));
}

void InkAction(EInk Command)
{
    Tool=INDEX_NONE;
    if (Command==EInk::Walk)
    {
        Clear();
        if (Session->HUD.IsValid()) Session->HUD->CloseFieldMenu();
        return;
    }
    if (!Sync() || Page.Index>=0 || NameBox) return;
    Feedback.Reset();
    switch (Command)
    {
    case EInk::Mark: WriteInk(false); break;
    case EInk::Name: BeginName(); break;
    case EInk::Print: OpenOriginal(); break;
    case EInk::Sight: SightInk(); break;
    case EInk::Sketch: SketchInk(); break;
    case EInk::Track: WriteInk(false,true); break;
    case EInk::Read: if (SelectedPlaceValid()) Turn(0); break;
    default: break;
    }
    Invalidate(EInvalidateWidgetReason::Paint);
}

FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E) override
{
    const auto K=E.GetKey();
    if (NameBox)
    {
        const bool Cancel=K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right || K==EKeys::F10;
        const bool Save=K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom;
        const bool Left=K==EKeys::Gamepad_DPad_Left,Right=K==EKeys::Gamepad_DPad_Right;
        if (!Cancel && !Save && !Left && !Right) return FReply::Unhandled();
        if (!E.IsRepeat() && Sync() && NameBox)
        {
            if (Cancel) { FinishName(); Tell(TEXT("Name unchanged.")); }
            else if (Save) WriteInk(true);
            else
            {
                static const TCHAR* Names[]={TEXT("Cherry bend"),TEXT("Split stone"),TEXT("Mill ford"),TEXT("Upper bank")};
                Choice=(Choice+(Left ? 4 : 1))%5;
                NameBox->SetText(FText::FromString(Choice ? FString(Names[Choice-1]) : Sheet.Places[SelectedPlace].Title));
            }
        }
        return FReply::Handled();
    }
    return FReply::Unhandled();
}

bool InkKey(const FKeyEvent& E)
{
    if (NameBox) return true;
    const auto K=E.GetKey();
    EInk Command=EInk::None;
    if (K==EKeys::F10 || K==EKeys::Gamepad_Special_Right) Command=EInk::Walk;
    else if (Page.Index>=0) return false;
    else if (K==EKeys::J || (Tool>=0 && K==EKeys::Gamepad_FaceButton_Top))
    {
        if (!E.IsRepeat()) ToggleReport();
        return true;
    }
    else if (K==EKeys::Gamepad_Special_Left || K==EKeys::SpaceBar)
    {
        if (!E.IsRepeat()) Tool=Tool<0 ? 0 : INDEX_NONE;
        Invalidate(EInvalidateWidgetReason::Paint);
        return true;
    }
    else if (Tool>=0)
    {
        if (K==EKeys::Left || K==EKeys::Gamepad_DPad_Left) Tool=(Tool+7)%8;
        if (K==EKeys::Right || K==EKeys::Gamepad_DPad_Right) Tool=(Tool+1)%8;
        if (K==EKeys::Up || K==EKeys::Down || K==EKeys::Gamepad_DPad_Up || K==EKeys::Gamepad_DPad_Down)
            Tool=(Tool+4)%8;
        if (!E.IsRepeat() && (K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right)) Tool=INDEX_NONE;
        if (!E.IsRepeat() && (K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom))
            InkAction(EInk(Tool));
        Invalidate(EInvalidateWidgetReason::Paint);
        return true;
    }
    else if (K==EKeys::R || K==EKeys::Gamepad_RightTrigger) Command=EInk::Mark;
    else if (K==EKeys::N || K==EKeys::Gamepad_LeftThumbstick) Command=EInk::Name;
    else if (K==EKeys::P || K==EKeys::Gamepad_LeftTrigger) Command=EInk::Print;
    else if (K==EKeys::H || K==EKeys::Gamepad_RightThumbstick) Command=EInk::Sight;
    else if (K==EKeys::G) Command=EInk::Sketch;
    else if (K==EKeys::T) Command=EInk::Track;
    if (Command==EInk::None)
    {
        if (!Feedback.IsEmpty()) { Feedback.Reset(); Invalidate(EInvalidateWidgetReason::Paint); }
        return false;
    }
    if (!E.IsRepeat()) InkAction(Command);
    return true;
}
