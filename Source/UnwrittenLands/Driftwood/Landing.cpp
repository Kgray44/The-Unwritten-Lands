#include "Dugout.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "../UI/WayfinderHUD.h"
#include "../Equipment/FieldCamera.h"
#include "../Equipment/FieldAccess.h"
#include "../Character/ExplorerExpression.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "../Engineering/WindwardWorkshop.h"
#include "../Engineering/FieldDevices.h"
#include "../Homestead/Homestead.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace Driftwood
{
template<class T> static T* Find(UWorld* World)
{
    TActorIterator<T> It(World);
    return It ? *It : nullptr;
}
static bool ProofControls()
{
#if WITH_EDITOR
    return FParse::Param(FCommandLine::Get(),TEXT("Driftwood"));
#else
    return false;
#endif
}
static bool Allowed(AHorizonController* PC)
{
    if (!PC || !PC->IsLocalController() || !PC->GetCharacter() || PC->GetViewTarget()!=PC->GetPawn() ||
        PC->IsPaused() || PC->ShouldShowMouseCursor() || PC->IsLookInputIgnored()) return false;
    if (PC->GrappleInHand() || PC->IsRefittingReel() || PC->IsMoveInputIgnored()) return false;
    if (!ProofControls())
    {
        auto* View=PC->GetWorld()->GetGameViewport();
        const auto* Body=PC->GetCharacter()->FindComponentByClass<UExplorerExpression>();
        if (!View || View->IgnoreInput() || !FSlateApplication::IsInitialized() ||
            !FSlateApplication::Get().IsActive() || FFieldAccess::Read(*PC).BlocksNewInteraction() ||
            !Body || Body->Expression.Gesture!=EExplorerGesture::Idle) return false;
        const auto Window=View->GetGameViewportWidget();
        if (!Window || !Window->HasKeyboardFocus() || !Window->HasMouseCapture()) return false;
    }
    if (auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD()))
        if (HUD->IsFieldMenuOpen() || HUD->IsGestureWheelOpen() || HUD->ConstructionActive() ||
            HUD->DeviceActive() || HUD->GuideOpen || HUD->CaptureFrame==GFrameCounter) return false;
    if (auto* Shop=PC->GetWorld()->GetSubsystem<UWindwardWorkshop>(); Shop && Shop->Active(*PC)) return false;
    if (auto* Home=PC->FindComponentByClass<UHomeBuilder>(); Home && Home->View().Open) return false;
    return true;
}
static void Hint(AHorizonController* PC,const FString& Text)
{
    if (auto* HUD=Cast<AWaymarkHUD>(PC->GetHUD()); HUD && !HUD->CleanView) HUD->Notify(Text);
}
}

bool UDriftwoodTrial::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer) || FParse::Param(FCommandLine::Get(),TEXT("NoDriftwood"))) return false;
    // Keep the first native pass out of player worlds until bank access,
    // boarding, wake and the return with ordinary inputs have been exercised.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (!Driftwood::ProofControls() && !FParse::Param(FCommandLine::Get(),TEXT("DriftwoodReceipt"))) return false;
    // The offshore review shapes have no admitted physical counterpart.
    return Driftwood::ProofControls() || !FParse::Param(FCommandLine::Get(),TEXT("LandscapeWalk"));
#else
    return false;
#endif
}

ADugout* UDriftwoodTrial::Moored() const
{
    ADugout* Hull=Boat.Get();
    if (!Hull || Hull->Crew() || Hull->IsActorBeingDestroyed() ||
        Hull->GetNetMode()!=NM_Standalone || !Hull->CraftIdentity().IsValid()) return nullptr;
    const AIsland* Land=Hull->Island();
    return IsValid(Land) && Land->Ready && Land->WorldId==Hull->WorldIdentity() ? Hull : nullptr;
}

bool UDriftwoodTrial::Guide(ADugout* Target,bool Show)
{
    if (!IsValid(Target) || Target!=Moored()) return false;
    Marked=Show ? Target:nullptr;
    return true;
}

