#include "PrivateNotes.inl"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/SMultiLineEditableText.h"

namespace Headway
{
struct FJournalState
{
    std::optional<Book> Notes;
    WayfinderPrints::FOrigin Origin;
    Print Selected;
    bool FromAlbum=false, ReadingPrint=false, Discard=false;
    int32 Offset=0, Letter=0, Block=0, ReturnRow=0;
    bool Loading=false, Retry=false, Planning=false, Picking=false, Comparing=false;
    int32 PairOffset=0;
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<APawn> Pawn;
    TWeakObjectPtr<UWayfinderPreferences> Preferences;
    int32 LocalIndex=INDEX_NONE;
    TSharedPtr<STextBlock> DialLabel;
    TSharedPtr<SWidget> Image, Companion;
    TSharedPtr<SScrollBox> Scroll;
    FString Message;
    static constexpr const TCHAR* Dial=TEXT("abcdefghijklmnopqrstuvwxyz ?.,!'-ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");

    // Visibility is evaluated even when nothing changes. Avoid hashing paths,
    // sampling terrain or iterating actors from a Slate attribute.
    bool Bound(const FWayfinderSession& User) const
    {
        const auto* PC=User.PC.Get();
        const auto* Prefs=Preferences.Get();
        return Notes && PC && Origin.Player==User.PC && PC->GetWorld()==Origin.Level.Get() &&
            PC->GetNetMode()==NM_Standalone && PC->IsLocalController() && User.HUD.IsValid() &&
            User.HUD->GetOwningPlayerController()==PC && Prefs && Preferences==User.Preferences &&
            PC->GetLocalPlayer() && Prefs->GetLocalPlayer()==PC->GetLocalPlayer() &&
            PC->GetLocalPlayer()->GetLocalPlayerIndex()==LocalIndex &&
            Pawn.IsValid() && PC->GetPawn()==Pawn.Get() && Island.IsValid() && Island->Ready &&
            Island->WorldId==Origin.Island && Island->Digest==Notes->Owner().Generation &&
            Island->AuthoredRevision==int32(Notes->Owner().Authored) && !User.FrontDoor;
    }
    bool Current(const FWayfinderSession& User) const
    {
        const auto Now=WayfinderPrints::Origin(User);
        return Bound(User) && Now && Origin.Matches(*Now) && PrivateNotes::Local(User).Allows(Notes->Owner());
    }
    const Page* Entry() const { return Notes ? Notes->Find(Selected.PhotoId) : nullptr; }
};

void FJournal::OfferIndex(SWayfinderMenu& Menu)
{
    const auto Access=PrivateNotes::Local(*Menu.Session);
    if (!Access.Allows(Access.Owner)) return;
    Menu.Add(TEXT("Curiosities"),[&Menu]{ Enter(Menu,nullptr); });
    Menu.Rows.Last().Hint=TEXT("Return to a question and its photograph in this journey.");
}

void FJournal::OfferPrint(SWayfinderMenu& Menu,const FFieldPrint& Shot)
{
    const auto Access=PrivateNotes::Local(*Menu.Session);
    if (!Access.Allows(Access.Owner) || PrivateNotes::Guid(Shot.World)!=Access.Owner.World ||
        Shot.JournalCaption(Menu.SelectedPrint,Menu.Archive->Hash).IsEmpty()) return;
    Menu.Add(TEXT("Keep a question"),[&Menu,Shot]{ Enter(Menu,&Shot); },TEXT("Private"));
    Menu.Rows.Last().Hint=Menu.PrintStatus.IsEmpty() ?
        TEXT("Write a curiosity or reopen this print’s page.") : Menu.PrintStatus;
}

void FJournal::Enter(SWayfinderMenu& Menu,const FFieldPrint* Shot)
{
    auto& User=*Menu.Session;
    const auto Origin=WayfinderPrints::Origin(User);
    const auto Access=PrivateNotes::Local(User);
    if (!Origin || !Access.Allows(Access.Owner)) return;
    auto StatePtr=MakeShared<FJournalState>();
    auto& View=*StatePtr;
    View.Origin=*Origin;
    View.Island=User.Island();
    View.Pawn=User.PC->GetPawn();
    View.Preferences=User.Preferences;
    View.LocalIndex=User.PC->GetLocalPlayer()->GetLocalPlayerIndex();
    View.FromAlbum=Shot!=nullptr;
    View.Notes=PrivateNotes::Read(PrivateNotes::Path(User,Access.Owner),Access);
    if (Shot)
    {
        if (!Menu.Archive || !Menu.Archive->Owner.Matches(*Origin) || !Menu.PrintImage ||
            Menu.SelectedPrint!=Shot->Filename || Menu.Archive->Hash!=Shot->ImageHash) return;
        View.Selected=PrivateNotes::Reference(*Shot);
        // A transient camera match is insufficient. Wait for the profile's durable sidecar.
        if (!PrivateNotes::Resolve(Origin->Profile,Access.Owner,View.Selected))
        {
            Menu.PrintStatus=TEXT("The private print record isn’t ready. Try again from the album.");
            Menu.Show(Menu.Page,Menu.Focus);
            return;
        }
        if (View.Notes && !View.Notes->CanOpen(Access,{Access.Owner,View.Selected}))
        {
            Menu.PrintStatus=TEXT("This print doesn’t match. Open Curiosities to read the saved page.");
            Menu.Show(Menu.Page,Menu.Focus);
            return;
        }
        Menu.PrintStatus.Reset();
        View.Image=Menu.PrintImage;
    }
    Menu.Curiosity=StatePtr;
    if (Shot && View.Notes && !View.Entry()) Write(Menu);
    else Menu.Show(EFieldPage::Read);
}

void FJournal::Write(SWayfinderMenu& Menu,bool Planning)
{
    auto& View=*Menu.Curiosity;
    if (!View.Current(*Menu.Session)) { Leave(Menu); return; }
    View.Planning=Planning;
    View.Comparing=false;
    View.Companion.Reset();
    Menu.DraftNote=Planning ? PrivateNotes::Wide(View.Entry()->Intention) : FString();
    View.Message.Reset();
    View.Discard=false;
    View.Retry=false;
    View.ReadingPrint=false;
    Menu.Show(EFieldPage::Write);
    Menu.Choose(0);
}

void FJournal::Save(SWayfinderMenu& Menu)
{
    auto& View=*Menu.Curiosity;
    Menu.FocusMenu();
    if (!View.Current(*Menu.Session)) { Leave(Menu); return; }
    const auto Text=PrivateNotes::Narrow(Menu.DraftNote);
    const bool New=!View.Entry();
    if (!ValidLine(Text) || Menu.DraftNote.TrimStartAndEnd().IsEmpty())
        View.Message=TEXT("Write one line of up to 180 characters.");
    else if (!New && !View.Planning && View.Entry()->Lines.size()>=Book::MaxLines)
        View.Message=TEXT("This page is full. Your draft is still here.");
    else if (PrivateNotes::Apply(*Menu.Session,*View.Notes,[&](Book& Next){
        if (View.Planning) return Next.Plan(View.Selected.PhotoId,Text);
        return New ? Next.Ask({Next.Owner(),View.Selected},Text) : Next.Add(View.Selected.PhotoId,Text);
    }))
    {
        Menu.DraftNote.Reset();
        View.Message=TEXT("Saved privately.");
        View.Block=int32(View.Entry()->Lines.size())-1;
        Menu.Show(EFieldPage::Read);
        return;
    }
    else
    {
        View.Retry=true;
        View.Message=TEXT("Couldn’t save. Reload to check for changes. Your draft stays here.");
    }
    Menu.Show(EFieldPage::Write,1);
}

void FJournal::Leave(SWayfinderMenu& Menu)
{
    const auto Old=Menu.Curiosity;
    Menu.FocusMenu();
    Menu.Curiosity.Reset();
    Menu.DraftNote.Reset();
    if (Old->FromAlbum && Old->Current(*Menu.Session))
    {
        // Return to the contact sheet. Never reopen a numbered file without its ID.
        Menu.Show(EFieldPage::Album,Menu.AlbumRow);
    }
    else Menu.Show(EFieldPage::Journal,Menu.JournalRow);
}

void FJournal::Back(SWayfinderMenu& Menu)
{
    auto& View=*Menu.Curiosity;
    Menu.FocusMenu();
    if (!View.Current(*Menu.Session)) { Leave(Menu); return; }
    if (Menu.Page==EFieldPage::Write)
    {
        if (!Menu.DraftNote.IsEmpty())
        {
            View.Discard=!View.Discard;
            Menu.Show(EFieldPage::Write);
            return;
        }
        if (!View.Entry()) { Leave(Menu); return; }
    }
    else if (View.Picking)
    {
        View.Picking=false;
        View.Message.Reset();
        Menu.Show(EFieldPage::Read);
        return;
    }
    else if (View.ReadingPrint)
    {
        View.ReadingPrint=false;
        View.Comparing=false;
        View.Companion.Reset();
        View.Loading=false;
        View.Message.Reset();
        Menu.Show(EFieldPage::Read);
        return;
    }
    else if (!View.FromAlbum && View.Entry()) View.Selected={};
    else { Leave(Menu); return; }
    View.Image.Reset();
    View.Block=0;
    View.Message.Reset();
    Menu.Show(EFieldPage::Read,View.Entry() ? 0 : View.ReturnRow);
}

void FJournal::Reopen(SWayfinderMenu& Menu,bool Compare)
{
    auto& View=*Menu.Curiosity;
    if (!View.Current(*Menu.Session) || !View.Entry()) { Leave(Menu); return; }
    const auto* Paired=Compare ? View.Notes->Find(View.Entry()->CompareId) : nullptr;
    if (Compare && !Paired) return;
    const Print Other=Paired ? Paired->Original : Print{};
    View.Comparing=Compare;
    View.Companion.Reset();
    const auto Busy=Menu.Session->Decoding;
    View.Image.Reset();
    View.ReadingPrint=true;
    const bool Wait=Busy->exchange(true);
    View.Loading=!Wait;
    View.Message=Wait ? TEXT("Another print is opening. Try again.") : TEXT("Opening the original…");
    Menu.Show(EFieldPage::Read);
    if (Wait) return;
    auto Stop=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    Menu.ReadCancel=Stop;
    const auto Weak=Menu.SharedThis(&Menu).ToWeakPtr();
    Async(EAsyncExecution::ThreadPool,[Weak,Stop,Busy,Other,Version=Menu.Generation,Expected=View.Selected,
        Folder=View.Origin.Profile,Owner=View.Notes->Owner()]{
        TOptional<FieldAtlas::FFrame> Frame,Second;
        const auto Shot=PrivateNotes::Resolve(Folder,Owner,Expected);
        if (Shot && !Stop->load())
            Frame=FieldAtlas::LoadFrame(*Shot,Shot->Filename,Shot->ImageHash,&*Stop);
        if (Frame && !Other.PhotoId.empty() && !Stop->load())
        {
            // Sequential bounded decodes. Never display the second as a fallback.
            const auto Pair=PrivateNotes::Resolve(Folder,Owner,Other);
            if (Pair) Second=FieldAtlas::LoadFrame(*Pair,Pair->Filename,Pair->ImageHash,&*Stop);
        }
        if (Stop->load()) { Busy->store(false); return; }
        AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Busy,Version,Expected,Owner,Other,
            Frame=MoveTemp(Frame),Second=MoveTemp(Second)]{
            Busy->store(false);
            auto Target=Weak.Pin();
            if (!Target || Stop->load() || Target->Generation!=Version || Target->ReadCancel!=Stop ||
                Target->Page!=EFieldPage::Read || !Target->Curiosity) return;
            auto& Active=*Target->Curiosity;
            if (!Active.Current(*Target->Session) || !Active.ReadingPrint ||
                !Active.Notes->Matches(PrivateNotes::Local(*Target->Session),Active.Selected.PhotoId,{Owner,Expected}))
            { Leave(*Target); return; }
            Active.Loading=false;
            if (Frame) Active.Image=WayfinderII::ContactImage(*Frame);
            Active.Message=Active.Image ? TEXT("Original photograph") : TEXT("Print unavailable. Your words are safe.");
            if (Active.Image && Active.Comparing)
            {
                if (Second && Active.Entry()->CompareId==Other.PhotoId &&
                    Active.Notes->Matches(PrivateNotes::Local(*Target->Session),Other.PhotoId,{Owner,Other}))
                    Active.Companion=WayfinderII::ContactImage(*Second);
                Active.Message=Active.Companion ? TEXT("Original on the left. Comparison on the right.") :
                    TEXT("Comparison unavailable. Showing only your original.");
            }
            Target->Show(EFieldPage::Read);
        });
    });
}

