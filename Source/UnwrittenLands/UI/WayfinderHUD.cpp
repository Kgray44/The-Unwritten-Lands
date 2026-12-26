#include "WayfinderHUD.h"
#include "../LanternHollow.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "WayfinderMenu.h"
#if UE_BUILD_DEVELOPMENT
#include "../Integration/MaterialPractice.h"
#include "../Quartermaster/QuartermasterPracticeBank.h"
#include "../Artisan/ArtisanBasketPreview.h"
#endif
#include "WayfinderII/GestureWheel.h"
#include "WayfinderII/FieldDevice.h"
#include "../Engineering/FieldDevices.h"
#include "UnrealClient.h"
#include "../Homestead/Homestead.h"
#include "../Equipment/FieldAccess.h"
#include "../Character/ExplorerExpression.h"
#include "WayfinderLens.h"
#include "../Equipment/FieldCamera.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerInput.h"
#include "TimerManager.h"

#if UE_BUILD_DEVELOPMENT
bool RunMaterialPracticePackageProbe();
void StartKestrelPackageProbe(AHorizonController* PC,AWayfinderHUD* HUD);
void StartQuartermasterPackageProbe(AHorizonController* PC,AWayfinderHUD* HUD);
void StartArtisanBasketPackageProbe(AHorizonController* PC,AWayfinderHUD* HUD);
#endif

AWayfinderMode::AWayfinderMode()
{
    HUDClass = AWayfinderHUD::StaticClass();
}

namespace
{
const TArray<FKey>& FieldDeviceKeys()
{
    static const TArray<FKey> Keys={EKeys::E,EKeys::Eight,EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down,
        EKeys::Nine,EKeys::U,EKeys::Slash};
    return Keys;
}
}

void AWayfinderHUD::EnterConstruction()
{
    if (!Menu || !Session || Session->FrontDoor || !Session->PC.IsValid()) return;
    auto* PC=Session->PC.Get();
    if (!PC->HasAuthority() || PC->GetNetMode()!=NM_Standalone || PC->GrappleInHand()) return;
    const TWeakObjectPtr<APawn> Body=PC->GetPawn();
    const TWeakObjectPtr<AIsland> Land=Session->Island();
    if (!Land.IsValid()) return;
    const FGuid OriginId=Land->WorldId;
    CancelDevice();
    CloseFieldMenu();
    // GameOnly queues Slate focus and capture. A timer created before the
    // world's timer pass can expire before Slate applies them this frame.
    const uint64 Released=GFrameCounter;
    const auto Controller=Session->PC;
    auto Open=FTimerDelegate::CreateWeakLambda(this,[this,Body,Controller,Land,OriginId]{
        if (!Body.IsValid() || !Controller.IsValid() || !Session || Session->PC!=Controller ||
            !Land.IsValid() || Land.Get()!=Session->Island() || Land->WorldId!=OriginId ||
            Menu || Workshop || Wheel || DeviceActive() || Session->FrontDoor ||
            Controller->GetHUD()!=this || Controller->GetNetMode()!=NM_Standalone ||
            !Controller->HasAuthority() || Body.Get()!=Controller->GetPawn() ||
            FFieldAccess::Read(*Controller.Get()).BlocksNewInteraction()) return;
        OpenConstruction();
        if (!ConstructionActive()) Notify(TEXT("Could not open Build. Check game focus and footing."));
    });
    ConstructionTimer=GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this,Released,Open]{
        if (Released==GFrameCounter) ConstructionTimer=GetWorldTimerManager().SetTimerForNextTick(Open);
        else Open.ExecuteIfBound();
    }));
}

void AWayfinderHUD::PutAwayCutter()
{
    if (auto* OwnerPC=CutterOwner.Get()) FFieldDevices::StowCutter(*OwnerPC);
    CutterOwner.Reset();
}

