#include "CompassManual.h"
#include "WayfinderMenu.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// The normal book remains the only viewport/input/pause owner. Compass is
// another native page in it, not a competing fullscreen viewport or save.
void SWayfinderMenu::OpenCompassManual(FString InitialCategory)
{
    if(!Session||!Session->HUD.IsValid()||!Session->PC.IsValid()||!Session->Preferences.IsValid())return;
    if(CompassOpen)return;
    if(FParse::Param(FCommandLine::Get(),TEXT("LegacySettings"))){Show(EFieldPage::Settings);return;}
    CompassParent=Page;CompassParentRow=Focus;
    auto Services=CreateCompassManualServices(Session.ToSharedRef(),Page==EFieldPage::Developer&&InitialCategory==TEXT("Developer"));
    if(!Services->Registry||!Services->Registry->Ready()){Show(EFieldPage::Settings);return;}
    const auto Weak=SharedThis(this).ToWeakPtr();
    Services->Close=[Weak]{if(const auto Self=Weak.Pin())Self->LeaveCompassManual();};
    Services->OpenOwnerPage=[Weak](const FString& Owner){
        const auto Self=Weak.Pin();if(!Self||!Self->CompassOpen||!Self->Session->PC.IsValid())return;
        Self->CompassOpen=false;
        if(Owner==TEXT("Island creation")){
            Self->CompassOwnerPage=true;Self->OpenIslandCreation();return;
        }
        if(Owner==TEXT("World Creation")){
            Self->CompassOwnerPage=false;Self->Show(EFieldPage::Home);
            const FString Label=TEXT("Survey a world");
            const int32 I=Self->Rows.IndexOfByPredicate([&](const FFieldRow& R){return R.Label==Label&&!!R.Execute;});
            Self->CompassOwnerPage=true;
            if(I!=INDEX_NONE){Self->Choose(I);if(Owner!=TEXT("World Creation")||Self->ChartOpen)return;}
            Self->ResumeCompassManual();return;
        }
        Self->CompassOwnerPage=true;
#if !UE_BUILD_SHIPPING
        if(Owner==TEXT("Field performance")&&Self->Session->OffersPerformance()){
            Self->PerformanceReport=false;Self->Show(EFieldPage::Performance);return;
        }
#endif
        Self->Draft=Self->Session->Preferences->Options;Self->SaveError.Reset();
        Self->Show(EFieldPage::Settings);
        if(Owner==TEXT("Settings"))return;
        const FString Label=Owner==TEXT("Controls")?TEXT("Keybinds"):Owner==TEXT("Flight")?TEXT("Glider"):Owner;
        const int32 I=Self->Rows.IndexOfByPredicate([&](const FFieldRow& R){return R.Label==Label&&!!R.Execute;});
        if(I!=INDEX_NONE)Self->Choose(I);
    };
    CompassOpen=true;CompassOwnerPage=false;
    SAssignNew(CompassPanel,SCompassManual,Services, *Session,MoveTemp(InitialCategory));
    ChildSlot.Padding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)[CompassPanel.ToSharedRef()];
    FSlateApplication::Get().SetKeyboardFocus(CompassPanel.ToSharedRef(),EFocusCause::SetDirectly);
}
void SWayfinderMenu::ResumeCompassManual()
{
    if(!CompassOwnerPage||!CompassPanel){CompassOwnerPage=false;Show(EFieldPage::Home,HomeRow);return;}
    CompassOwnerPage=false;CompassOpen=true;
    CompassPanel->ResumeFromOwner();
    ChildSlot.Padding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)[CompassPanel.ToSharedRef()];
    FSlateApplication::Get().SetKeyboardFocus(CompassPanel.ToSharedRef(),EFocusCause::SetDirectly);
}
void SWayfinderMenu::LeaveCompassManual()
{
    if(!CompassOpen)return;
    const auto KeepAlive=SharedThis(this);
    CompassOpen=CompassOwnerPage=false;
    CompassPanel.Reset();
    Show(CompassParent,CompassParentRow);FocusMenu();
}
void SCompassManual::ResumeFromOwner()
{
    EndCompare();RefreshVisible(true);SetStatus(TEXT("Returned from the native owner · effective values reread."));
}
