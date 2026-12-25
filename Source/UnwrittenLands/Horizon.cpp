#include "Horizon.h"
#include "LanternHollow.h"
#include "Kestrel/KestrelPractice.h"
#include "Components/InputComponent.h"
#include "Character/ExplorerCrouch.h"
#include "Engineering/WindwardWorkshop.h"
#include "Homestead/Homestead.h"
#include "Camera/FreeGazeCamera.h"
#include "Equipment/FieldCamera.h"
#include "UI/WayfinderHUD.h"
#include "Character/ExplorerFraming.h"
#include "Character/ExplorerGear.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "Engine/Engine.h"
#include "Components/VolumetricCloudComponent.h"
#endif
#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
AIsland* FindIsland(UWorld* World)
{
    TActorIterator<AIsland> It(World);
    return It ? *It : nullptr;
}
}

AHorizonMode::AHorizonMode()
{
    static ConstructorHelpers::FClassFinder<ACharacter> Walker(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
    DefaultPawnClass = Walker.Class;
    PlayerControllerClass = AHorizonController::StaticClass();
    HUDClass = AWayfinderHUD::StaticClass();
}

void AHorizonMode::HandleStartingNewPlayer_Implementation(APlayerController* Player)
{
    Admit(Cast<AHorizonController>(Player));
}

void AHorizonMode::StartPlay()
{
    Super::StartPlay();
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        Admit(Cast<AHorizonController>(It->Get()));
}

void AHorizonMode::Admit(AHorizonController* Player)
{
    if (!Player || Player->GetPawn() || (!Player->IsLocalController() && !Player->ClientReady)) return;
    if (LanternHollow::Visiting(GetWorld()))
    {
        if (!GetWorld()->HasBegunPlay()) return;
        RestartPlayer(Player);
        if (APawn* Visitor=Player->GetPawn()) ExplorerArrival::Fit(Visitor);
        else UE_LOG(LogTemp,Error,TEXT("Lantern Hollow needs a clear PlayerStart"));
        return;
    }
    AIsland* Island = FindIsland(GetWorld());
    if (!Island || !Island->Ready) return;
    for (int32 i=0; i<8; ++i)
    {
        FVector Location;
        if (!Island->Landing(Location,i)) continue;
        const FRotator LandingFacing(0,Island->StudioWorld?Island->StudioArrivalYaw():0.,0);
        RestartPlayerAtTransform(Player,FTransform(LandingFacing,Location));
        if(Island->StudioWorld&&Player->GetPawn())Player->SetControlRotation(LandingFacing);
        if (Player->GetPawn()) return;
    }
    UE_LOG(LogTemp, Error, TEXT("Genesis could not find a clear landing"));
}

AHorizonController::AHorizonController()
{
    CreateDefaultSubobject<UHomeBuilder>(TEXT("HomeBuilder"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> Move(TEXT("/Game/Input/IMC_Default.IMC_Default"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> Look(TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
    Mappings.Add(Move.Object);
    Mappings.Add(Look.Object);
}

void AHorizonController::BeginPlay()
{
    Super::BeginPlay();
    if (GetLocalPlayer()) LoadLocalKeys();
    if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        for (const auto& Mapping : Mappings)
            if (Mapping) Input->AddMappingContext(Mapping,0);
}

void AHorizonController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::C, IE_Pressed, this, &AHorizonController::ToggleStance);
    InputComponent->BindKey(EKeys::V, IE_Released, this, &AHorizonController::ToggleView);
    InputComponent->BindKey(EKeys::P, IE_Released, this, &AHorizonController::ToggleCleanView);
    InputComponent->BindKey(EKeys::O, IE_Released, this, &AHorizonController::Photograph);
    InputComponent->BindKey(EKeys::Period, IE_Released, this, &AHorizonController::NextReferenceView);
    InputComponent->BindKey(EKeys::Comma, IE_Released, this, &AHorizonController::ToggleCrosswind);
    if (FParse::Param(FCommandLine::Get(),TEXT("FiveFaces")) || FParse::Param(FCommandLine::Get(),TEXT("FaceControls")))
    {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for (int32 Index=0;Index<5;++Index)
        {
            FInputKeyBinding Binding(FInputChord(Keys[Index]),IE_Released);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&AHorizonController::ChooseFace,Index);
            InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        for (const float Step : {-2.f,2.f})
        {
            FInputKeyBinding Binding(FInputChord(Step<0.f ? EKeys::LeftBracket : EKeys::RightBracket),IE_Released);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&AHorizonController::AdjustFaceWind,Step);
            InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
    }
    InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AHorizonController::ShowControls);
    InputComponent->BindKey(EKeys::T, IE_Released, this, &AHorizonController::ChangeLight);
    InputComponent->BindKey(EKeys::Y, IE_Released, this, &AHorizonController::ChangeWind);
    InputComponent->BindKey(EKeys::R, IE_Released, this, &AHorizonController::CycleRain);
    InputComponent->BindKey(EKeys::J, IE_Released, this, &AHorizonController::ToggleGusts);
    InputComponent->BindKey(EKeys::Zero, IE_Released, this, &AHorizonController::CycleQuality);
    InputComponent->BindKey(EKeys::N, IE_Pressed, this, &AHorizonController::NewIsland);
    InputComponent->BindKey(EKeys::K, IE_Pressed, this, &AHorizonController::SaveWaymark);
    InputComponent->BindKey(EKeys::L, IE_Pressed, this, &AHorizonController::ContinueWalk);
    InputComponent->BindKey(EKeys::F5, IE_Pressed, this, &AHorizonController::EarlierWalk);
    InputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AHorizonController::StartSprint);
    InputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AHorizonController::StopSprint);
}

void AHorizonController::ChooseFace(int32 Slot)
{
    // A duplicated release must not restart a weather transition. Allow
    // another profile immediately, or the same key again next frame.
    if (LastFaceInput==GFrameCounter && LastFaceSlot==Slot) return;
    LastFaceInput=GFrameCounter;
    LastFaceSlot=Slot;
    if (!HasAuthority()) { Notify(TEXT("The host controls weather.")); return; }
    if (auto* Island=FindIsland(GetWorld()); Island && Island->SelectFace(Slot))
        Notify(FString::Printf(TEXT("%s  Â·  %.1f m/s\n%s  Calm or restore     %s / %s  Adjust wind"),
            *Island->Faces[Slot].Title,Island->FaceWindTarget(),*KeyLabel(EKeys::Y),
            *KeyLabel(EKeys::LeftBracket),*KeyLabel(EKeys::RightBracket)));
}

void AHorizonController::ChangeLight()
{
    if (LastDaylightInput==GFrameCounter) return;
    LastDaylightInput=GFrameCounter;
    if (!HasAuthority()) { Notify(TEXT("The host controls daylight.")); return; }
    AIsland* Island=FindIsland(GetWorld());
    if (Island && Island->HasFace()) { Notify(TEXT("Choose a weather profile in Developer.")); return; }
    if (!Island || !Island->ReverseDaylight()) Notify(TEXT("No movable sun on this map."));
    else Notify(FString::Printf(TEXT("Daylight shifting\nPress %s to reverse."),*KeyLabel(EKeys::T)));
}

void AHorizonController::ToggleGusts()
{
    if (auto* Overlay=Cast<AWaymarkHUD>(GetHUD()))
    {
        Overlay->ShowGusts=!Overlay->ShowGusts;
        if (Overlay->ShowGusts) Overlay->CleanView=false;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GUSTS visible=%d"),Overlay->ShowGusts);
    }
}

void AHorizonController::CycleRain()
{
    if (!HasAuthority()) { Notify(TEXT("The host controls rain.")); return; }
    if (AIsland* Island=FindIsland(GetWorld()))
    {
        const float Goal=Island->RainTarget();
        const float Amount=Goal<.1f ? .52f : Goal<.8f ? 1.f : 0.f;
        if (Island->SetRainIntensity(Amount))
            Notify(FString::Printf(TEXT("%s\n%s   %s"),Amount<=0.f ? TEXT("Clearing") :
                Amount<1.f ? TEXT("Showers") : TEXT("Heavy rain"),*KeyLabel(EKeys::R),
                Amount<=0.f ? TEXT("Start showers") : Amount<1.f ? TEXT("Heavy rain") : TEXT("Clear the sky")));
    }
}

void AHorizonController::ChangeWind()
{
    if (LastWindInput==GFrameCounter) return;
    LastWindInput=GFrameCounter;
    if (!HasAuthority()) { Notify(TEXT("The host controls the wind.")); return; }
    if (auto* Active=FindIsland(GetWorld()); Active && Active->HasFace()) { AdjustFaceWind(0.f); return; }
    if (AIsland* Island=FindIsland(GetWorld()))
        Notify(FString::Printf(TEXT("%s\n%s  Gust display     %s  Reverse"),
            Island->TurnWind() ? TEXT("Wind rising") : TEXT("Wind easing"),*KeyLabel(EKeys::J),*KeyLabel(EKeys::Y)));
}

void AHorizonController::AdjustFaceWind(float Step)
{
    if (!HasAuthority()) { Notify(TEXT("The host controls the wind.")); return; }
    AIsland* Island=FindIsland(GetWorld());
    if (!Island || !Island->HasFace()) { Notify(TEXT("Choose a weather profile first.")); return; }
    const float Target=Island->FaceWindTarget();
    const float Desired=Step!=0.f ? Target+Step : (Target>.001f ? 0.f : Island->DefaultFaceWind());
    if (Island->SetFaceWind(Desired))
        Notify(FString::Printf(TEXT("Wind target  Â·  %.1f m/s\n%s / %s  Adjust     %s  Calm or restore"),
            Island->FaceWindTarget(),*KeyLabel(EKeys::LeftBracket),*KeyLabel(EKeys::RightBracket),*KeyLabel(EKeys::Y)));
    else Notify(TEXT("Set a wind direction on the island first."));
}

void AHorizonController::RestoreQuality()
{
    if (OriginalQuality.IsSet())
    {
        auto Restored=OriginalQuality.GetValue();
        Restored.ResolutionQuality=Scalability::GetQualityLevels().ResolutionQuality;
        Scalability::SetQualityLevels(Restored);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GRAPHICS restored shadows=%d"),Scalability::GetQualityLevels().ShadowQuality);
        OriginalQuality.Reset();
        Preset=-1;
    }
}

void AHorizonController::CycleQuality()
{
    if (!IsLocalController() || LastQualityInput==GFrameCounter) return;
#if WITH_EDITOR
    // Shared PIE windows use one renderer. Keep a single owner of its snapshot.
    if (GetWorld()->WorldType==EWorldType::PIE && GetNetMode()==NM_Client && GEngine)
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
            if (Context.WorldType==EWorldType::PIE && Context.World() && Context.World()->GetNetMode()==NM_ListenServer)
                if (auto* Host=Cast<AHorizonController>(Context.World()->GetFirstPlayerController()); Host && Host->IsLocalController())
                    return Host->CycleQuality();
#endif
    ApplyQuality(Preset+1,false);
}

void AHorizonController::ApplyQuality(int32 Level, bool CapOnly)
{
    LastQualityInput=GFrameCounter;
    if (!OriginalQuality.IsSet()) OriginalQuality=Scalability::GetQualityLevels();
    Preset=Level;
    if (Preset>=3)
    {
        RestoreQuality();
        Notify(TEXT("Graphics restored"));
        return;
    }
    auto Levels=OriginalQuality.GetValue();
    Levels.ResolutionQuality=Scalability::GetQualityLevels().ResolutionQuality;
    // Preserve render scale and texture pool. Only change scene effects.
    const auto Target=[=](int32 CurrentLevel) { return CapOnly ? FMath::Min(CurrentLevel,Level+1) : Level+1; };
    Levels.SetShadowQuality(Target(Levels.ShadowQuality));
    Levels.SetPostProcessQuality(Target(Levels.PostProcessQuality));
    Levels.SetEffectsQuality(Target(Levels.EffectsQuality));
    Levels.SetReflectionQuality(Target(Levels.ReflectionQuality));
    Levels.SetGlobalIlluminationQuality(Target(Levels.GlobalIlluminationQuality));
    Scalability::SetQualityLevels(Levels);
    static const TCHAR* Names[]={TEXT("Performance"),TEXT("Balanced"),TEXT("High")};
    Notify(FString::Printf(TEXT("Graphics  Â·  %s\n%s   Next preset"),Names[Preset],*KeyLabel(EKeys::Zero)));
}

void AHorizonController::PlayerTick(float Delta)
{
    Super::PlayerTick(Delta);
    if (CoveDestination && !IsPaused()) FinishCove();
    if (!HasAuthority() && IsLocalController() && !SentReady)
    {
        if (AIsland* Island = FindIsland(GetWorld()); Island && Island->Ready && Island->WorldId.IsValid())
        {
            SentReady = true;
            ServerReady(Island->WorldId,Island->AuthoredRevision,Island->Digest);
        }
    }
    ACharacter* Walker = GetCharacter();
    if (WoodlandInputTarget.IsValid() && MeadowLandingFrame!=GFrameCounter)
    {
        const auto* Land=FindIsland(GetWorld());
        const auto* Hud=Cast<AWayfinderHUD>(GetHUD());
        if (!Land || Land->WorldId!=WoodlandInputTarget || CoveDestination || !Walker)
            WoodlandInputTarget.Invalidate();
        else if (Land->Ready && IsLocalController() && !IsPaused() && Hud && !Hud->IsFieldMenuOpen() &&
            Walker==GetViewTarget() && Walker->InputEnabled() && !IsMoveInputIgnored() &&
            Walker->GetCharacterMovement() && Walker->GetCharacterMovement()->IsMovingOnGround())
        {
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_INPUT id=%s restore=%d elapsed_ms=%.3f frame=%llu"),
                *WoodlandInputTarget.ToString(EGuidFormats::Digits),int(WoodlandRestoring),1000.*(FPlatformTime::Seconds()-WoodlandRequestTime),
                static_cast<unsigned long long>(GFrameCounter));
            WoodlandInputTarget.Invalidate();
        }
    }
    if (Walker && IsLocalController()) Listen(Walker,Delta);
    if (!Walker) return;
    if (Walker == Current.Get())
    {
        const bool LocalCamera=Camera.IsValid() && IsLocalController();
        const auto* Kit=LocalCamera && FieldTrial() ? Walker->FindComponentByClass<UFieldCamera>() : nullptr;
        const bool Inspect=LocalCamera && !GrappleInHand() && (!Kit || !Kit->ConsumesInspect()) && IsInputKeyDown(EKeys::RightMouseButton);
        if (LocalCamera && UFreeGazeLocal::TrialEnabled() && Boom.IsValid())
        {
            if (auto* Gaze=UFreeGazeCamera::Find(this))
            {
                // Leave the walking camera at base FOV throughout a reference
                // shot. Applying RMB there would double the zoom on return.
                if (Walker!=GetViewTarget()) return;
                // The coordinator ignores ordinary inspection during an accepted override.
                // Temporary flight framing uses the existing camera owner and
                // respects first-person/inspect mode and ordinary user settings.
                const auto* Wing=Walker->FindComponentByClass<UKestrelPractice>();
                const float FlightView=(!FirstPerson&&Wing&&Wing->Armed())?float(Kestrel::Smooth01(Wing->VisualFraction())):0.f;
                const float FlightDistance=FMath::Lerp(FollowDistance,FMath::Max(FollowDistance,590.f),FlightView);
                const FVector FlightOffset=CameraOffset+FVector(0,0,80.*FlightView);
                Gaze->SubmitBase(Walker,FirstPerson,FlightDistance,FlightOffset,OriginalFov,
                    Inspect ? FMath::Min(OriginalFov,InspectFov) : OriginalFov);
#if UE_BUILD_DEVELOPMENT
                static bool Reported=false;
                if (!Reported && Kit && Kit->HasBegunPlay() &&
                    (!WITH_EDITOR || FParse::Param(FCommandLine::Get(),TEXT("WildsAudit"))))
                {
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_DISCOVERY gaze=active field=ready"));
                    Reported=true;
                }
#endif
                return;
            }
        }
        // First-person clothing follows only the local walk camera. The
        // third-person arm and Wayfinder's lens remain independently authored.
        if (FirstPerson && IsLocalController() && Boom.IsValid())
        {
            if (GetViewTarget()==Walker)
            {
                if (auto* View=ULocalPlayer::GetSubsystem<UExplorerFraming>(GetLocalPlayer()))
                    Boom->SocketOffset=View->Follow(Walker,FollowDistance,CameraOffset,true,Delta).SocketOffset;
            }
            else if (auto* Gear=Walker->FindComponentByClass<UExplorerGear>())
                Gear->ShowNearBody(false);
        }
        if (LocalCamera)
        {
            const float Goal=Inspect ? FMath::Min(OriginalFov,InspectFov) : OriginalFov;
            const float Previous=Camera->FieldOfView;
            if (!FMath::IsNearlyEqual(Goal,Previous))
            {
                const float Next=FMath::Lerp(Previous,Goal,1.f-FMath::Exp(-Delta*11.f));
                Camera->SetFieldOfView(FMath::Abs(Next-Goal)<.05f ? Goal : Next);
            }
        }
        return;
    }
    Current = Walker;
    ApplySpeed(Sprinting);
    if (!IsLocalController()) return;
#if WITH_EDITOR
    // A second view at Epic can overwhelm the GPU. Apply on host possession,
    // before the client finishes loading its scene in this editor process.
    if (GetWorld()->WorldType==EWorldType::PIE && GetNetMode()==NM_ListenServer && GEngine &&
        Scalability::GetQualityLevels().ShadowQuality>2 && !FParse::Param(FCommandLine::Get(),TEXT("KeepPIEQuality")))
    {
        bool Shared=false;
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
            Shared |= Context.WorldType==EWorldType::PIE && Context.World()!=GetWorld();
        if (Shared && LastQualityInput==MAX_uint64)
            for (TActorIterator<AVolumetricCloud> It(GetWorld()); It; ++It)
                if (It->ActorHasTag(TEXT("WindwardCloud")) && !It->ActorHasTag(TEXT("KeepPIEQuality")))
                {
                    ApplyQuality(1,true);
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_GRAPHICS shared PIE Balanced shadows=%d"),Scalability::GetQualityLevels().ShadowQuality);
                    break;
                }
    }
#endif
    Camera = Walker->FindComponentByClass<UCameraComponent>();
    Boom = Walker->FindComponentByClass<USpringArmComponent>();
    if (Camera.IsValid() && Boom.IsValid())
    {
        CameraOffset = Boom->SocketOffset;
        OriginalFov = Camera->FieldOfView;
        Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
        Camera->PostProcessSettings.MotionBlurAmount = MotionBlur;
        Camera->PostProcessSettings.bOverride_MotionBlurMax = true;
        Camera->PostProcessSettings.MotionBlurMax = 2.f;
        Boom->TargetArmLength = FollowDistance;
        FirstPerson = false;
    }
}