void AWayfinderHUD::DispatchDevices()
{
    const auto Mouse=CableMouse.Read();
    const uint8 CoreEdges=ConductorPressed;
    ConductorPressed=0;
    const bool Held=DeviceAdjusting();
    // The tool can be held before its first offer is painted. Retire that
    // binding too if the view, input owner or physical hand is lost.
    const bool Armed=CutterOwner.IsValid() || CutterActive();
    if (Armed && (!DeviceReady() || !CutterOwner.IsValid() || CutterOwner.Get()!=Session->PC.Get() ||
        !FFieldDevices::CutterHeld(*CutterOwner.Get())))
    { CancelDevice(); return; }
    if (Mouse.Conflict) {CancelDevice();return;}
    if (!Session || !Session->PC.IsValid() || Menu || Workshop || Wheel || Session->FrontDoor)
    {
        if (Held || Mouse.Start) CancelDevice();
        return;
    }
    auto& PC=*Session->PC.Get();
    using Action=WayfinderII::EDeviceInput;
    const auto& Keys=FieldDeviceKeys();
    if (PC.WasInputKeyJustPressed(Keys[int32(Action::Cancel)])) { CancelConstruction(); CancelDevice(); return; }
    int32 Press=Mouse.Start ? int32(Action::Use) : INDEX_NONE;
    if (Mouse.Start) GroundEntry.Reset();
    for (int32 I=0;I<int32(Action::Cancel);++I)
    {
        const bool Selected=(I==int32(Action::Previous) && (CoreEdges&1)) ||
            (I==int32(Action::Next) && (CoreEdges&2));
        if (!Selected && !PC.WasInputKeyJustPressed(Keys[I])) continue;
        GroundEntry.Reset();
        if (Press!=INDEX_NONE) {if (Held || Mouse.Start || Armed || InspectingCable()) CancelDevice();return;}
        Press=I;
    }
    const bool Reading=InspectingCable();
    if (Armed || Reading)
    {
        // Require fresh edges. Holding Enter through Delete cannot approve
        // a later quote. A second command in the same pass cancels it.
        constexpr Action Extra[]={Action::DeleteSection,Action::ConfirmDelete,Action::KeepSection};
        const FKey Controls[]={EKeys::Delete,EKeys::Enter,EKeys::BackSpace};
        for (int32 I=0;I<UE_ARRAY_COUNT(Extra);++I)
        {
            if (!PC.WasInputKeyJustPressed(Controls[I])) continue;
            if (Press!=INDEX_NONE || Mouse.Down || Mouse.End)
            { CancelDevice(); return; }
            Press=int32(Extra[I]);
        }
    }
    if (Press==INDEX_NONE && !Held) return;
    if (PC.WasInputKeyJustPressed(EKeys::G) || PC.WasInputKeyJustPressed(EKeys::Gamepad_Special_Left) ||
        PC.WasInputKeyJustPressed(EKeys::F10) || PC.WasInputKeyJustPressed(EKeys::Escape) ||
        PC.WasInputKeyJustPressed(EKeys::Six) || PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick) ||
        FFieldAccess::Read(PC).BlocksNewInteraction())
    {
        if (Held || Mouse.Start || Armed || Reading) CancelDevice();
        return;
    }
    const auto* Pawn=PC.GetCharacter();
    const auto* Pose=Pawn ? Pawn->FindComponentByClass<UExplorerExpression>() : nullptr;
    if (!Pose || Pose->Expression.Gesture!=EExplorerGesture::Idle) { CancelDevice(); return; }
    const FKey& Use=Keys[int32(Action::Use)];
    const bool SamePress=LastDeviceUse.IsSet() && LastDeviceUse.GetValue()==GFrameCounter;
    auto Follow=[&](bool First)
    {
        const bool Down=DragByMouse ? Mouse.Down : PC.IsInputKeyDown(Use);
        const bool Up=DragByMouse ? Mouse.End : PC.WasInputKeyJustReleased(Use);
        if (!DeviceReady() || Down==Up) CancelDevice();
        else if (Up || !First) AdjustDevice(Up);
    };
    if (Held)
    {
        if (Press!=INDEX_NONE && !(Press==int32(Action::Use) && SamePress && !DragByMouse && !Mouse.Start))
            CancelDevice();
        else Follow(SamePress);
        return;
    }
    if (Mouse.Start && (ConstructionActive() || PC.IsInputKeyDown(Use) || PC.WasInputKeyJustReleased(Use)))
    { CancelDevice(); return; }
    if (ConstructionActive())
    {
        // Place, cancel, rotate left/right, align, move, remove.
        constexpr int32 Command[]={0,-1,4,6,2,3,5,-1};
        static_assert(UE_ARRAY_COUNT(Command)==int32(Action::Cancel));
        if (Press>=0 && Press<int32(UE_ARRAY_COUNT(Command)) && Command[Press]>=0) ConstructionInput(Command[Press]);
        return;
    }
    if (!DeviceReady()) { CancelDevice(); return; }
    if (Reading && Press>int32(Action::Cancel))
    {
        if (!FScreenshotRequest::IsScreenshotRequested()) CutterInput(Action(Press));
        return;
    }
    if (Armed)
    {
        if (Press==int32(Action::Start)) { CancelDevice(); return; }
        if (!CutterActive() || FScreenshotRequest::IsScreenshotRequested()) return;
        if (Press>int32(Action::Cancel)) { CutterInput(Action(Press)); return; }
        if (Press!=int32(Action::Use) && Press!=int32(Action::Previous) &&
            Press!=int32(Action::Next)) return;
    }
    else if (Press==int32(Action::Start) &&
        (PC.IsInputKeyDown(EKeys::LeftShift) || PC.IsInputKeyDown(EKeys::RightShift)))
    {
        if (!DeviceActive() && !PC.GrappleInHand() && !FScreenshotRequest::IsScreenshotRequested() &&
            FFieldDevices::EquipCutter(PC)) CutterOwner=&PC;
        return;
    }
    if (Press!=int32(Action::Use)) {DeviceInput(Action(Press));return;}
    if (SamePress) return;
    LastDeviceUse=GFrameCounter;
    const bool Consumed=DeviceInput(Action::Use);
    if (Consumed && DeviceAdjusting())
    {
        DragByMouse=Mouse.Start;
        Follow(true);
    }
    else if (!Armed && !Mouse.Start && !Consumed && !DeviceActive()) UseFieldTarget();
}