void UDriftwoodTrial::Tick(float Delta)
{
    auto* World=GetWorld();
    if (!World->IsGameWorld() || World->GetNetMode()==NM_Client || World->GetTimeSeconds()<NextScan) return;
    NextScan=World->GetTimeSeconds()+.25;
    if (!Driftwood::ProofControls())
    {
        // Home and device arbitration currently exists in ordinary standalone only.
        // Keep the two-peer editor route until the same context is available online.
        if (World->GetNetMode()!=NM_Standalone || !World->GetAuthGameMode<AHorizonMode>()) return;
        auto* PC=Cast<AHorizonController>(World->GetFirstPlayerController());
        if (!PC || !PC->GetCharacter() || !Cast<AWayfinderHUD>(PC->GetHUD())) return;
    }
    auto* Island=Driftwood::Find<AIsland>(World);
    if (!Island || !Island->Ready || !Island->WorldId.IsValid()) return;
    if (Boat.IsValid() && Boat->WorldIdentity()!=Island->WorldId) return;
    if (!Boat.IsValid() && Tried!=Island->WorldId)
    {
        if (!Driftwood::ProofControls() &&
            !CastChecked<AHorizonController>(World->GetFirstPlayerController())->LocalWalkState().bReady) return;
        Tried=Island->WorldId;
        auto* NewBoat=World->SpawnActor<ADugout>();
        if (!NewBoat || !NewBoat->Launch(*Island))
        {
            if (NewBoat) NewBoat->Destroy();
            UE_LOG(LogTemp,Warning,TEXT("DRIFT no safe launch site"));
            return;
        }
        Boat=NewBoat;
        Tried.Invalidate();
    }
    if (!Boat.IsValid()) return;
    if (Boat->Crew()) Marked.Reset();
    if (!Driftwood::ProofControls() && World->GetNetMode()==NM_Standalone)
    {
        // A moored hull still samples Confluence. Use pawn distance only,
        // independent of camera or visibility. Hysteresis leaves 10 metres
        // to resume normal motion before the wake is presented at 45 metres.
        const auto* PC=World->GetFirstPlayerController();
        const APawn* Walker=PC ? PC->GetPawn():nullptr;
        const bool Slow=Boat->GetActorTickInterval()>0.f;
        const double Range=Slow ? 5500.:6500.;
        const bool Far=!Boat->Crew() && Walker &&
            FVector::DistSquared2D(Walker->GetActorLocation(),Boat->GetActorLocation())>Range*Range;
        if (Far!=Slow) Boat->SetActorTickInterval(Far ? .10f:0.f);
    }
    for (FConstPlayerControllerIterator It=World->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=Cast<AHorizonController>(It->Get());
        if (!PC || !PC->GetCharacter() || PC->FindComponentByClass<UDriftwoodInput>()) continue;
        if (Driftwood::ProofControls() && FParse::Param(FCommandLine::Get(),TEXT("DriftwoodLanding")) && !Boat->Arrive(*PC->GetCharacter())) continue;
        auto* Orders=NewObject<UDriftwoodInput>(PC);
        Orders->RegisterComponent();
        Orders->SetIsReplicated(true);
        PC->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("DRIFT input ready"));
    }
}

UDriftwoodInput::UDriftwoodInput()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

bool UDriftwoodInput::CurrentOffer(bool CheckFooting) const
{
    auto* PC=Cast<AHorizonController>(GetOwner());
    auto* Boat=Offered.Boat.Get();
    auto* Rider=Offered.Rider.Get();
    if (!Boat || !Rider || !Driftwood::Allowed(PC) || Boat->GetWorld()!=GetWorld() ||
        PC->GetCharacter()!=Rider || Rider->GetController()!=PC || Offered.Seats!=Boat->Seating(Rider) ||
        !Offered.World.IsValid() || Offered.World!=Boat->WorldIdentity() || !Offered.Craft.IsValid() ||
        Offered.Craft!=Boat->CraftIdentity() || !IsValid(Boat->Island()) || !Boat->Island()->Ready ||
        Boat->Island()->WorldId!=Offered.World) return false;
    const auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
    if (!HUD || HUD->CleanView || !HUD->bShowHUD || !Rider->InputEnabled() ||
        (Offered.Seats<4 && FVector::DistSquared2D(Boat->GetActorLocation(),Rider->GetActorLocation())>245.*245.)) return false;
    if (!CheckFooting) return true;
    if (!PC->LocalWalkState().bReady) return false;
    const auto Device=FFieldDevices::Read(*PC);
    if (Device.Relevant || Device.Phase!=WayfinderII::EDevicePhase::Idle) return false;
    for (const auto& Key:{EKeys::G,EKeys::Gamepad_Special_Left,EKeys::Six,EKeys::Gamepad_LeftThumbstick,
                          EKeys::F10,EKeys::Escape,EKeys::Slash,EKeys::Eight,EKeys::Nine,EKeys::U,
                          EKeys::Left,EKeys::Right,EKeys::Down,EKeys::Up,EKeys::Delete})
        if (PC->WasInputKeyJustPressed(Key)) return false;
    if (auto* Home=PC->FindComponentByClass<UHomeBuilder>())
    {
        const auto Target=Home->Inspect();
        if (Target.UseBlock==EHomeBlock::None && Target.Verb!=EHomeVerb::None) return false;
    }
    if (Boat->SeatOf(Rider)==INDEX_NONE) return Boat->CanBoard(Rider);
    FVector Safe;
    return Boat->ShoreExit(*Rider,Safe) && FVector::DistSquared(Safe,Offered.Landing)<=30.*30.;
}

