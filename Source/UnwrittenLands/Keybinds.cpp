#include "Horizon.h"
#include "Kestrel/KestrelPractice.h"
#include "Quartermaster/QuartermasterPracticeBank.h"
#include "UObject/Package.h"
#include "Character/ExplorerCrouch.h"
#include "DiscoveryMode.h"
#include "UI/WayfinderHUD.h"
#include "WildwoodStudio/StudioRoute.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/FreeGazeCamera.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/Character.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#endif
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
bool HasGazeBindings()
{
    return UFreeGazeLocal::TrialEnabled();
}

#if WITH_EDITOR
bool DiscoveryAudit(const UWorld* World)
{
    return World && World->WorldType==EWorldType::PIE && World->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        FParse::Param(FCommandLine::Get(),TEXT("DiscoveryKeys"));
}
#endif
}

bool AHorizonController::FieldTrial()
{
#if !UE_BUILD_SHIPPING
    return HasGazeBindings() && Unwritten::Discovery::Current().Field;
#else
    return false;
#endif
}

static const TArray<FExplorerKey>& StockBindings()
{
    static const TArray<FExplorerKey> Keys={
        {EKeys::W,TEXT("Forward"),TEXT("Travel")},
        {EKeys::S,TEXT("Backward"),TEXT("Travel")},
        {EKeys::A,TEXT("Left"),TEXT("Travel")},
        {EKeys::D,TEXT("Right"),TEXT("Travel")},
        {EKeys::LeftShift,TEXT("Sprint"),TEXT("Travel")},
        {EKeys::SpaceBar,TEXT("Jump"),TEXT("Travel")},
        {EKeys::F3,TEXT("Equip or stow glider"),TEXT("Glider")},
        {EKeys::F4,TEXT("Deploy / fold glider"),TEXT("Glider")},
        {EKeys::C,TEXT("Toggle crouch"),TEXT("Travel")},
        {EKeys::G,TEXT("Field actions"),TEXT("Travel")},
        {EKeys::V,TEXT("Perspective"),TEXT("View")},
        {EKeys::RightMouseButton,TEXT("Inspect"),TEXT("View")},
        {EKeys::O,TEXT("Photograph"),TEXT("View")},
        {EKeys::P,TEXT("Clean view"),TEXT("View")},
        {EKeys::H,TEXT("Field guide"),TEXT("View")},
        {EKeys::J,TEXT("Gust display"),TEXT("View")},
        {EKeys::Zero,TEXT("Quick graphics"),TEXT("View")},
        {EKeys::K,TEXT("Save here"),TEXT("Journeys")},
        {EKeys::L,TEXT("Continue latest"),TEXT("Journeys")},
        {EKeys::F5,TEXT("Earlier waymark"),TEXT("Journeys")},
        {EKeys::N,TEXT("New island"),TEXT("Journeys")},
        {EKeys::T,TEXT("Daylight"),TEXT("Environment")},
        {EKeys::Y,TEXT("Wind"),TEXT("Environment")},
        {EKeys::R,TEXT("Rain"),TEXT("Environment")},
        {EKeys::LeftBracket,TEXT("Ease wind"),TEXT("Environment")},
        {EKeys::RightBracket,TEXT("Raise wind"),TEXT("Environment")},
        {EKeys::Comma,TEXT("Crosswind view"),TEXT("Environment")},
        {EKeys::Period,TEXT("Next view"),TEXT("Environment")},
        {EKeys::One,TEXT("Morning Stillness"),TEXT("Five Faces")},
        {EKeys::Two,TEXT("Golden Coast"),TEXT("Five Faces")},
        {EKeys::Three,TEXT("Passing Squall"),TEXT("Five Faces")},
        {EKeys::Four,TEXT("Ocean Tempest"),TEXT("Five Faces")},
        {EKeys::Five,TEXT("Moonlit Waters"),TEXT("Five Faces")},
        {EKeys::E,TEXT("Interact"),TEXT("Engineering")},
        {EKeys::Eight,TEXT("Place device"),TEXT("Engineering")},
        {EKeys::Left,TEXT("Previous / shorten wire"),TEXT("Engineering")},
        {EKeys::Right,TEXT("Next / lengthen wire"),TEXT("Engineering")},
        {EKeys::Up,TEXT("Rotate left"),TEXT("Engineering")},
        {EKeys::Down,TEXT("Rotate right"),TEXT("Engineering")},
        {EKeys::Nine,TEXT("Move device"),TEXT("Engineering")},
        {EKeys::U,TEXT("Wire / disconnect"),TEXT("Engineering")},
        {EKeys::Slash,TEXT("Cancel placement"),TEXT("Engineering")},
    };
    return Keys;
}