void AWayfinderHUD::BeginPlay()
{
    Super::BeginPlay();
    auto* OwnerPC = Cast<AHorizonController>(GetOwningPlayerController());
    if (!OwnerPC || !OwnerPC->IsLocalController() || !OwnerPC->GetLocalPlayer()) return;
    Player = OwnerPC->GetLocalPlayer();
    Viewport = Player->ViewportClient;
    Session = MakeShared<FWayfinderSession>();
    if (GetNetMode()==NM_Standalone) Session->WorldProvider=&WayfinderII::NewProvinceSurvey;
    Session->HUD = this;
    Session->PC = OwnerPC;
    Session->Preferences = Player->GetSubsystem<UWayfinderPreferences>();
    if (!Session->Preferences.IsValid()) { Session.Reset(); return; }
    FieldVideo::Start();
    Session->Preferences->ReadProfile();
    Session->LoadGestureInput();
#if UE_BUILD_DEVELOPMENT
    if(RunMaterialPracticePackageProbe())return;
    StartKestrelPackageProbe(OwnerPC,this);
    StartQuartermasterPackageProbe(OwnerPC,this);
    StartArtisanBasketPackageProbe(OwnerPC,this);
#endif
    ConfigureDevices(FieldDeviceKeys());
    if (GetNetMode()==NM_Standalone)
        ConfigureConstruction(EKeys::E,{EKeys::E,EKeys::Slash,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Nine,EKeys::Right});
    if (OwnerPC->PlayerCameraManager)
    {
        Session->Lens = Cast<UWayfinderLens>(OwnerPC->PlayerCameraManager->AddNewCameraModifier(UWayfinderLens::StaticClass()));
        if (Session->Lens.IsValid()) Session->Lens->Profile = Session->Preferences;
    }

    OwnerPC->GetOnNewPawnNotifier().AddUObject(this, &AWayfinderHUD::PossessionChanged);
    WatchPrints();
    StartStudioArrivalCurtain();
#if WITH_EDITOR
    StartReview();
    StartWheelReview();
#elif UE_BUILD_DEVELOPMENT
    StartStudioReview();
#endif
    EnableInput(OwnerPC);
    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &AWayfinderHUD::OpenFieldMenu);
        if (AHorizonController::Bindings().ContainsByPredicate([](const FExplorerKey& Key){ return Key.Original==EKeys::G; }))
            InputComponent->BindKey(EKeys::G, IE_Pressed, this, &AWayfinderHUD::OpenFieldActions);
        InputComponent->BindKey(EKeys::Gamepad_Special_Left, IE_Pressed, this, &AWayfinderHUD::PadActions);
        InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &AWayfinderHUD::OpenFieldMenu);
        if (GetWorld()->WorldType == EWorldType::Game)
            InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AWayfinderHUD::OpenFieldMenu);
    }
    if (GetNetMode() == NM_Standalone && !FParse::Param(FCommandLine::Get(), TEXT("FiveFaces"))
        && (!FParse::Param(FCommandLine::Get(), TEXT("unattended")) ||
            FParse::Param(FCommandLine::Get(), TEXT("WayfinderReview")) ||
            FParse::Param(FCommandLine::Get(), TEXT("CoveMenuReview")))
        && !FParse::Param(FCommandLine::Get(), TEXT("WayfinderSkipFront")))
        GetWorldTimerManager().SetTimer(ArrivalTimer, this, &AWayfinderHUD::TryFrontDoor, .15f, true);
}

void AWayfinderHUD::TryFrontDoor()
{
    if(WildwoodStudio::Visiting(GetWorld()))
    {
        GetWorldTimerManager().ClearTimer(ArrivalTimer);
        if(Session&&!Session->IsReady())OpenFieldMenu();
        return;
    }
    if (LanternHollow::Visiting(GetWorld()) || (Session && Session->Island() && Session->Island()->FirstValley))
    {
        GetWorldTimerManager().ClearTimer(ArrivalTimer);
        return;
    }
    if (!Session || !Session->IsReady()) return;
    GetWorldTimerManager().ClearTimer(ArrivalTimer);
    Session->FrontDoor = true;
    OpenFieldMenu();
    if (Menu && Session->Lens.IsValid() && !FParse::Param(FCommandLine::Get(), TEXT("WayfinderProfile")))
        Session->Lens->OpeningIsland = Session->Island();
}