void FJournal::Type(SWayfinderMenu& Menu,bool Erase)
{
    auto& View=*Menu.Curiosity;
    if (!View.Current(*Menu.Session)) { Leave(Menu); return; }
    if (Erase)
    {
        if (!Menu.DraftNote.IsEmpty())
        {
            const auto End=Menu.DraftNote[Menu.DraftNote.Len()-1];
            Menu.DraftNote.LeftChopInline(End>=0xdc00 && End<=0xdfff && Menu.DraftNote.Len()>1 ? 2 : 1);
        }
    }
    else if (Menu.DraftNote.Len()<180) Menu.DraftNote.AppendChar(View.Dial[View.Letter]);
    Menu.Editor->SetText(FText::FromString(Menu.DraftNote));
    Menu.Editor->GoTo(ETextLocation::EndOfDocument);
}

bool FJournal::Preview(SWayfinderMenu& Menu,const FKeyEvent& Event)
{
    const auto Key=Event.GetKey();
    auto& View=*Menu.Curiosity;
    if (View.Notes && !View.Bound(*Menu.Session)) { Leave(Menu); return true; }
    if (Menu.Page!=EFieldPage::Write)
    {
        const bool Up=Key==EKeys::PageUp || Key==EKeys::Gamepad_LeftShoulder;
        if (!Up && Key!=EKeys::PageDown && Key!=EKeys::Gamepad_RightShoulder) return false;
        if (View.Scroll)
            View.Scroll->SetScrollOffset(FMath::Clamp(View.Scroll->GetScrollOffset()+(Up ? -100.f : 100.f),
                0.f,View.Scroll->GetScrollOffsetOfEnd()));
        return true;
    }
    if (View.Discard) return false;
    if (Key==EKeys::Gamepad_FaceButton_Left)
    {
        if (!Event.IsRepeat()) Type(Menu,true);
        return true;
    }
    if (!Menu.HasFocusedDescendants()) return false;
    const bool Pad=Key==EKeys::Gamepad_FaceButton_Bottom;
    if (Pad || Key==EKeys::Gamepad_FaceButton_Right || Key==EKeys::Escape)
    {
        Menu.FocusMenu();
        Menu.FocusRow(Pad ? 2 : Menu.Rows.Num()-1);
        return true;
    }
    return false;
}

