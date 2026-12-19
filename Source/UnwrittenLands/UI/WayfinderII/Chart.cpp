#include "../WayfinderMenu.h"

#if __has_include("../../Exploration/JourneyMap.h")
#include "SurveyChart.h"
#include "Framework/Application/SlateApplication.h"
#endif

void SWayfinderMenu::OfferChart()
{
#if __has_include("../../Exploration/JourneyMap.h")
    auto Access=Journey::FMapAccess::Open(Session->PC.Get());
    if (Access.Live(Session->PC.Get()).State==Journey::EMapState::Unavailable) return;
    Add(TEXT("Survey map"),[this,Access]{
        if (Access.Live(Session->PC.Get()).State==Journey::EMapState::Unavailable) return;
        CancelRead();
        ++Generation;
        auto Back=TFunction<void()>([Weak=SharedThis(this).ToWeakPtr()]{
            if (auto Menu=Weak.Pin())
            {
                Menu->ChartOpen=false;
                Menu->Show(EFieldPage::Journal,Menu->JournalRow);
                Menu->FocusMenu();
            }
        });
        auto Chart=SNew(WayfinderII::SSurveyChart,Session.ToSharedRef(),Access,MoveTemp(Back));
        ChartOpen=true;
        ChildSlot.Padding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)[ Chart ];
        FSlateApplication::Get().SetKeyboardFocus(Chart);
    });
    Rows.Last().Hint=TEXT("Follow your measured route and select a surveyed place. Unknown areas stay blank.");
#endif
}

#if __has_include("../../Exploration/JourneyMap.h")
#include "ContactSheet.h"
#include "SurveyPrint.h"

namespace WayfinderII
{
void SSurveyChart::ShowRecord(const FString& Title,const FString& Text,TSharedPtr<SWidget> Picture)
{
    if (Page.Index<0 || !Record || !Session->Preferences.IsValid() || !Session->HUD.IsValid()) return;
    const FFieldInk Ink(*Session);
    auto Caption=[&](const FString& S,float Pt,FLinearColor Color){
        return SNew(STextBlock).Text(FText::FromString(S)).ColorAndOpacity(Color)
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(Pt*Ink.Scale)))
            .AutoWrapText(true).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
    };
    Scroll.Reset();
    TSharedRef<SWidget> Body=Picture ? Picture.ToSharedRef() : SNullWidget::NullWidget;
    if (!Picture)
    {
        Body=SAssignNew(Scroll,SScrollBox).AllowOverscroll(EAllowOverscroll::No)
            .ScrollBarRightClickDragAllowed(false)
            +SScrollBox::Slot()[Caption(Text,16,Ink.Ivory)];
    }
    Reader->SetContent(
        SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Ink.Sea).Padding(18)
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[Caption(Title,13,Ink.Brass)]
            +SVerticalBox::Slot().FillHeight(1)[Body]
            +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)
            [Caption(Picture ? Text : FString(),12,Ink.Mist)]
        ]);
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SSurveyChart::Turn(int Step)
{
    const auto Chosen=Current.Selected;
    if (!Sync() || !Sheet.Places.IsValidIndex(SelectedPlace) || Chosen!=Current.Selected ||
        (Step && Page.Index<0)) return;
    if (!Record) Record=Access.Detail(Session->PC.Get());
    if (!Record || Record->Place.Id!=Chosen) return;
    const int Notes=Record->Notes.Num(),Photos=Record->Photos.Num();
    if (Step && !Notes && !Photos) return;
    if (Stop) Stop->store(true);
    Stop.Reset();
    Lens.Reset();
    if (Page.Index<0) SavedCentre=Centre;
    Page.Turn(Step,Notes,Photos);
    Centre=Plane(Record->Place.At);
    const int N=Page.Note(Notes),P=Page.Photo(Notes,Photos);
    if (Record->Notes.IsValidIndex(N))
    {
        const auto& Note=Record->Notes[N];
        ShowRecord((Note.RememberedVisit ? FString(TEXT("Together   ")) : FString(TEXT("Field note   ")))+
            FDateTime(Note.Utc).ToString(TEXT("%d %b %Y   %H:%M UTC")),Note.Text);
    }
    else if (Record->Photos.IsValidIndex(P))
    {
        ShowRecord(TEXT("Photograph"),TEXT("Opening the original..."));
        RequestPrint(P);
    }
    else
    {
        Centre=Plane(Record->LastVisit);
        const FString When=FDateTime(Record->VisitedUtc).ToString(TEXT("%d %b %Y   %H:%M UTC"));
        ShowRecord(TEXT("Last visit   ")+When,
            Record->Place.Title+TEXT("\n\n")+(Notes && Photos ? TEXT("Turn right for notes or left for photographs.") :
            Notes ? TEXT("Turn right for field notes.") : Photos ? TEXT("Turn left for photographs.") :
            TEXT("No notes or photographs here yet.")));
    }
}