#if UE_BUILD_DEVELOPMENT
bool AWayfinderHUD::ProbeResumeDeliveryReceipt(bool Oldest)
{
    if(!Session||!Session->Solo()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke")))return false;
    if(!Menu)OpenFieldMenu();if(!Menu)return false;
    Menu->Show(EFieldPage::Developer);
    const auto FindJournal=[this]{return Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Delivery practice journal")&&bool(R.Change);});};
    int32 I=FindJournal();if(I==INDEX_NONE||!Menu->Rows[I].Value.Contains(TEXT("1/3 | Revision 5")))return false;
    if(Oldest){
        Menu->FocusRow(I);auto Change=Menu->Rows[I].Change;Change(-1);
        I=FindJournal();if(I==INDEX_NONE||!Menu->Rows[I].Value.Contains(TEXT("3/3 | Revision 3")))return false;
    }
    const auto Has=[this](const TCHAR* Label,const TCHAR* Value){
        return Menu->Rows.ContainsByPredicate([Label,Value](const FFieldRow& R){return R.Label==Label&&R.Value.Contains(Value);});
    };
    if(!Has(TEXT("Saved custody"),Oldest?TEXT("Crate: bench | Coil: belt | Fitting: crate"):TEXT("Crate: bench | Coil: rail | Fitting: drawer"))||
       !Has(TEXT("Saved assembly"),TEXT("Rail: installed"))||
       !Has(TEXT("Saved event 3"),TEXT("Build peg rail"))||
       !Has(TEXT("Retained accepted events"),Oldest?TEXT("3 | 0 earlier omitted"):TEXT("5 | 0 earlier omitted")))return false;
    if(!Oldest&&!Has(TEXT("Saved event 5"),TEXT("Stow fitting")))return false;
    const int32 Resume=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Resume saved delivery practice")&&bool(R.Execute);});
    if(Resume==INDEX_NONE)return false;
    Menu->Choose(Resume);return !Menu;
}
bool AWayfinderHUD::ProbeLivingAirWildwood()
{
    FString Mode;if(!Session||!Session->Solo()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke"))||!FParse::Value(FCommandLine::Get(),TEXT("GenesisKestrelProbe="),Mode)||(Mode!=TEXT("AtmosphereCanopy")&&Mode!=TEXT("LivingThermalCues")))return false;
    if(!Menu)OpenFieldMenu();if(!Menu)return false;
    const auto ChooseLabel=[this](const TCHAR* Label){
        if(!Menu)return false;const int32 I=Menu->Rows.IndexOfByPredicate([Label](const FFieldRow& R){return R.Label==Label&&bool(R.Execute);});
        if(I==INDEX_NONE)return false;Menu->Choose(I);return true;
    };
    return ChooseLabel(TEXT("Explore Verdant Valleys"))&&ChooseLabel(TEXT("Wildwood"));
}
bool AWayfinderHUD::ProbeLivingAirWildwoodReturn()
{
    FString Mode;if(!Session||!Session->Solo()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke"))||!FParse::Value(FCommandLine::Get(),TEXT("GenesisKestrelProbe="),Mode)||(Mode!=TEXT("AtmosphereCanopy")&&Mode!=TEXT("LivingThermalCues")))return false;
    // The woodland preparation is asynchronous and belongs to the menu.
    // Closing while it is still preparing cancels its ticket. Wait for the
    // actual journey receipt and use its ordinary Return to the world action.
    if(!Menu||Menu->Page!=EFieldPage::Receipt)return false;
    const int32 I=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Return to the world")&&bool(R.Execute);});
    if(I==INDEX_NONE)return false;Menu->Choose(I);return true;
}
bool AWayfinderHUD::ProbeGliderSettings()
{
    if(!Session||!Session->Solo()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke")))return false;
    if(!Menu)OpenFieldMenu();if(!Menu)return false;
    Menu->Show(EFieldPage::Settings);
    const auto ChooseLabel=[this](const TCHAR* Label){
        const int32 I=Menu->Rows.IndexOfByPredicate([Label](const FFieldRow& R){return R.Label==Label&&bool(R.Execute);});
        if(I==INDEX_NONE)return false;Menu->Choose(I);return true;
    };
    if(!ChooseLabel(TEXT("Glider"))||Menu->Page!=EFieldPage::Glider)return false;
    auto* P=Session->Preferences.Get();if(!P||P->GliderMouseSteering||P->GliderAutoCenter||P->GliderSmoothing!=65)return false;
    if(!ChooseLabel(TEXT("Steering"))||!P->GliderMouseSteering||Menu->Page!=EFieldPage::Glider)return false;
    if(!ChooseLabel(TEXT("Steering"))||P->GliderMouseSteering||!ChooseLabel(TEXT("Auto-centering"))||!P->GliderAutoCenter||!ChooseLabel(TEXT("Auto-centering"))||P->GliderAutoCenter)return false;
    if(P->ShowGliderVario||!ChooseLabel(TEXT("Variometer"))||!P->ShowGliderVario)return false;
    P->ReadProfile();if(!P->ShowGliderVario||!ChooseLabel(TEXT("Variometer"))||P->ShowGliderVario)return false;
    P->ReadProfile();if(P->ShowGliderVario)return false;
    if(P->GliderVarioAudio!=0||!P->SetGliderVarioAudio(40))return false;
    P->ReadProfile();if(P->GliderVarioAudio!=40||!P->SetGliderVarioAudio(0))return false;
    P->ReadProfile();if(P->GliderVarioAudio!=0)return false;
    const auto Adjust=[this](int32 D){
        const int32 I=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Steering smoothing")&&R.Percent&&bool(R.Change);});
        if(I==INDEX_NONE)return false;
        Menu->FocusRow(I);auto Change=Menu->Rows[I].Change;Change(D);return true;
    };
    if(!Adjust(1)||!Adjust(1)||!Adjust(1)||P->GliderSmoothing!=65||!ChooseLabel(TEXT("Apply")))return false;
    P->ReadProfile();if(P->GliderSmoothing!=80||P->GliderAutoCenter||P->GliderMouseSteering)return false;
    if(!ChooseLabel(TEXT("Reset smoothing"))||!ChooseLabel(TEXT("Apply")))return false;
    P->ReadProfile();if(P->GliderSmoothing!=65||!ChooseLabel(TEXT("Back"))||Menu->Page!=EFieldPage::Settings)return false;
    CloseFieldMenu();
    UE_LOG(LogTemp,Display,TEXT("KESTREL_SETTINGS_MENU PASS actual Settings entry, both steering choices, auto-center toggles, real slider 80%% persisted, reset 65%% and Back"));
    return true;
}
bool AWayfinderHUD::ProbeGameplayInventory()
{
    if(!Session||!Session->Solo()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisArtisanBasketProbe"))||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke")))return false;
    if(!Menu)OpenFieldMenu();if(!Menu)return false;Menu->Show(EFieldPage::Home);
    const auto Select=[this](const TCHAR* Label){const int32 I=Menu->Rows.IndexOfByPredicate([Label](const FFieldRow& R){return R.Label==Label&&bool(R.Execute);});if(I==INDEX_NONE)return false;Menu->Choose(I);return true;};
    if(!Select(TEXT("Field inventory"))||Menu->Page!=EFieldPage::FieldInventory||!Select(TEXT("Twig #103")))return false;
    if(!Session->MaterialPracticeState||Session->MaterialPracticeState->Selected!=103)return false;
    if(!Select(TEXT("Pack section"))||!Select(TEXT("Fiber #203"))||!Select(TEXT("Pack page"))||!Select(TEXT("Fiber #209")))return false;
    return Session->FieldFiberSelection.Num()==2;
}
bool AWayfinderHUD::ProbeOpenGameplayCraftingPage()
{
    if(!Menu||Menu->Page!=EFieldPage::FieldInventory)return false;
    const int32 I=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Open crafting")&&bool(R.Execute);});
    if(I==INDEX_NONE)return false;Menu->Choose(I);
    if(!Menu||Menu->Page!=EFieldPage::FieldCrafting)return false;
    // A recipe cannot be run without a physically placed workbench.
    return !Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("Weave selected materials")&&bool(R.Execute);});
}
bool AWayfinderHUD::ProbePlaceGameplayStation()
{
    if(!Menu||Menu->Page!=EFieldPage::FieldCrafting||!Session||!Session->PC.IsValid())return false;
    const int32 I=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Place physical workbench")&&bool(R.Execute);});
    if(I==INDEX_NONE)return false;Menu->Choose(I);
    auto* C=Session->PC->GetCharacter();return C&&AQuartermasterPracticeBank::Find(*C)&&!Menu;
}
bool AWayfinderHUD::ProbeCraftGameplayStation()
{
    if(!Menu||Menu->Page!=EFieldPage::FieldCrafting)return false;
    const int32 I=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Weave selected materials")&&bool(R.Execute);});
    if(I==INDEX_NONE)return false;Menu->Choose(I);
    if(!ProbeVerifyMaterialBasket())return false;
    auto* C=Session->PC->GetCharacter();if(!C)return false;
    for(TActorIterator<AArtisanBasketPreview> It(C->GetWorld());It;++It)
        if(It->ProbeItem()==800&&It->ProbeTwig()==103&&It->ProbeSource()==4003)return true;
    return false;
}
bool AWayfinderHUD::ProbeResetGameplayStation()
{
    if(!Session||!Session->MaterialPracticeState||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisArtisanBasketProbe")))return false;
    CloseFieldMenu();auto* C=Session->PC->GetCharacter();if(!C)return false;
    if(auto* B=AQuartermasterPracticeBank::Find(*C))B->Destroy();
    for(TActorIterator<AArtisanBasketPreview> It(C->GetWorld());It;++It)It->Destroy();
    Session->MaterialPracticeState->Reset();Session->FieldFiberSelection.Reset();return true;
}
bool AWayfinderHUD::ProbeOpenMaterialBrowser()
{
    if(!Session||!Session->Solo()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisArtisanBasketProbe"))||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke")))return false;
    if(!Menu)OpenFieldMenu();
    if(!Menu)return false;
    Menu->Show(EFieldPage::MaterialPractice);
    const int32 Browse=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Browse individual twigs")&&bool(R.Execute);});
    if(Browse==INDEX_NONE)return false;
    Menu->Choose(Browse);
    int32 Count=0;for(const auto& R:Menu->Rows)if(R.Label.StartsWith(TEXT("Twig #"))||R.Label.StartsWith(TEXT("* Twig #")))++Count;
    return Count==8;
}
bool AWayfinderHUD::ProbeSelectAndCraftMaterial()
{
    if(!Menu||!Session||!Session->MaterialPracticeState||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisArtisanBasketProbe")))return false;
    const int32 Row=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label.StartsWith(TEXT("Twig #103 |"))&&bool(R.Execute);});
    if(Row==INDEX_NONE)return false;
    Menu->Choose(Row);auto& S=*Session->MaterialPracticeState;
    if(S.Selected!=103||!S.Inspect()||S.Inspect()->NaturalSource!=4003)return false;
    const auto PickRow=[this](const TCHAR* Label){
        const int32 I=Menu->Rows.IndexOfByPredicate([Label](const FFieldRow& R){return R.Label==Label&&bool(R.Execute);});
        if(I==INDEX_NONE)return false;Menu->Choose(I);return true;
    };
    const auto CanPick=[this](const TCHAR* Label){return Menu->Rows.ContainsByPredicate([Label](const FFieldRow& R){return R.Label==Label&&bool(R.Execute);});};
    if(!PickRow(TEXT("Browse all material history"))||!PickRow(TEXT("History: Twig #100"))||
       CanPick(TEXT("Select this exact twig for weaving"))||!PickRow(TEXT("History: Twig #101"))||
       CanPick(TEXT("Select this exact twig for weaving"))||!PickRow(TEXT("History: Twig #103"))||
       !PickRow(TEXT("Select this exact twig for weaving"))||S.Selected!=103||!S.Inspect()||S.Inspect()->History!=1003)return false;
    if(!PickRow(TEXT("Browse all material history")))return false;
    const auto NextType=[this]{
        const int32 I=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("History material type")&&bool(R.Change);});
        if(I==INDEX_NONE)return false;Menu->FocusRow(I);auto Change=Menu->Rows[I].Change;Change(1);return true;
    };
    if(!NextType()||!NextType()||!PickRow(TEXT("History: Fiber #203"))||
       !PickRow(TEXT("Choose this exact fiber for weaving"))||!PickRow(TEXT("Hide material history catalog"))||
       CanPick(TEXT("Weave a basket from selected twig")))return false;
    if(!PickRow(TEXT("Choose individual fibers"))||!PickRow(TEXT("Fiber #209")))return false;
    UE_LOG(LogTemp,Display,TEXT("MATERIAL_CATALOG_SELECTION_NATIVE PASS protected/reserved members blocked, exact twig #103/event #1003 and fiber #203 selected from history"));
    const int32 Craft=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Weave a basket from selected twig")&&bool(R.Execute);});
    if(Craft==INDEX_NONE)return false;
    Menu->Choose(Craft);
    if(!ProbeVerifyMaterialBasket())return false;
    const int32 Save=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Save practice journal")&&bool(R.Execute);});
    if(Save==INDEX_NONE)return false;
    Menu->Choose(Save);
    return ProbeFollowMaterialHistory();
}
bool AWayfinderHUD::ProbeVerifyMaterialBasket() const
{
    if(!Session||!Session->MaterialPracticeState||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke")))return false;
    const auto& S=*Session->MaterialPracticeState;const auto* Basket=S.InspectBasket();
    const auto Reverse=S.TraceSource(103);
    return S.Next==1&&S.Twigs.Count==99&&S.Fiber.Count==8&&Basket&&Basket->Item==800&&Basket->Parents[0].Item==103&&Basket->Parents[1].Item==203&&Basket->Parents[2].Item==209&&
        S.TraceSource(203).Status==Quartermaster::HistoryStatus::Complete&&S.TraceSource(209).Status==Quartermaster::HistoryStatus::Complete&&
        Reverse.Status==Quartermaster::HistoryStatus::Complete&&Reverse.Events.size()==2&&Reverse.Events[0].NaturalSource==4003&&Reverse.Events[1]==*Basket;
}
bool AWayfinderHUD::ProbeResumeMaterialHistory()
{
    FString Mode;
    if(!Session||!Session->Solo()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke"))||!FParse::Value(FCommandLine::Get(),TEXT("GenesisArtisanBasketProbe="),Mode)||Mode!=TEXT("Resume"))return false;
    if(!Menu)OpenFieldMenu();if(!Menu)return false;
    Menu->Show(EFieldPage::MaterialPractice);
    return ProbeVerifyMaterialBasket()&&ProbeFollowMaterialHistory();
}
bool AWayfinderHUD::ProbeFollowMaterialHistory()
{
    if(!Menu||!ProbeVerifyMaterialBasket())return false;
    const int32 Follow=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Follow used material history")&&bool(R.Execute);});
    if(Follow==INDEX_NONE)return false;
    Menu->Choose(Follow);
    const bool Source=Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("Original gathered material")&&R.Value.Contains(TEXT("#103 | source #4003"));});
    const int32 Basket=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Used in basket #800")&&bool(R.Execute);});
    if(!Source||Basket==INDEX_NONE)return false;
    Menu->Choose(Basket);
    const int32 Filter=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Find all records from source #4003")&&bool(R.Execute);});
    if(Filter==INDEX_NONE)return false;
    Menu->Choose(Filter);
    if(!Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("Matching exact records")&&R.Value==TEXT("2 records");})||
       !Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("History: Twig #103");}))return false;
    const int32 Product=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("History: Basket #800")&&bool(R.Execute);});
    if(Product==INDEX_NONE)return false;Menu->Choose(Product);
    int32 Origins=0;for(const auto& R:Menu->Rows)if(R.Label==TEXT("Exact origin record"))++Origins;
    if(Origins!=3)return false;
    const int32 Exact=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Follow exact item #103")&&bool(R.Execute);});
    if(Exact==INDEX_NONE)return false;Menu->Choose(Exact);
    if(!Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("Clear exact item lineage filter")&&R.Value.Contains(TEXT("Item #103 | event #1003"));})||
       !Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("Matching exact records")&&R.Value==TEXT("2 records");})||
       !Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("History: Twig #103");})||
       !Menu->Rows.ContainsByPredicate([](const FFieldRow& R){return R.Label==TEXT("History: Basket #800");}))return false;
    UE_LOG(LogTemp,Display,TEXT("MATERIAL_EXACT_LINEAGE_NATIVE PASS exact item #103 event #1003 shows source member and basket #800"));
    UE_LOG(LogTemp,Display,TEXT("MATERIAL_CATALOG_NATIVE PASS actual source filter #4003 shows twig #103 and basket #800 with three exact origins"));
    const int32 Hide=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Hide material history catalog")&&bool(R.Execute);});
    if(Hide==INDEX_NONE)return false;Menu->Choose(Hide);
    return ProbeVerifyMaterialBasket();
}
bool AWayfinderHUD::ProbeDisplayMaterialBasket()
{
    if(!Menu||!ProbeVerifyMaterialBasket())return false;
    const int32 Display=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Display selected woven basket in field")&&bool(R.Execute);});
    if(Display==INDEX_NONE)return false;
    Menu->Choose(Display);
    return !Menu&&ProbeVerifyMaterialBasket();
}
#endif
bool AWayfinderHUD::OpenFieldCrafting()
{
    if(!Session||!Session->Solo()||ConstructionActive()||DeviceActive()||IsGestureWheelOpen()||IsFieldMenuOpen())return false;
    OpenFieldMenu();if(!Menu)return false;
    Menu->Show(EFieldPage::FieldCrafting);return Menu->Page==EFieldPage::FieldCrafting;
}
void AWayfinderHUD::OpenFieldMenu()
{
    if (ConstructionActive()) { CancelConstruction(); return; }
    if (Workshop) { LeaveWorkshop(); return; }
    if (Wheel) { CloseGestureWheel(); return; }
    OpenBook(false);
}