const TArray<FExplorerKey>& AHorizonController::Bindings()
{
    if (!HasGazeBindings()) return StockBindings();
    static const TArray<FExplorerKey> Trial=[]{
        auto Rows=StockBindings();
        const int32 Index=Rows.IndexOfByPredicate([](const FExplorerKey& Row){return Row.Original==EKeys::V;});
        Rows.Insert(FExplorerKey{EKeys::LeftAlt,TEXT("Free look (hold)"),TEXT("View")},Index+1);
        if (FieldTrial())
        {
            Rows.Add({EKeys::B,TEXT("Equip or stow"),TEXT("Field camera")});
            Rows.Add({EKeys::LeftMouseButton,TEXT("Shutter"),TEXT("Field camera")});
            Rows.Add({EKeys::F,TEXT("Autofocus"),TEXT("Field camera")});
            Rows.Add({EKeys::Z,TEXT("Focus nearer"),TEXT("Field camera")});
            Rows.Add({EKeys::X,TEXT("Focus farther"),TEXT("Field camera")});
            Rows.Add({EKeys::Tab,TEXT("Finder guides"),TEXT("Field camera")});
            Rows.Add({EKeys::Insert,TEXT("Composition grid"),TEXT("Field camera")});
            Rows.Add({EKeys::PageUp,TEXT("Last photograph"),TEXT("Field camera")});
            Rows.Add({EKeys::I,TEXT("Histogram / detail"),TEXT("Field camera")});
            Rows.Add({EKeys::Home,TEXT("Reset lens"),TEXT("Field camera")});
            Rows.Add({EKeys::End,TEXT("White balance"),TEXT("Field camera")});
            Rows.Add({EKeys::M,TEXT("Shutter sound"),TEXT("Field camera")});
            if (GrappleTrial())
            {
                Rows.Add({EKeys::Six,TEXT("Draw or stow"),TEXT("Grapple")});
                Rows.Add({EKeys::Seven,TEXT("Release line"),TEXT("Grapple")});
            }
        }
        return Rows;
    }();
    return Trial;
}

namespace
{
bool AllowedBinding(const FKey& Key)
{
    // Keep system shortcuts, console, menu navigation and recovery independent.
    const FString Name=Key.ToString();
    return Key.IsValid() && ((Name.Len()==1 && Name[0]>='A' && Name[0]<='Z') ||
        Key==EKeys::F3 || Key==EKeys::F4 || Key==EKeys::F5 || Key==EKeys::LeftShift || Key==EKeys::RightShift || Key==EKeys::SpaceBar ||
        (HasGazeBindings() && Key==EKeys::LeftAlt) ||
        (AHorizonController::FieldTrial() && (Key==EKeys::LeftMouseButton || Key==EKeys::Tab ||
            Key==EKeys::Insert || Key==EKeys::Home || Key==EKeys::End || Key==EKeys::PageUp)) ||
        Key==EKeys::RightMouseButton || Key==EKeys::MiddleMouseButton ||
        Key==EKeys::ThumbMouseButton || Key==EKeys::ThumbMouseButton2 ||
        Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Left || Key==EKeys::Right ||
        Key==EKeys::LeftBracket || Key==EKeys::RightBracket || Key==EKeys::Comma ||
        Key==EKeys::Period || Key==EKeys::Slash || Key==EKeys::Semicolon ||
        Key==EKeys::Zero || Key==EKeys::One || Key==EKeys::Two || Key==EKeys::Three ||
        Key==EKeys::Four || Key==EKeys::Five || Key==EKeys::Six || Key==EKeys::Seven ||
        Key==EKeys::Eight || Key==EKeys::Nine);
}
}

FString AHorizonController::BindingFile() const
{
    const ULocalPlayer* Local=GetLocalPlayer();
    if (!Local || !GetWorld() || Local->GetLocalPlayerIndex()<0) return {};
    FString Folder=GetWorld()->WorldType==EWorldType::PIE
        ? FString::Printf(TEXT("BindingTest/%d"),GetWorld()->GetPackage()->GetPIEInstanceID()) : TEXT("Preferences");
#if WITH_EDITOR
    if (DiscoveryAudit(GetWorld()))
    {
        static const FString Run=FGuid::NewGuid().ToString();
        Folder=Folder/TEXT("Discovery")/Run;
    }
#endif
    // A trial swap may move an existing action onto Alt. Never save that
    // extra row to a profile read by the stock camera or older packages.
    if (GrappleTrial()) return FPaths::ProjectSavedDir()/Folder/FString::Printf(
        TEXT("Keys-%d-FieldCamera2-Grapple-Devices-Crouch.ini"),Local->GetLocalPlayerIndex());
    return FPaths::ProjectSavedDir()/Folder/FString::Printf(TEXT("Keys-%d%s-Actions-Devices-Crouch.ini"),
        Local->GetLocalPlayerIndex(),FieldTrial() ? TEXT("-FieldCamera2") : HasGazeBindings() ? TEXT("-FreeGaze") : TEXT(""));
}