void AHorizonController::ServerReady_Implementation(FGuid Identity, int32 Revision, uint32 RecipeDigest)
{
    if (ClientReady) return;
    AIsland* Island = FindIsland(GetWorld());
    if (!Island || !Island->Ready || !Identity.IsValid() || Island->WorldId!=Identity ||
        Island->AuthoredRevision!=Revision || Island->Digest != RecipeDigest)
    {
        ClientMessage(TEXT("Island version mismatch. Rejoin using the host's build."));
        return;
    }
    ClientReady = true;
    UE_LOG(LogTemp,Display,TEXT("GENESIS_JOIN matched revision=%d digest=%08x"),Revision,RecipeDigest);
    if (auto* Mode = GetWorld()->GetAuthGameMode<AHorizonMode>()) Mode->Admit(this);
}

bool AHorizonController::IsProvinceVisit(const ACharacter* Visitor) const
{
    const auto* Host=ProvinceHost.Get();
    return Host && Visitor && Visitor==GetCharacter() && Visitor==ProvinceWalker.Get() &&
        Host->GetWorld()==GetWorld() && Host->ActorHasTag(TEXT("WayfinderTerrainSurvey")) &&
        Visitor->ActorHasTag(TEXT("WayfinderTerrainSurvey")) && GetNetMode()==NM_Standalone && IsLocalController();
}