void AWayfinderHUD::OpenBook(bool Direct)
{
    CancelDevice();
    if (Workshop || Menu || !Session || !Session->PC.IsValid() || !Player.IsValid() || !Viewport.IsValid()) return;
    GetWorldTimerManager().ClearTimer(ArrivalTimer);
    AHorizonController* PC = Session->PC.Get();
    // UIOnly is a viewport-wide policy. Do not monopolize a shared split viewport.
    if (PC->GetGameInstance()->GetLocalPlayers().Num() != 1)
    {
        Notify(TEXT("Menu unavailable in split screen."));
        return;
    }
    HadCursor = PC->bShowMouseCursor;
    if (!Direct && !Session->FrontDoor && PC->GetNetMode() == NM_Standalone && !PC->IsPaused())
        OwnPause = PC->SetPause(true);
    PC->ReleaseMenuSprint();
    if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
    if (Session->Performance) Session->MarkPerformance(false,true);
    SAssignNew(Menu, SWayfinderMenu, Session.ToSharedRef(), Direct);
    Viewport->AddViewportWidgetForPlayer(Player.Get(), Menu.ToSharedRef(), 120);
    PC->SetShowMouseCursor(true);
    PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Menu).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

void AWayfinderHUD::Viewfinder(bool Active)
{
    if (!Session || !Session->PC.IsValid() || !Session->Lens.IsValid()) return;
    Session->Lens->Photographing = Active;
    Session->Lens->ResetOptics();
    if (GetNetMode() != NM_Standalone) return;
    if (Active && OwnPause)
    {
        ResumePause = Session->PC->SetPause(false);
        OwnPause = !ResumePause;
    }
    if (!Active && ResumePause)
    {
        if (!Session->PC->IsPaused()) OwnPause = Session->PC->SetPause(true);
        ResumePause = false;
    }
}