namespace
{
enum class EKeySource { Current, BeforeCrouch, DevicesOnly, Stock, Gaze, FieldV1, FieldV2, BeforeGrapple, BeforeDevices };

bool ReadBindings(const TArray<FString>& Lines,EKeySource Source,TMap<FKey,FKey>& Out)
{
    const auto& Rows=AHorizonController::Bindings();
    // 145 already has the current action names and devices, but 6/7 could be rebound.
    const bool Migrating=Source!=EKeySource::Current;
    const bool LegacyActions=Migrating && Source!=EKeySource::BeforeCrouch && Source!=EKeySource::DevicesOnly;
    const auto Known=[&](FKey Key)
    {
        if (Migrating)
        {
            if (Key==EKeys::F5) return false;
            if (Key==EKeys::B) return true; // Earlier waymark in all previous profiles
            if (Key==EKeys::C) return AHorizonController::FieldTrial() &&
                Source!=EKeySource::Gaze && Source!=EKeySource::Stock;
        }
        if (Source==EKeySource::DevicesOnly && (Key==EKeys::Six || Key==EKeys::Seven)) return false;
        if (LegacyActions)
        {
            if (Key==EKeys::E || Key==EKeys::Eight || Key==EKeys::Nine || Key==EKeys::U || Key==EKeys::Slash ||
                Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Left || Key==EKeys::Right) return false;
            if (Source!=EKeySource::BeforeDevices && (Key==EKeys::Six || Key==EKeys::Seven)) return false;
            if (Source!=EKeySource::BeforeDevices && Source!=EKeySource::BeforeGrapple && Key==EKeys::G) return false;
        }
        if (Source==EKeySource::Gaze && Key==EKeys::LeftAlt) return true;
        if (Source==EKeySource::FieldV1 && (Key==EKeys::I || Key==EKeys::PageUp)) return false;
        const auto& Existing=(!LegacyActions || Source==EKeySource::BeforeDevices || Source==EKeySource::BeforeGrapple || Source==EKeySource::FieldV2 || Source==EKeySource::FieldV1) ? Rows : StockBindings();
        return Existing.ContainsByPredicate([&](const FExplorerKey& Row){return Row.Original==Key;});
    };
    TMap<FKey,FKey> Candidate;
    TSet<FKey> Seen;
    for (const auto& Line : Lines)
    {
        FString A,B;
        if (!Line.Split(TEXT("="),&A,&B)) return false;
        const FKey Saved{FName(*A)}, Physical{FName(*B)};
        // Translate the action column only. Leave custom physical keys intact.
        if (LegacyActions && Saved==EKeys::Zero) return false;
        const FKey Prior=!LegacyActions ? Saved :
            Saved==EKeys::E ? EKeys::G : Saved==EKeys::G ? EKeys::Zero : Saved;
        if (!Known(Prior) || (Migrating && Physical==EKeys::F5)) return false;
        // Remap only saved action names. A manually chosen physical button
        // still invokes the same action. An untouched profile gets new defaults.
        const FKey Original=!Migrating ? Prior :
            Prior==EKeys::B ? EKeys::F5 : Prior==EKeys::C ? EKeys::B : Prior;
        if (Candidate.Contains(Physical) || Seen.Contains(Original) || !AllowedBinding(Physical)) return false;
        Seen.Add(Original);
        Candidate.Add(Physical,Original);
    }
    // Reject a broken legacy swap before assigning vacated buttons to
    // the new defaults. Both former actions must still have a home.
    if (Migrating && ((Candidate.Contains(EKeys::B) && !Seen.Contains(EKeys::F5)) ||
        (Known(EKeys::C) && Candidate.Contains(EKeys::C) && !Seen.Contains(EKeys::B)))) return false;
    for (const auto& Row : Rows)
    {
        if (Seen.Contains(Row.Original) || !Candidate.Contains(Row.Original)) continue;
        const bool Relocated=LegacyActions && (Row.Original==EKeys::G || Row.Original==EKeys::Zero);
        const bool Moved=Migrating && (Row.Original==EKeys::C || Row.Original==EKeys::B);
        if (!Moved && !Relocated && Known(Row.Original)) return false;
        // Walk the one-to-one chain to the vacated physical key. No cycle
        // can contain this unseen original.
        FKey Free=Row.Original;
        while (const FKey* Next=Candidate.Find(Free)) Free=*Next;
        Candidate.Add(Free,Row.Original);
    }
    Out=MoveTemp(Candidate);
    return true;
}
}

