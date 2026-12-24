#include "WayfinderMenu.h"
#include "../CompassNative/IslandCreation.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Text/SMultiLineEditableText.h"
#include "Misc/DateTime.h"

void SWayfinderMenu::OpenIslandCreation()
{
    IslandDraft=CompassNative::FIslandCreation::Open(Session->PC.Get());
    CreationMessage.Reset();CreationStep=CreationSeedStep=0;
    Show(EFieldPage::Creation);
}
void SWayfinderMenu::LeaveIslandCreation()
{
    IslandDraft.Reset();CreationMessage.Reset();CreationSeed.Reset();
    Show(EFieldPage::Home,HomeRow);
}
void SWayfinderMenu::IslandCreationPage()
{
    Title=TEXT("Draw a new island");
    if(!IslandDraft){
        Detail=TEXT("The actual solo Genesis owner is unavailable. Stand clear, finish travel, and save construction before reopening. Shared/province/showcase visits cannot create or modify a journey here.");
        Add(TEXT("Back"),[this]{LeaveIslandCreation();});return;
    }
    const auto R=IslandDraft->Draft().Recipe;
    Detail=IslandDraft->Summary();if(!CreationMessage.IsEmpty())Detail+=TEXT("\n")+CreationMessage;
    Add(TEXT("Begin standard journey"),[this]{
        IslandDraft.Reset();CompassOwnerPage=false;CompassPanel.Reset();Show(EFieldPage::Home,HomeRow);RunVisit(EWayfinderVisit::New);
    },TEXT("Existing route"));
    Rows.Last().Hint=TEXT("Exit this draft and use the unchanged native random arrival route.");
    const auto PresetAt=[&](){for(int32 I=0;I<3;++I)if(CompassNative::IslandCreation::Preset(I,R)==R)return I;return -1;}();
    const TArray<FString> PresetNames={TEXT("Small & gentle"),TEXT("Classic"),TEXT("Broad & rugged")};
    Choice(TEXT("Landscape preset"),[this,PresetAt](int32 D){
        const int32 Next=PresetAt<0?(D<0?2:0):(PresetAt+D+3)%3;
        IslandDraft->SetPreset(Next,CreationMessage);Show(Page,Focus);
    },PresetAt<0?TEXT("Custom"):PresetNames[PresetAt]);
    Add(TEXT("Island seed"),[this]{CreationSeed=FString::Printf(TEXT("%d"),IslandDraft->Draft().Recipe.Seed);CreationMessage.Reset();Show(EFieldPage::CreationSeed);},
        FString::Printf(TEXT("%d"),R.Seed));
    Add(TEXT("Draw a random seed"),[this]{IslandDraft->RandomSeed(CreationMessage);Show(Page,Focus);});
    Choice(TEXT("Adjustment step"),[this](int32){CreationStep=1-CreationStep;Show(Page,Focus);},CreationStep?TEXT("Fine / 1 m"):TEXT("Coarse"));
    Choice(TEXT("Island radius"),[this](int32 D){auto Next=IslandDraft->Draft().Recipe;Next.RadiusM=FMath::Clamp(Next.RadiusM+D*(CreationStep?1.:64.),256.,1024.);
        IslandDraft->Edit(Next,IslandDraft->Draft().CustomSeed,CreationMessage);Show(Page,Focus);},FString::Printf(TEXT("%.0f m"),R.RadiusM));
    Rows.Last().Hint=TEXT("Only new island geography changes. No edits to the current terrain.");
    Choice(TEXT("Island relief"),[this](int32 D){auto Next=IslandDraft->Draft().Recipe;Next.ReliefM=FMath::Clamp(Next.ReliefM+D*(CreationStep?1.:10.),10.,150.);
        IslandDraft->Edit(Next,IslandDraft->Draft().CustomSeed,CreationMessage);Show(Page,Focus);},FString::Printf(TEXT("%.0f m"),R.ReliefM));
    const bool CanPreview=IslandDraft->Current()&&!IslandDraft->Busy();
    if(CanPreview)Add(TEXT("Generate terrain preview"),[this]{
        const auto Draft=IslandDraft;const auto Weak=SharedThis(this).ToWeakPtr();
        const TWeakPtr<CompassNative::FIslandCreation> WeakDraft=Draft;
        CreationMessage=TEXT("Sampling the isolated Genesis recipe. No world or save touched.");
        Draft->Preview([Weak,WeakDraft](FString Message){
            if(auto Self=Weak.Pin();Self&&Self->IslandDraft==WeakDraft.Pin()&&Self->Page==EFieldPage::Creation){Self->CreationMessage=MoveTemp(Message);Self->Show(Self->Page,Self->Focus);}
        });
        Show(Page,Focus);
    },IslandDraft->HasPreview()?TEXT("Refresh"):TEXT("Review first"));
    else Add(TEXT("Generate terrain preview"),nullptr,IslandDraft->Busy()?TEXT("Sampling..."):TEXT("Owner changed"));
    if(IslandDraft->HasPreview())Add(TEXT("Create reviewed arrival"),[this]{ConfirmIslandCreation();},TEXT("New save"));
    else Add(TEXT("Create reviewed arrival"),nullptr,TEXT("Preview required"));
    Add(TEXT("Back"),[this]{LeaveIslandCreation();});
}
void SWayfinderMenu::IslandSeedPage()
{
    Title=TEXT("Choose the seed");
    Detail=TEXT("Enter any signed 32-bit seed (-2147483648 to 2147483647). Equal recipes reproduce geography. Type the seed or use the controller increment, including negative numbers. Nothing is generated until you request a preview.");
    if(!CreationMessage.IsEmpty())Detail+=TEXT("\n")+CreationMessage;
    Add(TEXT("Type seed"),[this]{if(Editor.IsValid())FSlateApplication::Get().SetKeyboardFocus(Editor.ToSharedRef(),EFocusCause::SetDirectly);});
    Add(TEXT("Use this seed"),[this]{
        if(!IslandDraft)return;const auto Parsed=CompassNative::IslandCreation::ParseSeed(TCHAR_TO_UTF8(*CreationSeed));
        if(!Parsed){CreationMessage=TEXT("Invalid signed seed. No draft was changed.");Show(Page,Focus);return;}
        auto R=IslandDraft->Draft().Recipe;R.Seed=*Parsed;
        if(IslandDraft->Edit(R,true,CreationMessage)){CreationMessage.Reset();Show(EFieldPage::Creation,2);}else Show(Page,Focus);
    });
    const int64 Step[]={1,10,100,1000,10000,100000,1000000,10000000,100000000,1000000000};
    Choice(TEXT("Controller increment"),[this](int32 D){CreationSeedStep=(CreationSeedStep+D+10)%10;Show(Page,Focus);},LexToString(Step[CreationSeedStep]));
    const int64 Amount=Step[CreationSeedStep];
    Choice(TEXT("Adjust seed"),[this,Amount](int32 D){
        const auto Current=CompassNative::IslandCreation::ParseSeed(TCHAR_TO_UTF8(*CreationSeed));const int64 Value=Current?*Current:0;
        CreationSeed=LexToString(FMath::Clamp(Value+D*Amount,int64(MIN_int32),int64(MAX_int32)));Show(Page,Focus);
    },CreationSeed);
    Add(TEXT("Clear seed"),[this]{CreationSeed=TEXT("0");Show(Page,Focus);});
    Add(TEXT("Cancel"),[this]{CreationMessage.Reset();Show(EFieldPage::Creation,2);});
}
void SWayfinderMenu::ConfirmIslandCreation()
{
    if(!IslandDraft||!IslandDraft->HasPreview())return;
    const auto ReviewedDraft=IslandDraft;
    Ask(TEXT("Create exactly the reviewed new island and save its unique arrival? This ends the current visit only after saving. Your earlier waymarks are not overwritten. Physics and shared rules stay unchanged."),TEXT("Create new island"),[this,ReviewedDraft]{
        if(IslandDraft!=ReviewedDraft||!ReviewedDraft->HasPreview())return;
        Show(EFieldPage::Working);
        const auto Weak=SharedThis(this).ToWeakPtr();
        RequestTimer=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak,ReviewedDraft](float){
            const auto Menu=Weak.Pin();if(!Menu)return false;
            Menu->RequestTimer.Reset();
            if(Menu->Page!=EFieldPage::Working||Menu->IslandDraft!=ReviewedDraft||!Menu->Session->HUD.IsValid()||!Menu->Session->HUD->IsFieldMenuOpen())return false;
            FString Note;bool Entered=false;const bool Saved=ReviewedDraft->Create(Note,Entered);
            if(Saved){Menu->IslandDraft.Reset();Menu->CompassOwnerPage=false;Menu->CompassPanel.Reset();if(Entered)Menu->Offset=0;Menu->Result(Note);}
            else{Menu->CreationMessage=MoveTemp(Note);Menu->Show(EFieldPage::Creation);}
            return false;
        }),.05f);
    });
}