void AWayfinderHUD::CloseFieldMenu()
{
    ReleaseMenu(true);
}

void AWayfinderHUD::ReleaseMenu(bool RestoreFocus)
{
    CancelConstruction();
    LeaveWorkshop(RestoreFocus);
    CloseGestureWheel(false,RestoreFocus);
    if (!Menu) return;
    if (Session->Performance) Session->MarkPerformance(false);
    Menu->Cleanup();
    if (Viewport.IsValid() && Player.IsValid())
        Viewport->RemoveViewportWidgetForPlayer(Player.Get(), Menu.ToSharedRef());
    Menu.Reset();
    Session->FrontDoor = false;
    if (Session->Lens.IsValid()) Session->Lens->OpeningIsland.Reset();
    if (Session->PC.IsValid())
    {
        auto* PC = Session->PC.Get();
        if (OwnPause && PC->GetNetMode() == NM_Standalone) PC->SetPause(false);
        OwnPause = false;
        PC->SetShowMouseCursor(HadCursor);
        if (RestoreFocus && Viewport.IsValid())
        {
            if (PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
            PC->SetInputMode(FInputModeGameOnly());
        }
    }
}

void AWayfinderHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    ReleaseStudioArrivalCurtain();
    CancelDevice();
    if (WatchedCamera.IsValid()) WatchedCamera->OnFieldPrint.RemoveAll(this);
    GetWorldTimerManager().ClearTimer(GestureTimer);
    GetWorldTimerManager().ClearTimer(ArrivalTimer);
    if (Session && Session->PC.IsValid()) Session->PC->GetOnNewPawnNotifier().RemoveAll(this);
    ReleaseMenu(Reason != EEndPlayReason::Quit);
    if (Session && Session->Preferences.IsValid()) Session->Preferences->ReleaseAudio();
    if (Session && Session->Lens.IsValid() && Session->PC.IsValid() && Session->PC->PlayerCameraManager)
        Session->PC->PlayerCameraManager->RemoveCameraModifier(Session->Lens.Get());
    if (Session) Session->EndPerformance();
    Session.Reset();
    Super::EndPlay(Reason);
}