void AHorizonController::LoadLocalKeys()
{
    FString Path=BindingFile();
    if (Path.IsEmpty()) return;
    EKeySource Source=EKeySource::Current;
    if (!IFileManager::Get().FileExists(*Path))
    {
        Path.RemoveFromEnd(TEXT("-Crouch.ini"));
        Path+=TEXT(".ini");
        Source=EKeySource::BeforeCrouch;
    }
    if (GrappleTrial() && !IFileManager::Get().FileExists(*Path))
    {
        FString Previous=Path;
        Previous.RemoveFromEnd(TEXT("-Grapple-Devices.ini"));
        Previous+=TEXT("-Actions-Devices.ini");
        if (IFileManager::Get().FileExists(*Previous))
        {
            Path=Previous;
            Source=EKeySource::DevicesOnly;
        }
    }
    if (!IFileManager::Get().FileExists(*Path))
    {
        Path.RemoveFromEnd(TEXT("-Devices.ini"));
        Path+=TEXT(".ini");
        Source=GrappleTrial() ? EKeySource::BeforeDevices : EKeySource::BeforeGrapple;
    }
    if (GrappleTrial() && !IFileManager::Get().FileExists(*Path))
    {
        Path.RemoveFromEnd(TEXT("-Grapple.ini"));
        Path+=TEXT("-Actions.ini");
        Source=EKeySource::BeforeGrapple;
    }
    // Read the previous generation only. Never write a new action to an older profile.
    if (!IFileManager::Get().FileExists(*Path))
    {
        Path.RemoveFromEnd(TEXT("-Actions.ini"));
        Path+=TEXT(".ini");
        Source=FieldTrial() ? EKeySource::FieldV2 : HasGazeBindings() ? EKeySource::Gaze : EKeySource::Stock;
    }
    // A swap onto I was valid before the histogram existed. Migrate only on
    // read, then save future changes separately so 084–087 still load.
    if (FieldTrial() && !IFileManager::Get().FileExists(*Path))
    {
        Path.RemoveFromEnd(TEXT("-FieldCamera2.ini"));
        Path+=TEXT("-FieldCamera.ini");
        Source=EKeySource::FieldV1;
    }
    if (FieldTrial() && !IFileManager::Get().FileExists(*Path))
    {
        Path.RemoveFromEnd(TEXT("-FieldCamera.ini"));
        Path+=TEXT("-FreeGaze.ini");
        Source=EKeySource::Gaze;
    }
    if (HasGazeBindings() && !IFileManager::Get().FileExists(*Path))
    {
        Path.RemoveFromEnd(TEXT("-FreeGaze.ini"));
        Path+=TEXT(".ini");
        Source=EKeySource::Stock;
    }
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if (Size<=0 || Size>8192) return;
    TArray<FString> Lines;
    if (!FFileHelper::LoadFileToStringArray(Lines,*Path)) return;
    ReadBindings(Lines,Source,PhysicalToOriginal);
}

FKey AHorizonController::BoundKey(FKey Original) const
{
    const FKey* Found=PhysicalToOriginal.FindKey(Original);
    return Found ? *Found : Original;
}

FString AHorizonController::KeyLabel(FKey Original) const
{
    const FKey Key=BoundKey(Original);
    if (Key==EKeys::RightMouseButton) return TEXT("RMB");
    if (Key==EKeys::LeftMouseButton) return TEXT("LMB");
    if (Key==EKeys::MiddleMouseButton) return TEXT("MMB");
    if (Key==EKeys::ThumbMouseButton) return TEXT("M4");
    if (Key==EKeys::ThumbMouseButton2) return TEXT("M5");
    if (Key==EKeys::LeftShift) return TEXT("Shift");
    if (Key==EKeys::RightShift) return TEXT("R Shift");
    if (Key==EKeys::SpaceBar) return TEXT("Space");
    return Key.GetDisplayName(false).ToString();
}

bool AHorizonController::StoreKeys(const TMap<FKey,FKey>& Keys, FString& Reason)
{
    const FString Path=BindingFile();
    if (!IsLocalController() || Path.IsEmpty()) { Reason=TEXT("No local player."); return false; }
    FString Data;
    for (const auto& Row : Bindings())
        if (const FKey* Physical=Keys.FindKey(Row.Original))
            Data+=Row.Original.ToString()+TEXT("=")+Physical->ToString()+LINE_TERMINATOR;
    const FString Temp=Path+TEXT(".tmp");
    if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true) ||
        !FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
        !IFileManager::Get().Move(*Path,*Temp,true,false,false,true))
    { Reason=TEXT("Could not save. Previous bindings kept."); return false; }
    ReleaseMenuSprint();
    if (PlayerInput) PlayerInput->FlushPressedKeys();
    PhysicalToOriginal=Keys;
    Reason=TEXT("Saved to this device.");
    return true;
}

bool AHorizonController::BindLocalKey(FKey Original, FKey Physical, FString& Reason)
{
    if (!AllowedBinding(Physical) ||
        !Bindings().ContainsByPredicate([&](const FExplorerKey& Row){return Row.Original==Original;}))
    { Reason=TEXT("Reserved key. Choose a letter, number, arrow or mouse button."); return false; }
    auto Next=PhysicalToOriginal;
    const FKey Previous=BoundKey(Original);
    Next.Remove(Previous);
    for (const auto& Row : Bindings())
        if (Row.Original!=Original && BoundKey(Row.Original)==Physical)
        {
            Next.Remove(Physical);
            if (Previous!=Row.Original) Next.Add(Previous,Row.Original);
            break;
        }
    if (Physical!=Original) Next.Add(Physical,Original);
    return StoreKeys(Next,Reason);
}

bool AHorizonController::ResetLocalKeys(FString& Reason)
{
    return StoreKeys({},Reason);
}