FString UDriftwoodInput::Offer()
{
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (Driftwood::ProofControls() || !PC || GetWorld()->GetNetMode()!=NM_Standalone) return {};
    const double Now=GetWorld()->GetTimeSeconds();
    if (Offered.Held && GFrameCounter-Offered.Frame>1) Offered={};
    if (!Offered.Held && Now>=NextReview)
    {
        Offered={};
        NextReview=Now+.10;
        auto* Rider=PC->GetCharacter();
        auto* Boat=Driftwood::Find<ADugout>(GetWorld());
        if (!IsValid(Boat) || !Rider || FVector::DistSquared2D(Boat->GetActorLocation(),Rider->GetActorLocation())>245.*245.) return {};
        Offered.Boat=Boat;
        Offered.Rider=Rider;
        Offered.Seats=Boat->Seating(Rider);
        Offered.World=Boat->WorldIdentity();
        Offered.Craft=Boat->CraftIdentity();
        if (!CurrentOffer(false) || (Boat->SeatOf(Rider)==INDEX_NONE ? !Boat->CanBoard(Rider):
            !Boat->ShoreExit(*Rider,Offered.Landing))) Offered={};
    }
    if (!CurrentOffer(false)) { Offered={}; return {}; }
    Offered.Frame=GFrameCounter;
    return PC->KeyLabel(EKeys::E)+(Offered.Seats<4 ? TEXT("    Board canoe"):TEXT("    Step ashore"));
}

void UDriftwoodInput::PressOffer()
{
    if (!Offered.Frame || GFrameCounter-Offered.Frame>1 || Offered.Held || !CurrentOffer(true))
    { Offered={}; return; }
    EarlyTap.cancel();
    Offered.Held=true;
    FinishOffer(true); // Only this synchronous call has just checked the landing.
}

bool UDriftwoodInput::FinishOffer(bool JustChecked)
{
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (!PC || GFrameCounter-Offered.Frame>1 || !CurrentOffer(false)) { Offered={}; return false; }
    if (!PC->WasInputKeyJustReleased(EKeys::E))
    {
        if (!PC->IsInputKeyDown(EKeys::E)) Offered={};
        return Offered.Held;
    }
    auto* Boat=(JustChecked || CurrentOffer(true)) ? Offered.Boat.Get():nullptr;
    Offered={};
    if (Boat)
    {
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("DriftwoodReceipt")))
            UE_LOG(LogTemp,Display,TEXT("DRIFT interact id=%s role=%d key=%s"),
                *Boat->CraftIdentity().ToString(),Boat->Seating(PC->GetCharacter()),*PC->BoundKey(EKeys::E).ToString());
#endif
        TryTarget(Boat,EDriftwoodAction::BoardOrLeave);
    }
    return true;
}

void UDriftwoodInput::TryAction(EDriftwoodAction Key)
{
    TryTarget(Driftwood::Find<ADugout>(GetWorld()),Key);
}

// True means a validated request was submitted. Only replicated occupancy
// or the server reply establishes a completed transition.
bool UDriftwoodInput::TryTarget(ADugout* Target,EDriftwoodAction Key)
{
    EarlyTap.cancel();
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (!Driftwood::Allowed(PC) || !IsValid(Target) || Target->GetWorld()!=GetWorld()) return false;
    auto* Island=Driftwood::Find<AIsland>(GetWorld());
    if (!Island || !Island->Ready || !Island->WorldId.IsValid() ||
        Target->WorldIdentity()!=Island->WorldId || !Target->CraftIdentity().IsValid()) return false;
    if (Target->SeatOf(PC->GetCharacter())==INDEX_NONE && Key!=EDriftwoodAction::BoardOrLeave) return false;
    ServerAct(Key,Target,Island->WorldId,Target->CraftIdentity(),PC->GetCharacter(),
        Target->Seating(PC->GetCharacter()),++Outgoing);
    return true;
}