void AWayfinderHUD::PossessionChanged(APawn*)
{
    CancelDevice();
    if (WatchedCamera.IsValid()) WatchedCamera->OnFieldPrint.RemoveAll(this);
    GetWorldTimerManager().ClearTimer(GestureTimer);
    DismissNotification(TEXT("Waiting for a responseÃƒÂ¢Ã¢â€šÂ¬Ã‚Â¦"));
    WatchedCamera.Reset();
    WatchPrints();
    ReleaseMenu(true);
}

void AWayfinderHUD::DrawHUD()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Attended research smoke observes only actual gameplay-owned input,
    // pawn and world state. Never drives movement or changes input/camera.
    if(WildwoodStudio::HanamiLocalAttendedCommandScope()&&(!WildwoodStudio::HanamiReviewedOwner()||WildwoodStudio::HanamiReviewedOwnerSmoke())){
        const double Now=FPlatformTime::Seconds();
        auto* PC=Session?Session->PC.Get():nullptr;
        auto* Pawn=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
        const auto* Site=Session?Session->Island():nullptr;
        const bool Visiting=WildwoodStudio::HanamiAttendedPreviewEnabled(GetWorld());
        const bool Local=PC&&PC->IsLocalController(),Grounded=Pawn&&Pawn->GetCharacterMovement()&&Pawn->GetCharacterMovement()->IsMovingOnGround();
        const bool Eligible=Visiting&&Local&&Grounded&&Site&&Site->Ready&&!StudioCurtainActive&&!Menu&&PC->GetViewTarget()==Pawn;
        const FVector Vel=Pawn?Pawn->GetVelocity():FVector::ZeroVector;
        const bool Moving=Eligible&&Vel.Size2D()>10.;
        // Also sample actual motion onset/cessation: a short physical key edge
        // need not coincide with the original 250ms periodic observation.
        if(!HanamiAttendedControlSeen||HanamiAttendedControlEligible!=Eligible||HanamiAttendedControlMoving!=Moving||Now-HanamiAttendedControlAt>=.25){
            HanamiAttendedControlSeen=true;HanamiAttendedControlEligible=Eligible;HanamiAttendedControlMoving=Moving;HanamiAttendedControlAt=Now;
            const FVector Pos=Pawn?Pawn->GetActorLocation():FVector::ZeroVector;
            const bool MoveKey=PC&&(PC->IsInputKeyDown(EKeys::W)||PC->IsInputKeyDown(EKeys::A)||PC->IsInputKeyDown(EKeys::S)||PC->IsInputKeyDown(EKeys::D));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ATTENDED_CONTROL frame=%llu time=%.6f visiting=%d local=%d pawn=%d grounded=%d ready=%d curtain=%d menu=%d eligible=%d actual_move_key=%d position_cm=%.4f,%.4f,%.4f velocity_cm_s=%.4f,%.4f,%.4f automation=0"),
                static_cast<unsigned long long>(GFrameCounter),Now,int32(Visiting),int32(Local),int32(Pawn!=nullptr),int32(Grounded),int32(Site&&Site->Ready),int32(StudioCurtainActive),int32(bool(Menu)),int32(Eligible),int32(MoveKey),Pos.X,Pos.Y,Pos.Z,Vel.X,Vel.Y,Vel.Z);
        }
    }
