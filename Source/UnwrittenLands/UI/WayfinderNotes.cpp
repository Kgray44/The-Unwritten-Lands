#include "WayfinderMenu.h"
#include "GameFramework/Pawn.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/SMultiLineEditableText.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"

void SWayfinderMenu::FocusMenu()
{
    FSlateApplication::Get().SetKeyboardFocus(SharedThis(this), EFocusCause::SetDirectly);
}

void SWayfinderMenu::ComposeEditor(const TSharedRef<SVerticalBox>& Book)
{
    const auto* White = FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Ink = Session->Preferences->Options.HighContrast ? FLinearColor::White : Session->HUD->Paper;
    const auto Font = FCoreStyle::GetDefaultFontStyle("Regular",16);
    static const FTextBlockStyle Writing = FTextBlockStyle(FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText"))
        .SetColorAndOpacity(FSlateColor::UseForeground());
    const auto Weak = SharedThis(this).ToWeakPtr();
    Book->AddSlot().AutoHeight().Padding(0,10)
    [
        SNew(SBorder).BorderImage(White).BorderBackgroundColor(Session->HUD->Brass).Padding(FMargin(2,0,0,0))
        [
            SNew(SBorder).BorderImage(White).BorderBackgroundColor(Session->Preferences->Options.HighContrast ?
                FLinearColor::Black : FLinearColor::FromSRGBColor(FColor(29,52,60)))
                .ForegroundColor(Ink).Padding(FMargin(15,13))
            [
                SNew(SBox).MinDesiredHeight(64).MaxDesiredHeight(186)
                [
                    SNew(SOverlay)
                    + SOverlay::Slot()
                    [
                        SAssignNew(Editor, SMultiLineEditableText)
                        .TextStyle(&Writing).Font(Font).WrapTextAt(422).AllowMultiLine(false)
                        .Text(FText::FromString(DraftNote)).ClearKeyboardFocusOnCommit(false)
                        .OnTextChanged_Lambda([Weak](const FText& Text){
                            if (auto Self = Weak.Pin()) Self->DraftNote = Text.ToString();
                        })
                        .OnTextCommitted_Lambda([Weak](const FText&, ETextCommit::Type Commit){
                            if (auto Self = Weak.Pin(); Self && Commit == ETextCommit::OnEnter)
                            {
                                Self->FocusMenu();
                                Self->FocusRow(1);
                            }
                        })
                    ]
                    + SOverlay::Slot().Padding(3,0,0,0)
                    [
                        SNew(STextBlock).Font(Font).ColorAndOpacity(Ink.CopyWithNewOpacity(.78f))
                        .Text(FText::FromString(TEXT("Write an observation…")))
                        .Visibility_Lambda([Weak]{
                            const auto Self = Weak.Pin();
                            return Self && Self->DraftNote.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
                        })
                    ]
                ]
            ]
        ]
    ];
}

void SWayfinderMenu::Notes()
{
    Title = TEXT("Field notes");
    Kicker = TEXT("PERSONAL     /     LOCAL");
    if (Page == EFieldPage::Write)
    {
        Detail = NoteError.IsEmpty() ? TEXT("Up to 180 characters. Enter finishes typing. Saving adds a new entry.") : NoteError;
        if (EditingPlace.IsValid())
        {
            Title=Naming ? TEXT("Name this place") : TEXT("Place note");
            if (NoteError.IsEmpty()) Detail=Naming ? TEXT("Up to 40 characters. The name stays in your personal atlas.")
                : TEXT("Up to 180 characters. This note stays with the selected place.");
        }
        Add(TEXT("Edit text"), [this]{
            FSlateApplication::Get().SetKeyboardFocus(Editor, EFocusCause::SetDirectly);
            if (Editor && !DraftNote.IsEmpty()) Editor->GoTo(ETextLocation::EndOfDocument);
        });
        Add(TEXT("Save entry"), [this]{ SaveNote(); });
        Add(TEXT("Cancel"), [this]{ Back(); });
        return;
    }
    if (Page == EFieldPage::Read)
    {
        NotePage(TEXT("FIELD NOTES"),NoteHeading,CurrentNote,NoteModified,false);
        Detail = TEXT("Copy this note to start a new entry. The original stays in your notebook.");
        Add(TEXT("Copy into new entry"), [this]{
            DraftNote = CurrentNote;
            NoteError.Reset();
            Show(EFieldPage::Write);
        });
        Add(TEXT("Back"), [this]{ Back(); });
        return;
    }
    const FString Folder = Session->Preferences->Directory() / TEXT("Notes-v1");
    auto& Files = IFileManager::Get();
    if (!NotesReady)
    {
        ReadNotes();
        Detail=TEXT("Opening your notebook…");
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    TArray<ENotebook> SectionsAvailable={ENotebook::All};
    if (!Sightings.IsEmpty()) SectionsAvailable.Add(ENotebook::Wildlife);
    if (!Conditions.IsEmpty()) SectionsAvailable.Add(ENotebook::Weather);
    if (!SectionsAvailable.Contains(Notebook)) Notebook=ENotebook::All;
    const auto* Index=Notebook==ENotebook::Wildlife ? &Sightings : Notebook==ENotebook::Weather ? &Conditions : nullptr;
    const int32 Count=Index ? Index->Num() : NoteFiles.Num();
    if (NotesOffset>=Count) NotesOffset=0;
    Detail = Count==0 ? TEXT("A blank page. Notes stay on this device, across journeys.")
                               : TEXT("Local notebook across journeys. Times in UTC.");
    Add(TEXT("Write a note"), [this]{
        DraftNote.Reset();
        NoteError.Reset();
        Show(EFieldPage::Write);
        Choose(0);
    });
    if (SectionsAvailable.Num()>1)
    {
        const TCHAR* Label=Notebook==ENotebook::Wildlife ? TEXT("Natural history") :
            Notebook==ENotebook::Weather ? TEXT("Conditions") : TEXT("All entries");
        if (Index) Title=Label;
        Choice(TEXT("Notebook"),[this,SectionsAvailable](int32 D){
            Notebook=Cycle(SectionsAvailable,Notebook,D);
            NotesOffset=0;
            Show(Page,Focus);
        },FString::Printf(TEXT("%s   ·   %d"),Label,Count));
        Rows.Last().Hint=TEXT("Filter your private entries by how they were recorded. Times in UTC.");
    }
    Browsing={Count,4,NotesOffset,Rows.Num()};
    for (int32 I=NotesOffset; I<FMath::Min(Count,NotesOffset+Browsing.Capacity); ++I)
    {
        const FString& Leaf = NoteFiles[Index ? (*Index)[I] : I];
        const FString Path = Folder / Leaf;
        FString Note;
        if (Files.FileSize(*Path) < 1 || Files.FileSize(*Path) > 1024 ||
            !FFileHelper::LoadFileToString(Note, *Path) || Note.Len() > 180 || Note.Contains(TEXT("\n")) || Note.Contains(TEXT("\r")))
        {
            Add(TEXT("Unreadable note"), nullptr, TEXT("Preserved"));
            continue;
        }
        const auto Date = Files.GetTimeStamp(*Path);
        const FString Heading=Leaf.EndsWith(TEXT(".wildlife.txt")) ? TEXT("Natural history") :
            Leaf.EndsWith(TEXT(".conditions.txt")) ? TEXT("Conditions") : TEXT("Personal observation");
        Add(Note.Left(24) + (Note.Len()>24 ? TEXT("…") : TEXT("")), [this,Note,Date,Heading]{
            CurrentNote = Note;
            NoteModified=Date;
            NoteHeading=Heading;
            Show(EFieldPage::Read);
        }, Date.ToString(TEXT("%Y-%m-%d   %H:%M")));
    }
    if (NotesOffset) Add(TEXT("Newer entries"), [this]{ TurnPage(Browsing.Current()-1,Browsing.FirstRow); });
    if (LimitedNotes) Detail=TEXT("Showing the newest 32,768 notes. Older entries remain on disk.");
    if (Browsing.Current()<Browsing.Last()) Add(TEXT("Older entries"), [this]{ TurnPage(Browsing.Current()+1,Browsing.FirstRow); });
    Add(TEXT("Back"), [this]{ Back(); });
}

void SWayfinderMenu::SaveNote()
{
    FocusMenu();
    const FString Text = DraftNote.TrimStartAndEnd();
#if WAYFINDER_HAS_JOURNEY
    if (EditingPlace.IsValid())
    {
        if (!SaveObservation(Text)) Show(Page);
        return;
    }
#endif
    const FString Folder = Session->Preferences->Directory() / TEXT("Notes-v1");
    // Preserve the Note_*.txt reader. Classify by the route that supplied
    // the observation, never by guessing species or weather from typed text.
    const TCHAR* Suffix=NoteFrom==EFieldPage::Actions ? TEXT(".wildlife.txt") :
        NoteFrom==EFieldPage::Journal ? TEXT(".conditions.txt") : TEXT(".txt");
    const FString File = Folder / (TEXT("Note_") + LexToString(FDateTime::UtcNow().GetTicks()) +
        TEXT("_") + FGuid::NewGuid().ToString() + Suffix);
    if (Text.IsEmpty() || Text.Len() > 180 || Text.Contains(TEXT("\n")) || Text.Contains(TEXT("\r")))
        NoteError = TEXT("Enter one line of 1 to 180 characters.");
    else if (NoteFrom==EFieldPage::Actions && (!ObservedBy.IsValid() || !Session->PC.IsValid() ||
        Session->PC->GetPawn()!=ObservedBy.Get() || !Session->Island() || !Session->Island()->Ready ||
        Session->Island()->WorldId!=ObservedWorld))
        NoteError=TEXT("Your journey changed. The sighting was not saved.");
    else if (!IFileManager::Get().MakeDirectory(*Folder,true) ||
             !FFileHelper::SaveStringToFile(Text,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                 &IFileManager::Get(), FILEWRITE_NoReplaceExisting))
        NoteError = TEXT("Could not store the note. The draft is still here.");
    else
    {
        NotesOffset = 0;
        Notebook=ENotebook::All;
        NotesReady=false;
        if (NoteFrom==EFieldPage::Actions)
        {
            const auto HUD=Session->HUD;
            if (HUD.IsValid()) HUD->CloseFieldMenu();
            if (HUD.IsValid()) HUD->Notify(TEXT("Observation saved in your field notes."));
            return;
        }
        Show(EFieldPage::Notes);
        return;
    }
    Show(Page);
}