void FJournal::Build(SWayfinderMenu& Menu)
{
    auto& View=*Menu.Curiosity;
    Menu.Kicker=TEXT("FIELD JOURNAL    /    PRIVATE");
    Menu.Title=TEXT("Curiosities");
    Menu.Detail=View.Message;
    if (!View.Current(*Menu.Session))
    {
        Menu.Detail=TEXT("This notebook is unavailable. Existing records were left intact.");
        Menu.Add(TEXT("Back"),[&Menu]{ Leave(Menu); });
        return;
    }
    if (Menu.Page==EFieldPage::Write)
    {
        Menu.Title=View.Planning ? TEXT("An intention") : View.Entry() ? TEXT("Another observation") : TEXT("A question to keep");
        if (View.Discard)
        {
            Menu.Detail=TEXT("Discard the unsaved line?");
            Menu.Add(TEXT("Keep writing"),[&Menu]{ Back(Menu); });
            Menu.Add(TEXT("Discard line"),[&Menu,&View]{ Menu.DraftNote.Reset(); View.Discard=false; Back(Menu); });
            return;
        }
        Menu.Add(TEXT("Edit text"),[&Menu]{
            FSlateApplication::Get().SetKeyboardFocus(Menu.Editor,EFocusCause::SetDirectly);
            Menu.Editor->GoTo(ETextLocation::EndOfDocument);
        });
        Menu.Add(View.Planning ? TEXT("Save intention") : View.Entry() ? TEXT("Save observation") : TEXT("Save as curiosity"),[&Menu]{ Save(Menu); });
        Menu.Choice(TEXT("Letter"),[&Menu,&View](int32 D){
            const int32 N=FCString::Strlen(View.Dial);
            View.Letter=(View.Letter+D+N)%N;
            Menu.Rows[2].Value=View.Dial[View.Letter]==' ' ? TEXT("Space") : FString::Chr(View.Dial[View.Letter]);
            if (View.DialLabel) View.DialLabel->SetText(FText::FromString(Menu.Rows[2].Value));
        },View.Dial[View.Letter]==' ' ? TEXT("Space") : FString::Chr(View.Dial[View.Letter]));
        Menu.Rows.Last().Execute=[&Menu]{ Type(Menu,false); };
        if (View.Retry) Menu.Add(TEXT("Reload and review"),[&Menu,&View]{
            if (!View.Current(*Menu.Session)) { Leave(Menu); return; }
            const auto Access=PrivateNotes::Local(*Menu.Session);
            auto Latest=PrivateNotes::Read(PrivateNotes::Path(*Menu.Session,Access.Owner),Access);
            if (Latest && View.Notes->CanResumeDraft(*Latest,View.Selected,View.Planning))
            {
                View.Notes=std::move(Latest);
                View.Block=View.Entry() ? int32(View.Entry()->Lines.size())-1 : 0;
                View.Retry=false;
                View.Message=TEXT("Review the saved lines before you save your draft.");
            }
            else View.Message=TEXT("The page changed or is unavailable. Copy your draft before reopening.");
            Menu.Show(Menu.Page);
        });
        Menu.Add(TEXT("Cancel"),[&Menu]{ Back(Menu); });
        return;
    }
    const auto* Entry=View.Entry();
    if (!Entry || View.Picking)
    {
        if (View.Picking) Menu.Title=TEXT("Pair with a question");
        auto& Offset=View.Picking ? View.PairOffset : View.Offset;
        const auto& Entries=View.Notes->Pages();
        if (Entries.empty()) Menu.Detail=TEXT("Open a photograph and choose Keep a question.");
        constexpr int32 Sheet=6;
        const auto Order=View.Notes->Index(View.Picking ? View.Selected.PhotoId : std::string{});
        const int32 Count=int32(Order.size());
        const int32 End=FMath::Min(Offset+Sheet,Count);
        for (int32 I=Offset; I<End; ++I)
        {
            const auto& Item=Entries[Order[I]];
            const auto Label=FString::Printf(TEXT("Page %d   ·   Print %s\n%s"),int32(Order[I])+1,
                *PrivateNotes::Wide(Item.Original.Leaf).Mid(10).LeftChop(4),*PrivateNotes::Wide(Item.Lines.front()));
            Menu.Add(Label,[&Menu,&View,Shot=Item.Original]{
                if (View.Picking)
                {
                    const bool Saved=PrivateNotes::Apply(*Menu.Session,*View.Notes,[&](Book& Next){
                        return Next.Pair(View.Selected.PhotoId,Shot.PhotoId);
                    });
                    View.Picking=false;
                    if (Saved) Reopen(Menu,true);
                    else { View.Message=TEXT("Couldn’t save the comparison."); Menu.Show(Menu.Page); }
                    return;
                }
                View.ReturnRow=Menu.Focus;
                View.Selected=Shot;
                View.Block=0;
                View.Message.Reset();
                Menu.Show(EFieldPage::Read);
            },Item.Status==State::Open ? TEXT("") : Item.Status==State::Dismissed ? TEXT("Set aside") : TEXT("Answered"));
        }
        if (Offset) Menu.Add(TEXT("Newer questions"),[&Menu,&Offset]{ Offset-=Sheet; Menu.Show(Menu.Page); });
        if (End<Count) Menu.Add(TEXT("Earlier questions"),[&Menu,&Offset]{ Offset+=Sheet; Menu.Show(Menu.Page); });
        if (!View.Picking) Menu.Add(TEXT("Quiet cues"),[&Menu,&View]{
            const bool Changed=PrivateNotes::Apply(*Menu.Session,*View.Notes,[](Book& Next){return Next.SetCues(!Next.Cues());});
            View.Message=Changed ? TEXT("") : TEXT("Couldn’t save this preference.");
            Menu.Show(Menu.Page,Menu.Focus);
        },View.Notes->Cues() ? TEXT("On") : TEXT("Off"));
    }
    else if (View.ReadingPrint)
    {
        Menu.Title=View.Comparing ? TEXT("Side by side") : TEXT("The original print");
        if (View.Image && Entry->Status==State::Open)
            Menu.Add(TEXT("Add observation"),[&Menu]{ Write(Menu); });
        if (!View.Loading && (!View.Image || (View.Comparing && !View.Companion)))
            Menu.Add(TEXT("Try again"),[&Menu,&View]{ Reopen(Menu,View.Comparing); });
    }
    else
    {
        Menu.Add(TEXT("Open print"),[&Menu]{ Reopen(Menu); });
        if (Entry->Lines.size()>1)
        {
            Menu.Choice(TEXT("Field line"),[&Menu,&View](int32 D){
                const int32 N=int32(View.Entry()->Lines.size());
                View.Block=(View.Block+N+D)%N;
                Menu.Show(Menu.Page,Menu.Focus);
            },FString::Printf(TEXT("%d / %d"),View.Block+1,int32(Entry->Lines.size())));
        }
        auto Change=[&Menu,&View](auto Action){
            const bool Saved=PrivateNotes::Apply(*Menu.Session,*View.Notes,Action);
            View.Message=Saved ? TEXT("") : TEXT("Couldn’t save. Reopen this page and try again.");
            Menu.Show(Menu.Page);
        };
        auto Mark=[&View,Change](State Value){
            Change([&](Book& Next){return Next.Set(View.Selected.PhotoId,Value);});
        };
        if (Entry->Status==State::Open)
        {
            Menu.Add(TEXT("Add observation"),[&Menu]{ Write(Menu); });
            Menu.Add(Entry->Intention.empty() ? TEXT("Set an intention") : TEXT("Revise intention"),[&Menu]{ Write(Menu,true); });
            if (!Entry->Intention.empty())
                Menu.Add(TEXT("Clear intention"),[&View,Change]{
                    Change([&](Book& Next){return Next.Plan(View.Selected.PhotoId,{});});
                });
            const auto& Facts=View.Notes->Observations();
            if (!Entry->Site.empty())
                Menu.Add(TEXT("Unlink sighting"),[&View,Change]{
                    Change([&](Book& Next){return Next.Relate(View.Selected.PhotoId,{});});
                });
            else if (View.Notes->Cues() && Facts.size()==1)
                Menu.Add(TEXT("Link my sighting"),[&View,Change,Site=Facts.front().Site]{
                    Change([&](Book& Next){return Next.Relate(View.Selected.PhotoId,Site);});
                });
            Menu.Add(TEXT("Set aside"),[Mark]{ Mark(State::Dismissed); });
            Menu.Add(TEXT("Mark answered"),[Mark]{ Mark(State::Complete); });
        }
        else Menu.Add(TEXT("Revisit"),[Mark]{ Mark(State::Open); });
        if (!Entry->CompareId.empty())
        {
            Menu.Add(TEXT("Compare prints"),[&Menu]{ Reopen(Menu,true); });
            Menu.Add(TEXT("Unpair prints"),[&View,Change]{
                Change([&](Book& Next){return Next.Pair(View.Selected.PhotoId,{});});
            });
        }
        else if (View.Notes->Pages().size()>1)
            Menu.Add(TEXT("Pair with another print"),[&Menu,&View]{
                View.Picking=true;
                View.PairOffset=0;
                View.Message=TEXT("Choose a second print to keep beside this one. Each keeps its own notes.");
                Menu.Show(Menu.Page);
            });
        Menu.Add(TEXT("Return to the field"),[&Menu]{ Menu.Session->HUD->CloseFieldMenu(); });
    }
    Menu.Add(TEXT("Back"),[&Menu]{ Back(Menu); });
}
}