#endif
    if(DrawStudioArrivalCurtain())return;
    if (Session && !Menu && !Workshop && !Wheel)
    {
        const auto* Land=Session->Island();
        if (Land && Land->Ready) DrawAltitude(*Land);
        if (Land && Land->FirstValley && !Land->ValleyStatus.IsEmpty())
        {
            if (Canvas && !CleanView && CaptureFrame!=GFrameCounter)
            {
                DrawRect(FLinearColor(.018f,.039f,.042f,.94f),22.f,32.f,540.f,66.f);
                DrawText(TEXT("FIRST VALLEY     /     Walking preview"),FLinearColor(.86f,.65f,.32f),38.f,41.f);
                DrawText(Land->ValleyStatus,FLinearColor::White,38.f,68.f);
            }
            return;
        }
    }
    if (!WatchedCamera.IsValid() && AHorizonController::FieldTrial()) WatchPrints();
    // The shutter can run in a ticker before the next viewport frame.
    // Tag the changed capture ID once, even if rendering skipped its frame.
    if (LastMarkedPhoto != CaptureFrame)
    {
        LastMarkedPhoto = CaptureFrame;
        if (Session && Session->Performance) Session->MarkPerformance(true);
    }
    if (Wheel && (CleanView || CaptureFrame==GFrameCounter)) CloseGestureWheel();
    if (Workshop || Menu || Wheel || ConstructionActive()) CancelDevice();
    if (Workshop) { DrawWorkshop(); return; }
    if (Menu || Wheel) return;
    if (!DrawDevice() && Construction) DrawConstruction();
    if (ConstructionActive()) return;
    if (Session && !CleanView && CaptureFrame != GFrameCounter) CheckInvitation();
    Super::DrawHUD();
    if (Session && !CleanView && CaptureFrame != GFrameCounter)
    {
        DrawInstruments();
        if (Session->Performance || (Session->Preferences.IsValid() && Session->Preferences->ShowFPS))
            DrawPerformance();
    }
}

AIsland* FWayfinderSession::Island() const
{
    if (!PC.IsValid() || !PC->GetWorld()) return nullptr;
    TActorIterator<AIsland> It(PC->GetWorld());
    return It ? *It : nullptr;
}

bool FWayfinderSession::IsReady() const
{
    return PC.IsValid() && PC->LocalWalkState().bReady;
}

bool FWayfinderSession::Solo() const
{
    return PC.IsValid() && PC->LocalWalkState().bWaymarks;
}

FString FWayfinderSession::SessionLabel() const
{
    if (!PC.IsValid()) return TEXT("DISCONNECTED");
    if (PC->GetNetMode() == NM_Client) return TEXT("GUEST");
    if (PC->GetNetMode() == NM_ListenServer) return TEXT("HOST");
    return Island() && Island()->IsShowcase() ? TEXT("SHOWCASE") : TEXT("SOLO");
}

void FWayfinderSession::Visit(EWayfinderVisit Operation, const FString& Slot,FWoodlandReturn* Draft)
{
    switch (Operation)
    {
    case EWayfinderVisit::Save: PC->SaveWaymark(); break;
    case EWayfinderVisit::Cove: PC->ExploreCove(ECoveRoute::Cove); break;
    case EWayfinderVisit::Birch: PC->ExploreCove(ECoveRoute::Birch); break;
    case EWayfinderVisit::Bluff: PC->ExploreCove(ECoveRoute::Bluff); break;
    case EWayfinderVisit::Shelf: PC->ExploreCove(ECoveRoute::Shelf); break;
    case EWayfinderVisit::Sound: PC->ExploreCove(ECoveRoute::Sound); break;
    case EWayfinderVisit::Gorge: PC->ExploreCove(ECoveRoute::Gorge); break;
    case EWayfinderVisit::Ridge: PC->ExploreCove(ECoveRoute::Ridge,Draft); break;
    case EWayfinderVisit::Corrie: PC->ExploreCove(ECoveRoute::Corrie,Draft); break;
    case EWayfinderVisit::Riverbank: PC->ExploreCove(ECoveRoute::Riverbank,Draft); break;
    case EWayfinderVisit::Wildwood: PC->ExploreCove(ECoveRoute::Wildwood,Draft); break;
    case EWayfinderVisit::WildwoodLantern: PC->ExploreCove(ECoveRoute::WildwoodLantern,Draft); break;
    case EWayfinderVisit::New: PC->NewIsland(); break;
    case EWayfinderVisit::Latest: PC->ContinueWalk(); break;
    case EWayfinderVisit::Earlier: PC->EarlierWalk(); break;
    case EWayfinderVisit::Selected: PC->OpenWaymark(Slot); break;
    }
}