void AHorizonController::PostProcessInput(const float DeltaTime,const bool bGamePaused)
{
    Super::PostProcessInput(DeltaTime,bGamePaused);
    // Enhanced Input can repeat IE_Pressed on a held key. Use the logical
    // key after local remapping, including release by a menu or focus flush.
    if (StanceHeld && !IsInputKeyDown(EKeys::C)) StanceHeld=false;
    if (EarlierHeld && !IsInputKeyDown(EKeys::F5)) EarlierHeld=false;
    auto* Walker=Cast<ACharacter>(GetPawn());
    // The template can trigger Jump again on a held key. Spend the entire
    // first press on standing, including when the capsule cannot expand yet.
    if (Walker!=SteeringPawn.Get()) RisePress=false;
    if (Walker && IsLocalController() && !bGamePaused && !IsMoveInputIgnored() &&
        Walker==GetViewTarget() && Walker->InputEnabled() && !CoveDestination &&
        !Walker->GetAttachParentActor() && !IsRefittingReel())
    {
        if (WasInputKeyJustPressed(EKeys::SpaceBar) && ExplorerCrouch::Lowered(Walker))
        {
            const auto* HUD=Cast<AWayfinderHUD>(GetHUD());
            if (HUD && !HUD->IsFieldMenuOpen() && !HUD->IsGestureWheelOpen() &&
                !HUD->ConstructionActive() && !HUD->DeviceActive())
            {
                ExplorerCrouch::Cancel(Walker);
                RisePress=true;
            }
        }
        if (RisePress) Walker->StopJumping();
    }
    if (!IsInputKeyDown(EKeys::SpaceBar)) RisePress=false;
    if (Walker!=SteeringPawn.Get())
    {
        Steering.Reset();
        SteeringPawn=Walker;
    }
    if (!Walker || !IsLocalController() || bGamePaused || IsMoveInputIgnored() ||
        FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_LeftX))>.1f ||
        FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_LeftY))>.1f)
    {
        Steering.Reset();
        return;
    }
    // InputKey has already mapped the physical buttons into logical travel keys.
    const auto Held=[this](FKey Key){return int(IsInputKeyDown(Key) && !BoundKey(Key).IsMouseButton());};
    const int ForwardAxis=Held(EKeys::W)-Held(EKeys::S), RightAxis=Held(EKeys::D)-Held(EKeys::A);
    const FVector Pending=Walker->GetPendingMovementInputVector();
    const double Strength=Pending.Size2D();
    const FRotator Basis(0.,GetControlRotation().Yaw,0.);
    FVector Target=Basis.RotateVector(FVector(ForwardAxis,RightAxis,0.).GetSafeNormal());
    Coast::KeyboardDirection Intent;
    if (Strength<.001 || FMath::Abs(Pending.Z)>.001 || (Pending|Target)<.9999*Strength)
    {
        // During chord release the logical key list can be empty while
        // Enhanced Input still holds the last full diagonal for one frame.
        const FVector Local=Basis.UnrotateVector(Pending);
        const bool ReleasedChord=!ForwardAxis && !RightAxis && FMath::Abs(Pending.Z)<.001 &&
            Steering.HoldDiagonal(Local.X,Local.Y,Intent);
#if WITH_EDITOR
        if (Steering.HasHeading() && FParse::Param(FCommandLine::Get(),TEXT("SteeringAudit")))
        {
            UE_LOG(LogTemp,Display,TEXT("GENESIS_AXIS_GAP held=%d,%d pending=%.3f,%.3f chord=%d"),
                ForwardAxis,RightAxis,Local.X,Local.Y,int(ReleasedChord));
        }
#endif
        if (!ReleasedChord)
        {
            if (Strength<.001 && FMath::Abs(Pending.Z)<.001) Steering.EmptySample();
            else Steering.Reset();
            return;
        }
        Target=Pending.GetSafeNormal2D();
    }
    else Intent=Steering.Step(ForwardAxis,RightAxis,DeltaTime);
    // Rotate just the confirmed keyboard contribution before movement consumes
    // it. Do not consume or resubmit the movement buffer, or filter camera yaw.
    const FVector Correction=Basis.RotateVector(FVector(Intent.Forward,Intent.Right,0.))-Target;
    if (!Correction.IsNearlyZero()) Walker->AddMovementInput(Correction.GetSafeNormal(),float(Strength*Correction.Size()));
#if WITH_EDITOR
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("SteeringAudit"));
    if (Audit)
    {
        const FVector Actual=Basis.UnrotateVector(Walker->GetPendingMovementInputVector());
        const FVector Direction=Actual.GetSafeNormal2D();
        UE_LOG(LogTemp,Display,TEXT("GENESIS_STEER axes=%d,%d direction=%.4f,%.4f strength=%.3f result=%.3f"),
            ForwardAxis,RightAxis,Direction.X,Direction.Y,Strength,Actual.Size2D());
    }
#endif
}