void UDriftwoodInput::ServerAct_Implementation(EDriftwoodAction Key,ADugout* Boat,FGuid World,FGuid Craft,ACharacter* Walker,int32 ExpectedSeats,uint32 Serial)
{
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (Serial!=LastReceived+1) return;
    LastReceived=Serial;
    if (!PC || !IsValid(Walker) || PC->GetCharacter()!=Walker || Walker->GetController()!=PC ||
        !IsValid(Boat) || Boat->GetWorld()!=GetWorld() || !Boat->Island() || Boat->Island()->WorldId!=World ||
        !World.IsValid() || !Craft.IsValid() || Craft!=Boat->CraftIdentity() || Key>EDriftwoodAction::Centre) return;
    if (Key==EDriftwoodAction::BoardOrLeave && Boat->Seating(Walker)!=ExpectedSeats) return;
    const bool Paddle=Key>=EDriftwoodAction::Port && Key<=EDriftwoodAction::Brace;
    const bool Leave=Key<=EDriftwoodAction::Recover && Boat->SeatOf(Walker)!=INDEX_NONE;
    if (!Orders.admit(GetWorld()->GetTimeSeconds(),Paddle,Leave)) return;
    const bool Success=Boat->Act(*Walker,Key);
#if WITH_EDITOR
    if (Success && Key==EDriftwoodAction::BoardOrLeave && !Driftwood::ProofControls() &&
        FParse::Param(FCommandLine::Get(),TEXT("DriftwoodReceipt")))
    {
        const auto P=Walker->GetActorLocation();
        UE_LOG(LogTemp,Display,TEXT("DRIFT transition id=%s role=%d attached=%d walk=%d collision=%d at_cm=%.1f,%.1f,%.1f"),
            *Craft.ToString(),Boat->Seating(Walker),int(Walker->GetAttachParentActor()==Boat),
            int(Walker->GetCharacterMovement()->IsMovingOnGround()),int(Walker->GetActorEnableCollision()),P.X,P.Y,P.Z);
    }
#endif
    if (Key<=EDriftwoodAction::Recover || !Success) ClientFeedback(Success,Key);
    UE_LOG(LogTemp,Display,TEXT("DRIFT command=%d accepted=%d crew=%d"),int(Key),Success,Boat->Crew());
}

void UDriftwoodInput::ServerBalance_Implementation(ADugout* Boat,FGuid Craft,ACharacter* Walker,int32 Forward,int32 Right)
{
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (PC && IsValid(Walker) && PC->GetCharacter()==Walker && Walker->GetController()==PC &&
        IsValid(Boat) && Boat->GetWorld()==GetWorld() && Boat->CraftIdentity()==Craft &&
        Walker->GetAttachParentActor()==Boat)
        Boat->Balance(*Walker,Forward,Right);
}

void UDriftwoodInput::ClientFeedback_Implementation(bool Success,EDriftwoodAction Key)
{
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (!PC || !PC->GetCharacter()) return;
    if (!Success)
    {
        if (Key==EDriftwoodAction::Hoist)
            Driftwood::Hint(PC,TEXT("Finish changing sides and check for room above the canoe."));
        if (Key>=EDriftwoodAction::Port && Key<=EDriftwoodAction::BackStarboard)
        {
            auto* Boat=Cast<ADugout>(PC->GetCharacter()->GetAttachParentActor());
            FDriftwoodPose Current;
            const int32 Wanted=(Key==EDriftwoodAction::Port || Key==EDriftwoodAction::BackPort) ? -1:1;
            if (Boat && Boat->UnderSail() && Boat->Pose(*PC->GetCharacter(),Current) && Current.Side!=Wanted)
                Driftwood::Hint(PC,FString::Printf(TEXT("Lower the sail with %s before changing sides."),*PC->KeyLabel(EKeys::NumPadZero)));
        }
        if (Key<=EDriftwoodAction::Recover) Driftwood::Hint(PC,TEXT("Come alongside a clear bank at walking pace. Delete returns you to the landing."));
        return;
    }
    if (auto* Kit=PC->GetCharacter()->FindComponentByClass<UFieldCamera>()) Kit->Interrupt();
    if (Key==EDriftwoodAction::Recover) Driftwood::Hint(PC,TEXT("Back at the landing."));
    else if (!Cast<ADugout>(PC->GetCharacter()->GetAttachParentActor())) Driftwood::Hint(PC,TEXT("Ashore. The canoe is moored here."));
    else Driftwood::Hint(PC,FString::Printf(
        TEXT("%s  Board or step ashore    %s / %s / %s / %s  Lean\n%s / %s  Paddle    Hold %s to reverse    %s  Brake"),
        *PC->KeyLabel(Driftwood::ProofControls() ? EKeys::U:EKeys::E),*PC->KeyLabel(EKeys::W),*PC->KeyLabel(EKeys::A),
        *PC->KeyLabel(EKeys::S),*PC->KeyLabel(EKeys::D),*PC->KeyLabel(EKeys::Left),
        *PC->KeyLabel(EKeys::Right),*PC->KeyLabel(EKeys::Down),*PC->KeyLabel(EKeys::Up)));
}