void SSurveyChart::RequestPrint(int Index)
{
    if (!Session->Preferences.IsValid() || !Session->Preferences->GetLocalPlayer()) { Clear(); return; }
    Stop=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    const auto Weak=SharedThis(this).ToWeakPtr();
    const auto Busy=Session->Decoding;
    const FString Folder=Session->Preferences->Directory(),Collection=FPaths::ScreenShotDir();
    const auto Expiry=FPlatformTime::Seconds()+15.;
    RegisterActiveTimer(.05f,FWidgetActiveTimerDelegate::CreateLambda(
        [Weak,Busy,Folder,Collection,Expiry,Cancel=Stop,Link=Record->Photos[Index],Index,
        Requested=Page.Index,Revision=Current.Revision,Place=Current.Selected,Started=false](double,float) mutable {
        auto Self=Weak.Pin();
        if (!Self || Cancel->load() || Self->Stop!=Cancel) return EActiveTimerReturnType::Stop;
        if (FPlatformTime::Seconds()>=Expiry)
        {
            Cancel->store(true);
            Self->ShowRecord(TEXT("Photograph"),TEXT("Opening took too long. Turn the page to try again."));
            return EActiveTimerReturnType::Stop;
        }
        if (Started || Busy->load()) return EActiveTimerReturnType::Continue;
        if (!Self->Sync() || Cancel->load() || Self->Page.Index!=Requested ||
            Self->Current.Selected!=Place || Self->Current.Revision!=Revision) return EActiveTimerReturnType::Stop;
        auto* Before=Self->Session->Preferences.Get();
        if (!Before || !Before->GetLocalPlayer() || Before->Directory()!=Folder || FPaths::ScreenShotDir()!=Collection)
        { Self->Clear(); return EActiveTimerReturnType::Stop; }
        if (Busy->exchange(true)) return EActiveTimerReturnType::Continue;
        Started=true;
        Async(EAsyncExecution::ThreadPool,[Weak,Busy,Folder,Collection,Expiry,Cancel,Link,Index,Requested,Revision,Place]{
            auto Result=ReadSurveyPrint(Folder,Collection,Link.Leaf,Link.PhotoId,*Cancel);
            if (Cancel->load()) { Busy->store(false); return; }
            AsyncTask(ENamedThreads::GameThread,[Weak,Busy,Folder,Collection,Expiry,Cancel,Link,Index,
                Requested,Revision,Place,Result=MoveTemp(Result)]{
                Busy->store(false);
                auto Target=Weak.Pin();
                if (!Target || Cancel->load() || Target->Stop!=Cancel || !Target->Sync() ||
                    !Target->Record || !Target->Record->Photos.IsValidIndex(Index)) return;
                const auto& Expected=Target->Record->Photos[Index];
                auto* Prefs=Target->Session->Preferences.Get();
                if (!Prefs || !Prefs->GetLocalPlayer() || Prefs->Directory()!=Folder ||
                    FPaths::ScreenShotDir()!=Collection || !Expected.Leaf.Equals(Link.Leaf,ESearchCase::CaseSensitive) ||
                    !Target->Page.Matches(Requested,Revision,Target->Current.Revision,Place,Target->Current.Selected,
                        Link.PhotoId,Expected.PhotoId,Target->Loaded,Cancel->load()))
                { Target->Clear(); return; }
                Target->Stop.Reset();
                if (FPlatformTime::Seconds()>=Expiry)
                { Target->ShowRecord(TEXT("Photograph"),TEXT("Opening took too long. Turn the page to try again.")); return; }
                const auto View=Target->Access.Photo(Target->Session->PC.Get(),Place,Link.PhotoId,Link.Leaf,
                    Result.Hash ? &Result.Hash.GetValue() : nullptr,Result.Lens ? &Result.Lens.GetValue() : nullptr);
                using Photo=Journey::EMapPhoto;
                const bool Located=View.State==Photo::Located && View.Lens.IsSet();
                if ((Located || View.State==Photo::Unmapped) && Result.Preview && Result.Lens &&
                    IFileManager::Get().GetTimeStamp(*(Collection/Link.Leaf))==Result.Modified)
                {
                    if (auto Image=ContactImage(*Result.Preview))
                    {
                        if (Located)
                        {
                            Target->Lens=View.Lens;
                            Target->Bearing=View.Bearing;
                            Target->Centre=Plane(*View.Lens);
                        }
                        Target->ShowRecord(TEXT("Photograph   ")+Result.Lens->Utc.ToString(TEXT("%d %b %Y")),Located ?
                            FString::Printf(TEXT("Lens bearing   %03d degrees"),FMath::RoundToInt(View.Bearing)%360) :
                            FString(TEXT("Lens outside the survey")),Image);
                        return;
                    }
                }
                Target->ShowRecord(TEXT("Photograph"),View.State==Photo::Missing ?
                    TEXT("Original unavailable.") : TEXT("This photograph could not be verified."));
            });
        });
        return EActiveTimerReturnType::Continue;
    }));
}
}
#endif