bool AHorizonController::InputKey(const FInputKeyEventArgs& Params)
{
    if(const auto* FieldHUD=Cast<AWayfinderHUD>(GetHUD());FieldHUD&&FieldHUD->StudioEntryBlocked())
        if(Params.Key!=EKeys::Escape&&Params.Key!=BoundKey(EKeys::F10)&&Params.Key!=EKeys::Gamepad_Special_Right)return true;
    if (Params.Key==BoundKey(EKeys::E) && Params.Event==IE_Pressed && !Params.bIsTouchEvent && !Params.IsGamepad())
        if (auto* Walker=GetCharacter())
            if (auto* Bank=AQuartermasterPracticeBank::Find(*Walker); Bank && Bank->Interact(*Walker)) return true;
    if (Params.Key==BoundKey(EKeys::F3) && Params.Key!=EKeys::LeftMouseButton && Params.Event==IE_Pressed && !Params.bIsTouchEvent && !Params.IsGamepad() && !IsPaused() && !IsMoveInputIgnored())
        if (auto* Walker=GetCharacter())
            if (const auto* HUD=Cast<AWayfinderHUD>(GetHUD()); !HUD || (!HUD->IsFieldMenuOpen()&&!HUD->ConstructionActive()&&!HUD->DeviceActive()&&!HUD->IsGestureWheelOpen()))
                if (UKestrelPractice::ToggleEquipment(*Walker)) return true;
    if (Params.Key==BoundKey(EKeys::F4) && Params.Key!=EKeys::LeftMouseButton && Params.Event==IE_Pressed && !Params.bIsTouchEvent && !Params.IsGamepad())
        if (auto* Walker=GetCharacter())
            if (auto* Practice=Walker->FindComponentByClass<UKestrelPractice>(); Practice && Practice->Armed() && Practice->ToggleWing())
                return true;
    if (Params.Key==EKeys::LeftMouseButton && !Params.bIsTouchEvent && !Params.IsGamepad())
        if (auto* FieldHUD=Cast<AWayfinderHUD>(GetHUD()); FieldHUD && FieldHUD->CaptureCableClick(Params.Event))
            return true;
    if (Params.Key==EKeys::LeftMouseButton && Params.Event==IE_Pressed && !Params.bIsTouchEvent && !Params.IsGamepad())
        if (auto* Walker=GetCharacter())
            if (auto* Practice=Walker->FindComponentByClass<UKestrelPractice>(); Practice && Practice->Armed() && Practice->ToggleWingFromPointer())
                return true;
    // Left/right are also movement inputs on the walking template. Send
    // a cable-owned edge to the usual HUD dispatch before enhanced input.
    if (!Params.bIsTouchEvent && !Params.IsGamepad() && !Params.Key.IsAnalog())
    {
        const auto* Mapping=PhysicalToOriginal.Find(Params.Key);
        const FKey Logical=Mapping ? *Mapping : Params.Key;
        if ((Logical==EKeys::Left || Logical==EKeys::Right) &&
            (Mapping || !PhysicalToOriginal.FindKey(Params.Key)))
            if (auto* FieldHUD=Cast<AWayfinderHUD>(GetHUD()); FieldHUD &&
                FieldHUD->CaptureConductorKey(Logical,Params.Event)) return true;
    }
    // An actual native edge can arrive and release within one rendered frame.
    // Observe only after the existing input routing/consumption decisions.
    // No action is injected, repeated, held, or remapped by this witness.
    const auto ForwardNative=[&](const FInputKeyEventArgs& Routed){
        const bool Handled=Super::InputKey(Routed);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(WildwoodStudio::HanamiAttendedPreviewEnabled(GetWorld())&&(!WildwoodStudio::HanamiReviewedOwner()||WildwoodStudio::HanamiReviewedOwnerSmoke())&&
           (Routed.Key==EKeys::W||Routed.Key==EKeys::A||Routed.Key==EKeys::S||Routed.Key==EKeys::D)&&
           (Routed.Event==IE_Pressed||Routed.Event==IE_Released)&&!Routed.bIsTouchEvent&&!Routed.IsGamepad()&&!Routed.Key.IsAnalog()){
            const auto* FieldHUD=Cast<AWayfinderHUD>(GetHUD());const auto* Pawn=Cast<ACharacter>(GetPawn());
            const bool Grounded=Pawn&&Pawn->GetCharacterMovement()&&Pawn->GetCharacterMovement()->IsMovingOnGround();
            const bool Eligible=IsLocalController()&&Grounded&&FieldHUD&&!FieldHUD->StudioEntryBlocked()&&!FieldHUD->IsFieldMenuOpen()&&!IsMoveInputIgnored()&&!IsPaused()&&Pawn==GetViewTarget();
            const FVector P=Pawn?Pawn->GetActorLocation():FVector::ZeroVector;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ATTENDED_KEY_EDGE frame=%llu time=%.6f physical=%s logical=%s edge=%s local=%d grounded=%d eligible=%d forwarded=1 handled=%d position_cm=%.4f,%.4f,%.4f automation=0"),
                static_cast<unsigned long long>(GFrameCounter),FPlatformTime::Seconds(),*Params.Key.ToString(),*Routed.Key.ToString(),Routed.Event==IE_Pressed?TEXT("pressed"):TEXT("released"),int32(IsLocalController()),int32(Grounded),int32(Eligible),int32(Handled),P.X,P.Y,P.Z);
        }
#endif
        return Handled;
    };
    if (PhysicalToOriginal.IsEmpty() || Params.Key.IsAnalog() || Params.bIsTouchEvent || Params.IsGamepad())
        return ForwardNative(Params);
    if (const FKey* Original=PhysicalToOriginal.Find(Params.Key))
    {
        FInputKeyEventArgs Routed=Params;
        Routed.Key=*Original;
        return ForwardNative(Routed);
    }
    // A vacated key cannot release a different physical key's held action.
    if (PhysicalToOriginal.FindKey(Params.Key)) return true;
    return ForwardNative(Params);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGenesisViewBindings,"Genesis.Discovery.ViewBindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGenesisViewBindings::RunTest(const FString&)
{
    // Exercise the same action list as Settings without touching player INIs.
    TSet<FKey> Unique;
    TSet<FString> Closed;
    FString Group;
    for (const auto& Row : AHorizonController::Bindings())
    {
        TestTrue(TEXT("No duplicate logical keys"),!Unique.Contains(Row.Original));
        TestTrue(TEXT("Default key accepted on reload"),AllowedBinding(Row.Original));
        Unique.Add(Row.Original);
        if (Group!=Row.Group)
        {
            Closed.Add(Group);
            Group=Row.Group;
            TestFalse(TEXT("Settings groups are contiguous"),Closed.Contains(Group));
        }
    }
    for (const auto& Key : {EKeys::V,EKeys::P,EKeys::O,EKeys::RightMouseButton})
        TestTrue(TEXT("Preserve existing camera controls"),Unique.Contains(Key));
    TestEqual(TEXT("Orbit hold follows local trial"),Unique.Contains(EKeys::LeftAlt),HasGazeBindings());
    TestEqual(TEXT("Alt swap is scoped to trial"),AllowedBinding(EKeys::LeftAlt),HasGazeBindings());
    TestTrue(TEXT("Crouch and earlier waymark are always available"),Unique.Contains(EKeys::C) && Unique.Contains(EKeys::F5));
    TestEqual(TEXT("Equip only with joint camera"),Unique.Contains(EKeys::B),AHorizonController::FieldTrial());
    TestEqual(TEXT("Shutter only with joint camera"),Unique.Contains(EKeys::LeftMouseButton),AHorizonController::FieldTrial());
    if (AHorizonController::GrappleTrial())
    {
        TMap<FKey,FKey> Carried;
        TestTrue(TEXT("Preserve field device remaps when adding grapple"),
            ReadBindings({TEXT("E=Six"),TEXT("Eight=Seven"),TEXT("G=G")},EKeySource::DevicesOnly,Carried) &&
            Carried.FindRef(EKeys::Six)==EKeys::E && Carried.FindRef(EKeys::E)==EKeys::Six &&
            Carried.FindRef(EKeys::Seven)==EKeys::Eight && Carried.FindRef(EKeys::Eight)==EKeys::Seven);
        TestTrue(TEXT("Keep old actions on occupied grapple defaults"),
            ReadBindings({TEXT("W=Six"),TEXT("E=Seven")},EKeySource::BeforeGrapple,Carried) &&
            Carried.FindRef(EKeys::Six)==EKeys::W && Carried.FindRef(EKeys::W)==EKeys::Six &&
            Carried.FindRef(EKeys::Seven)==EKeys::G && Carried.FindRef(EKeys::G)==EKeys::Seven);
    }
    if (AHorizonController::FieldTrial())
    {
        TMap<FKey,FKey> Keys;
        const auto Mapped=[&](FKey Physical,FKey Original)
        {
            const auto* Action=Keys.Find(Physical);
            return Action && *Action==Original;
        };
        TestTrue(TEXT("Camera and waymark keep custom controls"),
            ReadBindings({TEXT("C=Q"),TEXT("B=C")},EKeySource::BeforeCrouch,Keys) &&
            Mapped(EKeys::Q,EKeys::B) && Mapped(EKeys::C,EKeys::F5) && Mapped(EKeys::F5,EKeys::C));
        TestTrue(TEXT("Fresh crouch defaults after earlier profile"),
            ReadBindings({},EKeySource::BeforeCrouch,Keys) && Keys.IsEmpty());
        TestTrue(TEXT("Migrate explicit gesture and quality swaps while preserving camera"),
            ReadBindings({TEXT("E=Q"),TEXT("G=C"),TEXT("C=G")},EKeySource::BeforeGrapple,Keys) &&
            Mapped(EKeys::Q,EKeys::G) && Mapped(EKeys::C,EKeys::Zero) && Mapped(EKeys::G,EKeys::B) && Mapped(EKeys::Zero,EKeys::C));
        TestTrue(TEXT("Relocated and new bindings use displaced keys"),
            ReadBindings({TEXT("W=Zero"),TEXT("D=Eight")},EKeySource::BeforeGrapple,Keys) &&
            Mapped(EKeys::Zero,EKeys::W) && Mapped(EKeys::W,EKeys::Zero) && Mapped(EKeys::D,EKeys::Eight));
        TestTrue(TEXT("Inherit E through a chain without stealing forward or strafe"),
            ReadBindings({TEXT("W=D"),TEXT("D=E")},EKeySource::FieldV2,Keys) &&
            Keys.Num()==3 && Mapped(EKeys::D,EKeys::W) && Mapped(EKeys::E,EKeys::D) && Mapped(EKeys::W,EKeys::E));
        TestFalse(TEXT("Reject partial Actions map"),ReadBindings({TEXT("D=E")},EKeySource::Current,Keys));
        const TArray<FString> Stock={TEXT("W=C"),TEXT("V=Q")};
        TestTrue(TEXT("Give crouch the key vacated by a movement remap"),
            ReadBindings(Stock,EKeySource::Stock,Keys) && Keys.Num()==3 &&
            Mapped(EKeys::C,EKeys::W) && Mapped(EKeys::W,EKeys::C) && Mapped(EKeys::Q,EKeys::V));
        TArray<FString> Saved;
        for (const auto& Pair:Keys) Saved.Add(Pair.Value.ToString()+TEXT("=")+Pair.Key.ToString());
        Keys.Reset();
        TestTrue(TEXT("Saved expanded profile reloads without migration"),
            ReadBindings(Saved,EKeySource::Current,Keys) && Keys.Num()==3 &&
            Mapped(EKeys::C,EKeys::W) && Mapped(EKeys::W,EKeys::C) && Mapped(EKeys::Q,EKeys::V));
        TestFalse(TEXT("Reject ambiguous native profile"),ReadBindings(Stock,EKeySource::Current,Keys));
        TestFalse(TEXT("Reject duplicate assignments"),
            ReadBindings({TEXT("W=C"),TEXT("A=C")},EKeySource::Stock,Keys));
        TestFalse(TEXT("Reject collisions between original actions"),
            ReadBindings({TEXT("W=D")},EKeySource::Stock,Keys));
        TestTrue(TEXT("No partial changes on failure"),Keys.Num()==3 && Mapped(EKeys::Q,EKeys::V));
        TestTrue(TEXT("Inherit two chains from the orbit profile"),
            ReadBindings({TEXT("W=D"),TEXT("D=C"),TEXT("LeftAlt=F")},EKeySource::Gaze,Keys) &&
            Keys.Num()==5 && Mapped(EKeys::W,EKeys::C) && Mapped(EKeys::LeftAlt,EKeys::F) &&
            Mapped(EKeys::F,EKeys::LeftAlt) && Mapped(EKeys::D,EKeys::W) && Mapped(EKeys::C,EKeys::D));
        TestTrue(TEXT("Keep the original shutter on I and move histogram to the vacated button"),
            ReadBindings({TEXT("LeftMouseButton=I")},EKeySource::FieldV1,Keys) &&
            Keys.Num()==2 && Mapped(EKeys::I,EKeys::LeftMouseButton) && Mapped(EKeys::LeftMouseButton,EKeys::I));
        TestTrue(TEXT("Review and histogram swap survives reload"),
            ReadBindings({TEXT("I=PageUp"),TEXT("PageUp=I")},EKeySource::Current,Keys) &&
            Keys.Num()==2 && Mapped(EKeys::PageUp,EKeys::I) && Mapped(EKeys::I,EKeys::PageUp));
    }
    return true;
}
#endif