void UDriftwoodInput::Pull(ADugout* Boat,ACharacter* Rider,EDriftwoodAction Action)
{
    EarlyTap.cancel();
    FDriftwoodPose Pose;
    if (Boat->Pose(*Rider,Pose) && EarlyTap.offer(Action,Pose.StartSeconds,Boat->Clock(),
        GetWorld()->GetRealTimeSeconds(),Pose.Duration*(1.-Pose.Progress)))
    {
        TapBoat=Boat;
        TapRider=Rider;
        TapWorld=Boat->WorldIdentity();
        TapCraft=Boat->CraftIdentity();
        TapSeat=Boat->SeatOf(Rider);
        TapOffset=Pose.SeatOffsetCm;
        return;
    }
    TryTarget(Boat,Action);
}

void UDriftwoodInput::ResumePull(ADugout* Boat,ACharacter* Rider)
{
    if (!EarlyTap.armed) return;
    FDriftwoodPose Pose;
    const bool Same=IsValid(Boat) && TapBoat.Get()==Boat && TapRider.Get()==Rider &&
        TapWorld==Boat->WorldIdentity() && TapCraft==Boat->CraftIdentity() && TapSeat==Boat->SeatOf(Rider) &&
        Boat->Pose(*Rider,Pose) && TapOffset==Pose.SeatOffsetCm;
    EDriftwoodAction Action{};
    if (EarlyTap.release(Same,Pose.StartSeconds,Same ? Boat->Clock():0.,
        GetWorld()->GetRealTimeSeconds(),Pose.Duration>0.,Action))
        TryTarget(Boat,Action);
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "RiverWalk.inl"
#endif

void UDriftwoodInput::TickComponent(float Delta,ELevelTick Kind,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Kind,Tick);
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (!PC || !PC->IsLocalController()) { EarlyTap.cancel(); return; }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Review=FParse::Param(FCommandLine::Get(),TEXT("RiverApproach"));
    if (Review) Driftwood::RiverWalk(*PC);
#endif
    if (!Driftwood::ProofControls() && !Offered.Held && !LastForward && !LastRight && !EarlyTap.armed &&
        (!PC->GetCharacter() || !Cast<ADugout>(PC->GetCharacter()->GetAttachParentActor()))) return;
    if (!Driftwood::Allowed(PC))
    {
        Offered={};
        EarlyTap.cancel();
        // Menus and tools may use the same arrows or U. Yield held
        // weight immediately. The normal server expiry covers packet loss.
        if (LastForward || LastRight)
            if (auto* Body=PC->GetCharacter())
                if (auto* Boat=Cast<ADugout>(Body->GetAttachParentActor()); IsValid(Boat))
                    ServerBalance(Boat,Boat->CraftIdentity(),Body,0,0);
        LastForward=LastRight=0;
        Yielded=true;
        return;
    }
    // On the closing frame, consume the dismissing edge. A direction
    // held through the handoff must be released before it leans the
    // rider again. Other keys, including recovery, stay independent.
    constexpr uint8 Bow=1,Aft=2,Port=4,Starboard=8,Reverse=16;
    const uint8 Held=uint8((PC->IsInputKeyDown(EKeys::W) ? Bow:0) |
        (PC->IsInputKeyDown(EKeys::S) ? Aft:0) |
        (PC->IsInputKeyDown(EKeys::A) ? Port:0) |
        (PC->IsInputKeyDown(EKeys::D) ? Starboard:0) |
        (PC->IsInputKeyDown(EKeys::Down) ? Reverse:0));
    if (Yielded)
    {
        EarlyTap.cancel();
        Yielded=false;
        ToolKeys=Held;
        return;
    }
    ToolKeys&=Held;
    const uint8 Fresh=uint8(Held&~ToolKeys);
    using Action=EDriftwoodAction;
    auto* Walker=PC->GetCharacter();
    auto* Mounted=Cast<ADugout>(Walker->GetAttachParentActor());
    const bool Aboard=IsValid(Mounted);
    if (!Aboard) EarlyTap.cancel();
    // Horizon has routed remapped bindings to the canonical movement keys.
    // A missing release expires on the server if a modal or disconnect intervenes.
    const int32 Forward=Aboard ? int32((Fresh&Bow)!=0)-int32((Fresh&Aft)!=0):0;
    const int32 Right=Aboard ? int32((Fresh&Starboard)!=0)-int32((Fresh&Port)!=0):0;
    if (Aboard && (Forward!=LastForward || Right!=LastRight ||
        ((Forward || Right) && GetWorld()->GetTimeSeconds()>=NextBalance)))
    {
        ServerBalance(Mounted,Mounted->CraftIdentity(),Walker,Forward,Right);
        NextBalance=GetWorld()->GetTimeSeconds()+.15;
    }
    LastForward=Forward;
    LastRight=Right;
    if (Aboard)
        if (auto* Kit=Walker->FindComponentByClass<UFieldCamera>(); Kit && Kit->CameraPhase()!=0) Kit->Interrupt();
    if (Driftwood::ProofControls() && !Aboard && GetWorld()->GetTimeSeconds()>=NextPrompt)
    {
        NextPrompt=GetWorld()->GetTimeSeconds()+4.;
        if (auto* Boat=Driftwood::Find<ADugout>(GetWorld()); Boat && Boat->CanBoard(Walker))
            Driftwood::Hint(PC,FString::Printf(TEXT("%s    Board the cedar canoe"),*PC->KeyLabel(EKeys::U)));
    }
    // A field device at the bow owns its arrows before the paddler.
    if (Aboard && !Driftwood::ProofControls() &&
        (PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::Right) ||
         PC->WasInputKeyJustPressed(EKeys::Up) || EarlyTap.armed) && FFieldDevices::Read(*PC).Relevant)
    {
        EarlyTap.cancel();
        Offered={};
        return;
    }
    const bool Back=(Fresh&Reverse)!=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Review && (PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::Right)))
        UE_LOG(LogTemp,Display,TEXT("RIVER_PULL held=%d blocked=%d back=%d"),int(Held),int(ToolKeys),int(Back));