void AHorizonController::OnUnPossess()
{
    ExplorerCrouch::Cancel(GetCharacter());
    Super::OnUnPossess();
}

void AHorizonController::ToggleStance()
{
    if (StanceHeld) return;
    StanceHeld=true;
    auto* Walker=GetCharacter();
    if (!IsLocalController() || !Walker || Walker!=GetViewTarget() || !Walker->InputEnabled() ||
        IsPaused() || IsMoveInputIgnored() || CoveDestination || IsProvinceVisit(Walker) ||
        Walker->GetAttachParentActor() || IsRefittingReel()) return;
    if (const auto* UI=Cast<AWayfinderHUD>(GetHUD()); UI && (UI->IsFieldMenuOpen() ||
        UI->IsGestureWheelOpen() || UI->ConstructionActive() || UI->DeviceActive())) return;
    if (const auto* Bench=GetWorld()->GetSubsystem<UWindwardWorkshop>(); Bench && Bench->OwnsView(*this)) return;
    if (ExplorerCrouch::Toggle(Walker) && Sprinting) StopSprint();
}

void AHorizonController::ToggleView()
{
    if (LastViewInput==GFrameCounter) return;
    LastViewInput=GFrameCounter;
    if (!IsLocalController() || !Current.IsValid() || !Camera.IsValid() || !Boom.IsValid()) return;
    FirstPerson = !FirstPerson;
    if (auto* Gaze=UFreeGazeCamera::Find(this))
    {
        Gaze->SubmitBase(Current.Get(),FirstPerson,FollowDistance,CameraOffset,OriginalFov,OriginalFov);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_VIEW first=%d pawn=%s"), FirstPerson, *Current->GetName());
        return;
    }
    Boom->TargetArmLength = FirstPerson ? 0 : FollowDistance;
    Boom->SocketOffset = FirstPerson ? FVector(0,0,64) : CameraOffset;
    Current->GetMesh()->SetOwnerNoSee(FirstPerson);
    if (!FirstPerson)
        if (auto* Gear=Current->FindComponentByClass<UExplorerGear>()) Gear->ShowNearBody(false);
    UE_LOG(LogTemp, Display, TEXT("GENESIS_VIEW first=%d pawn=%s"), FirstPerson, *Current->GetName());
}

void AHorizonController::ApplySpeed(bool bSprint)
{
    Sprinting = bSprint;
    if (GetCharacter()) GetCharacter()->GetCharacterMovement()->MaxWalkSpeed = bSprint ? SprintSpeed : WalkSpeed;
}

void AHorizonController::StartSprint()
{
    if (ExplorerCrouch::Lowered(GetCharacter()))
    {
        if (!IsLocalController() || IsPaused() || IsMoveInputIgnored() ||
            GetCharacter()!=GetViewTarget() || !GetCharacter()->InputEnabled()) return;
        ExplorerCrouch::Cancel(GetCharacter());
    }
    ApplySpeed(true);
    if (!HasAuthority()) ServerSprint(true);
}
void AHorizonController::StopSprint() { ApplySpeed(false); if (!HasAuthority()) ServerSprint(false); }
void AHorizonController::ServerSprint_Implementation(bool bSprint) { ApplySpeed(bSprint); }