#if WITH_EDITOR
// Synthetic events must pass through the same physical-to-logical map as
// real input. Removing an Enhanced Input forced key flushes other held keys.
namespace
{
void CheckDiscoveryKey(const TArray<FString>& Args,UWorld* World)
{
    if (!DiscoveryAudit(World) || Args.Num()!=1) return;
    auto* PC=Cast<AHorizonController>(World->GetFirstPlayerController());
    if (!PC || !PC->IsLocalController() || !PC->GetCharacter()) return;
    const FString& Action=Args[0];
    FString Reason;
    bool Good=false;
    if (Action==TEXT("defaults"))
        Good=PC->ResetLocalKeys(Reason);
    else if (Action==TEXT("swapField") && AHorizonController::FieldTrial())
    {
        Good=PC->BindLocalKey(EKeys::B,EKeys::F,Reason) &&
            PC->BindLocalKey(EKeys::LeftMouseButton,EKeys::RightMouseButton,Reason) &&
            PC->BoundKey(EKeys::B)==EKeys::F && PC->BoundKey(EKeys::F)==EKeys::B &&
            PC->BoundKey(EKeys::LeftMouseButton)==EKeys::RightMouseButton &&
            PC->BoundKey(EKeys::RightMouseButton)==EKeys::LeftMouseButton;
    }
    else if (Action==TEXT("swapW") || Action==TEXT("swapV"))
    {
        const FKey Other=Action==TEXT("swapW") ? EKeys::W : EKeys::V;
        Good=PC->BindLocalKey(EKeys::LeftAlt,Other,Reason) &&
            PC->BoundKey(EKeys::LeftAlt)==Other && PC->BoundKey(Other)==EKeys::LeftAlt;
    }
    else
    {
        const FKey Key{FName(*Action.Mid(1))};
        if (Key==EKeys::RightMouseButton || Key==EKeys::Comma || Key==EKeys::W ||
            Key==EKeys::V || Key==EKeys::LeftAlt)
        {
            if (Action.StartsWith(TEXT("+")) || Action.StartsWith(TEXT("-")))
            {
                const bool Down=Action.StartsWith(TEXT("+"));
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
                Good=true;
            }
            else if (Action.StartsWith(TEXT("1")) || Action.StartsWith(TEXT("0")))
                Good=PC->IsInputKeyDown(Key)==Action.StartsWith(TEXT("1"));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("GENESIS_VIEW_KEY %s %s"),*Action,Good ? TEXT("PASS") : TEXT("FAIL"));
}
FAutoConsoleCommandWithWorldAndArgs DiscoveryKey(TEXT("Genesis.ViewKey"),TEXT("Isolated PIE view input check"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&CheckDiscoveryKey));
}
#endif