#endif
    auto Press=[PC](FKey Key) { return PC->WasInputKeyJustPressed(Key); };
    if (Aboard && Press(EKeys::Delete)) { Offered={}; TryTarget(Mounted,Action::Recover); }
    else if (Offered.Held && FinishOffer()) return;
    else if (Driftwood::ProofControls() && Press(EKeys::U)) TryTarget(Aboard ? Mounted:Driftwood::Find<ADugout>(GetWorld()),Action::BoardOrLeave);
    else if (!Aboard) return;
    else if (Press(EKeys::Left)) Pull(Mounted,Walker,Back ? Action::BackPort:Action::Port);
    else if (Press(EKeys::Right)) Pull(Mounted,Walker,Back ? Action::BackStarboard:Action::Starboard);
    else if (Press(EKeys::Up)) Pull(Mounted,Walker,Action::Brace);
    else if (Press(EKeys::NumPadZero)) TryTarget(Mounted,Action::Hoist);
    else if (Press(EKeys::NumPadSeven)) TryTarget(Mounted,Action::TrimLeft);
    else if (Press(EKeys::NumPadNine)) TryTarget(Mounted,Action::TrimRight);
    else if (Press(EKeys::NumPadFour)) TryTarget(Mounted,Action::HelmLeft);
    else if (Press(EKeys::NumPadSix)) TryTarget(Mounted,Action::HelmRight);
    else if (Press(EKeys::NumPadFive)) TryTarget(Mounted,Action::Centre);
    else ResumePull(Mounted,Walker);
}
