#include "WayfinderHUD.h"
#if WITH_EDITOR
#include "WayfinderMenu.h"
#include "WayfinderLens.h"
#if WAYFINDER_HAS_JOURNEY
#include "../Exploration/ExplorerJourney.h"
#endif
#include "../Character/ExplorerGear.h"
#include "../Character/ExplorerExpression.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "../Equipment/FieldCamera.h"
#include "../Equipment/FieldAtlas.h"
#include "AudioDevice.h"
#include "AudioThread.h"
#include "../Camera/FreeGazeCamera.h"
#include "../ObservatoryAccess.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/HittestGrid.h"
#include "Layout/Children.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SWindow.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/Character.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/SpringArmComponent.h"

// Drive each local PIE owner's Slate rows independently without changing
// desktop focus or relying on the editor's assignment of keyboard user zero.
bool AWayfinderHUD::ReviewFieldChoice(const FString& Label)
{
    if (!GetWorld() || GetWorld()->WorldType!=EWorldType::PIE || !Session || !Session->PC.IsValid() ||
        !Session->PC->IsLocalController() || GetNetMode()==NM_Standalone ||
        !FParse::Param(FCommandLine::Get(),TEXT("WayfinderPair")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("CompanionTest")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))) return false;
    if (Label==TEXT("Open"))
    {
        if (Menu) return false;
        OpenFieldActions();
        return Menu && Menu->Page==EFieldPage::Actions && !Session->PC->IsPaused();
    }
    if (!Menu || !Menu->Rows.IsValidIndex(Menu->Focus)) return false;
    if (Label==TEXT("Check safe focus"))
        return Menu->Rows[Menu->Focus].Label==TEXT("Back") &&
            Menu->Rows.ContainsByPredicate([](const FFieldRow& Row){ return Row.RequiresConsent; });
    for (int32 I=0;I<Menu->Rows.Num();++I)
    {
        const auto& Row=Menu->Rows[Menu->Focus];
        if ((Label==TEXT("Together") ? Row.Value : Row.Label)==Label)
        {
            Menu->Choose(Menu->Focus);
            return true;
        }
        Menu->Step(1);
    }
    return false;
}

void AWayfinderHUD::StartReview()
{
    FString Dir;
    if (GetWorld()->WorldType != EWorldType::Game || GetNetMode() != NM_Standalone ||
        !FParse::Param(FCommandLine::Get(), TEXT("WayfinderReview")) ||
        !FParse::Param(FCommandLine::Get(), TEXT("unattended")) ||
        !FParse::Param(FCommandLine::Get(), TEXT("WaymarkTest")) ||
        !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Dir) ||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-"))) return;
    ReviewAt = FPlatformTime::Seconds() + 3.;
    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderProfile")))
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &AWayfinderHUD::ProfileStep));
    else
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &AWayfinderHUD::ReviewStep), .1f);
}

bool AWayfinderHUD::ProfileStep(float Dt)
{
    if (GetWorld()->GetTimeSeconds() < 4.) return true;
    if (!Session || !Session->IsReady()) { FPlatformMisc::RequestExit(false); return false; }
    // Alternate menu and clean field on the same live camera. Exclude 45
    // settling frames and all captures. Keep the world clock running.
    const bool MeterCost = FParse::Param(FCommandLine::Get(), TEXT("WayfinderMeterCost"));
    static constexpr int32 Conditions[] = {0,1,2, 1,2,0, 2,0,1};
    if (!ReviewTimes.Num())
    {
        const double Start = FPlatformTime::Seconds();
        if (MeterCost)
        {
            if (Menu) CloseFieldMenu();
            if (!Session->ReviewPerformance(Conditions[ReviewIndex]))
            {
                UE_LOG(LogTemp,Error,TEXT("WAYFINDER FAIL missing collector"));
                FPlatformMisc::RequestExit(false);
                return false;
            }
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER condition=%d"),Conditions[ReviewIndex]);
        }
        else if (ReviewIndex % 2) CloseFieldMenu();
        else
        {
            Session->FrontDoor = true;
            OpenFieldMenu();
        }
        UE_LOG(LogTemp, Display, TEXT("WAYFINDER transition=%d ms=%.3f"),
            ReviewIndex,(FPlatformTime::Seconds()-Start)*1000.);
    }
    ReviewTimes.Add(Dt*1000.);
    if (ReviewTimes.Num() < 225) return true;
    ReviewTimes.RemoveAt(0,45);
    ReviewTimes.Sort();
    double Sum = 0.;
    int32 Slow = 0;
    for (double T : ReviewTimes) { Sum += T; Slow += T > 33.3; }
    UE_LOG(LogTemp, Display, TEXT("WAYFINDER profile=%d menu=%d paused=%d n=180 fps=%.2f p50=%.3f p95=%.3f p99=%.3f slow=%d physicalMiB=%.1f"),
        ReviewIndex, IsFieldMenuOpen(), Session->PC->IsPaused(),180000./Sum,ReviewTimes[89],ReviewTimes[170],
        ReviewTimes[178], Slow, FPlatformMemory::GetStats().UsedPhysical / 1048576.);
    ReviewTimes.Reset();
    if (++ReviewIndex < (MeterCost ? int32(UE_ARRAY_COUNT(Conditions)) : 6)) return true;
    FPlatformMisc::RequestExit(false);
    return false;
}

bool AWayfinderHUD::ReviewStep(float)
{
    const double Now = FPlatformTime::Seconds();
    const bool SweepPages=FParse::Param(FCommandLine::Get(),TEXT("WayfinderPages"));
    const bool Shortcuts=FParse::Param(FCommandLine::Get(),TEXT("WayfinderShortcuts"));
    const bool SavedReview=FParse::Param(FCommandLine::Get(),TEXT("WayfinderSaved"));
    const bool Library=FParse::Param(FCommandLine::Get(),TEXT("WayfinderLibrary"));
    if (ReviewIndex == 0 && GetWorld()->GetTimeSeconds() < 2.5 && Now < ReviewAt + 60.) return true;
    if (FScreenshotRequest::IsScreenshotRequested()) return true;
    if (Now < ReviewAt)
    {
        // Capture rendered Slate and the live world only between input steps.
        // Keep the real shutter and its verification window completely clear.
        if (ReviewIndex>0 && (ReviewIndex<=22 || ReviewIndex>=27) && ReelFrame<260 &&
            (FParse::Param(FCommandLine::Get(),TEXT("WayfinderWalk")) ||
             (Shortcuts && (!SweepPages || ReviewSecondRoute)) ||
             FParse::Param(FCommandLine::Get(),TEXT("WayfinderProofs")) ||
             FParse::Param(FCommandLine::Get(),TEXT("WayfinderAtlas"))) &&
            FParse::Param(FCommandLine::Get(),TEXT("WayfinderReel")))
        {
            const FString Filename=FString::Printf(TEXT("Frame%04d.png"),ReelFrame++);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Reel")/Filename,true,false);
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER REEL %s %.6f"),*Filename,Now);
        }
        return true;
    }
    ReviewAt = Now + .65;
    auto Fail = [this](){
        UE_LOG(LogTemp, Error, TEXT("WAYFINDER FAIL step=%d"), ReviewIndex);
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if (!Session || !Session->PC.IsValid() || !Session->IsReady()) return Fail();
    if ((Menu && Menu->ReadingFiles()) || Session->ReadingFrame)
    {
        if (++FileWaits>80) return Fail();
        ReviewAt=Now+.2;
        return true;
    }
    FileWaits=0;
    auto* PC = Session->PC.Get();
    auto* Island = Session->Island();
    auto Key = [](FKey K){
        const FKeyEvent Event(K, FModifierKeysState(), 0, false, 0, 0);
        FSlateApplication::Get().ProcessKeyDownEvent(Event);
        FSlateApplication::Get().ProcessKeyUpEvent(Event);
    };
    auto Shot = [](const FString& Label){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Label+TEXT(".png")), true, false);
    };
    auto At = [this](EFieldPage Page){ return Menu && Menu->Page == Page; };
    auto Focused = [this, At](EFieldPage Page, const TCHAR* Label){
        return At(Page) && Menu->HasReviewFocus(Menu->Focus) && Menu->Rows[Menu->Focus].Label == Label;
    };
    auto Go = [this, Key](const FString& Label, bool ByValue=false){
        if (!Menu) return false;
        const int32 Index = Menu->Rows.IndexOfByPredicate([&](const FFieldRow& Row){ return (ByValue ? Row.Value : Row.Label) == Label; });
        if (Index < 0 || !Menu->Rows[Index].Execute) return false;
        for (int32 N=0; Menu && Menu->Focus != Index && N<Menu->Rows.Num(); ++N) Key(EKeys::Down);
        if (!Menu || Menu->Focus != Index) return false;
        Key(EKeys::Enter);
        return true;
    };
    // Advance from the asynchronously populated album and give the print
    // its own rendered frame before the existing step 34 capture.
    if (ReviewIndex==34 && At(EFieldPage::Album) && FParse::Param(FCommandLine::Get(),TEXT("WayfinderWalk")))
    {
        if (Menu->Rows.Num()!=3 || !Menu->HasReviewFocus(0)) return Fail();
        Key(EKeys::Enter);
        if (!Focused(EFieldPage::Print,TEXT("Write about this"))) return Fail();
        return true;
    }
#if defined(FIELD_ATLAS_PREVIEW) && FIELD_ATLAS_PREVIEW
    // The directory callback can finish just before this tick, while the
    // selected row's preview timer has yet to fire. Log a step only once.
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderProofs")) &&
        At(EFieldPage::Album) && Menu->WaitingForProof())
    {
        if (++WaitForPrint>60) return Fail();
        ReviewAt=Now+.15;
        return true;
    }
#else
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderProofs"))) return Fail();
#endif
    UE_LOG(LogTemp, Display, TEXT("WAYFINDER step=%d page=%d focus=%d keyboard=%d cursor=%d pause=%d"),
        ReviewIndex, Menu ? int32(Menu->Page) : -1, Menu ? Menu->Focus : -1,
        Menu && Menu->HasKeyboardFocus(), PC->bShowMouseCursor, PC->IsPaused());
#if defined(FIELD_ATLAS_PREVIEW) && FIELD_ATLAS_PREVIEW
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderProofs")))
    {
        FString PrivateDir;
        if (!FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir")) ||
            !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),PrivateDir) || PrivateDir.IsEmpty() ||
            !FPaths::GetCleanFilename(PrivateDir).StartsWith(TEXT("WayfinderTest-Proofs")) ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),PrivateDir) ||
            !FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) || PC->GetNetMode()!=NM_Standalone) return Fail();
        auto* Camera=PC->GetCharacter() ? PC->GetCharacter()->FindComponentByClass<UFieldCamera>() : nullptr;
        if (!Camera) return Fail();
        auto Input=[PC](FKey Action,bool Down){
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(Action),Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        auto Tap=[&Input](FKey K){ Input(K,true); Input(K,false); };
        WaitForPrint=0;
        auto Photo=[&](int32 Row){
            return At(EFieldPage::Album) && Menu->Rows.Num()==4 &&
                Menu->HasReviewFocus(Row) && Menu->ShowingProof(Row);
        };
        switch (ReviewIndex)
        {
        case 0:
            if (!Go(TEXT("Enter Windward"))) return Fail();
            break;
        case 1:
            if (Menu || PC->IsPaused() || Camera->VerifiedPrints) return Fail();
            Shot(TEXT("WideFinder"));
            ReviewIndex=22;
            return true;
        case 22:
            Tap(EKeys::O);
            ReviewAt=Now+1.5;
            ReviewIndex=26;
            return true;
        case 26:
            if (Camera->VerifiedPrints || Camera->CameraPhase()!=int32(FieldKit::Phase::Stowed)) return Fail();
            Tap(EKeys::C);
            ReviewAt=Now+1.5;
            ReviewIndex=2;
            return true;
        case 2:
            Tap(EKeys::RightMouseButton);
            ReviewAt=Now+1.5;
            break;
        case 3:
            if (Camera->CameraPhase()!=int32(FieldKit::Phase::Viewing)) return Fail();
            break;
        case 4: case 5: case 6: case 7: case 8:
            Tap(EKeys::MouseScrollUp);
            ReviewAt=Now+.25;
            break;
        case 9:
            Shot(TEXT("TightFinder"));
            ReviewIndex=23;
            return true;
        case 23:
            Input(EKeys::LeftMouseButton,true);
            break;
        case 24:
            Input(EKeys::LeftMouseButton,false);
            ReviewAt=Now+2.;
            break;
        case 25:
            if (Camera->VerifiedPrints!=1) return Fail();
            Tap(EKeys::RightMouseButton);
            ReviewAt=Now+1.1;
            ReviewIndex=42;
            return true;
        case 42:
            if (Camera->CameraPhase()!=int32(FieldKit::Phase::Held)) return Fail();
            Tap(EKeys::C);
            ReviewAt=Now+1.2;
            ReviewIndex=27;
            return true;
        case 27:
            if (Camera->CameraPhase()!=int32(FieldKit::Phase::Stowed)) return Fail();
            Tap(EKeys::F10);
            break;
        case 28:
            if (!Go(TEXT("The Explorer’s Journal")) || !At(EFieldPage::Journal) ||
                Menu->Rows.ContainsByPredicate([](const FFieldRow& Row){
                    return Row.Label==TEXT("Map & discoveries") || Row.Label==TEXT("Instruments");
                }) || !Go(TEXT("Photographs"))) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PROOF unsupportedVisible=0"));
            break;
        case 29:
            if (!Photo(0)) return Fail();
            Shot(TEXT("Newest"));
            break;
        case 30:
            Key(EKeys::Down);
            if (!At(EFieldPage::Album) || !Menu->HasReviewFocus(1) || !Menu->WaitingForProof() ||
                Menu->ShowingProof(0) || Menu->ShowingProof(1)) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Journal,TEXT("Photographs")) || Menu->WaitingForProof()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PROOF rapidBack=1"));
            break;
        case 31:
            Shot(TEXT("BackToJournal"));
            ReviewIndex=41;
            return true;
        case 41:
            Key(EKeys::Enter);
            ReviewIndex=32;
            return true;
        case 32:
            if (!Photo(0)) return Fail();
            Shot(TEXT("Reopened"));
            break;
        case 33:
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Print,TEXT("Write about this")) || Menu->WaitingForProof()) return Fail();
            ReviewIndex=43;
            return true;
        case 43:
            Shot(TEXT("FieldOriginal"));
            break;
        case 44:
            if (!Go(TEXT("Add to favorites")) || !Focused(EFieldPage::Print,TEXT("Remove from favorites"))) return Fail();
            Key(EKeys::Escape);
            break;
        case 45:
            if (!Photo(0)) return Fail();
            Key(EKeys::Down);
            ReviewIndex=34;
            return true;
        case 34:
            if (!Photo(1)) return Fail();
            Shot(TEXT("Earlier"));
            break;
        case 35:
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Print,TEXT("Write about this")) || Menu->WaitingForProof()) return Fail();
            break;
        case 36: Shot(TEXT("Original")); break;
        case 37:
            if (!Go(TEXT("Add to favorites")) || !Focused(EFieldPage::Print,TEXT("Remove from favorites"))) return Fail();
            Key(EKeys::Escape);
            break;
        case 38:
            if (!Photo(1)) return Fail();
            Shot(TEXT("Restored"));
            break;
        case 39:
            Key(EKeys::Down);
            if (!Focused(EFieldPage::Album,TEXT("Collection")) || Menu->WaitingForProof() ||
                Menu->ShowingProof(1)) return Fail();
            Key(EKeys::Right);
            if (!Focused(EFieldPage::Album,TEXT("Collection")) || Menu->Rows[Menu->Focus].Value!=TEXT("Favorites") ||
                Menu->WaitingForProof()) return Fail();
            Key(EKeys::Up);
            Key(EKeys::Enter);
            if (!Go(TEXT("Remove from favorites"))) return Fail();
            Key(EKeys::Escape);
            ReviewIndex=46;
            return true;
        case 46:
            if (!At(EFieldPage::Album) || Menu->Rows.Num()!=3 || !Menu->HasReviewFocus(0) || !Menu->ShowingProof(0)) return Fail();
            Shot(TEXT("RemainingFavorite"));
            break;
        case 47:
            Key(EKeys::Enter);
            if (!Go(TEXT("Remove from favorites"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Album,TEXT("Collection")) || Menu->Rows.Num()!=2 || Menu->WaitingForProof()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PROOF removedLastRow=1 emptyFilter=1"));
            ReviewIndex=40;
            return true;
        case 40:
            for (int32 I=0;I<3;++I) Key(EKeys::Escape);
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS facing page, rapid return, original and release"));
            FPlatformMisc::RequestExit(false);
            return false;
        default: return Fail();
        }
        ++ReviewIndex;
        return true;
    }
#endif
#if WAYFINDER_HAS_JOURNEY
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderAtlas")))
    {
        FString PrivateDir;
        auto* JourneyBook=UExplorerJourney::Find(PC);
        if (!JourneyBook || !FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir")) ||
            !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),PrivateDir) || PrivateDir.IsEmpty() ||
            !FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),PrivateDir) ||
            !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) || PC->GetNetMode()!=NM_Standalone) return Fail();
        const auto& Book=JourneyBook->Book;
        auto* Camera=PC->GetCharacter() ? PC->GetCharacter()->FindComponentByClass<UFieldCamera>() : nullptr;
        const bool Reopen=FParse::Param(FCommandLine::Get(),TEXT("AtlasRestart"));
        const FString Note=TEXT("Starting point for the walk.");
        auto HasNote=[&]{
            return Book.Entries.ContainsByPredicate([&](const Journey::FEntry& Entry){
                return Entry.Kind==Journey::EEvent::Note && Entry.Place==JourneyBook->Selected && Entry.Text==Note;
            });
        };
        auto Input=[PC](FKey Action,bool Down){
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(Action),Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        auto Tap=[&Input](FKey K){ Input(K,true); Input(K,false); };
        UE_LOG(LogTemp,Display,TEXT("WAYFINDER ATLAS samples=%d places=%d entries=%d"),Book.Survey.Num(),Book.Places.Num(),Book.Entries.Num());
        switch (ReviewIndex)
        {
        case 0:
            if (Reopen)
            {
                if (PC->WaymarkPage(0,2).Num()!=1 || !Go(TEXT("Continue Journey")) || !Go(TEXT("Travel"))) return Fail();
            }
            else if (!Book.Entries.IsEmpty() || !PC->WaymarkPage(0,1).IsEmpty() ||
                !Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Save this spot"))) return Fail();
            ReviewAt=Now+1.5;
            ReviewIndex=20;
            return true;
        case 20:
        {
            if (!At(EFieldPage::Receipt) || !PC->LocalWalkState().bJourneySucceeded ||
                PC->WaymarkPage(0,2).Num()!=1 || !Go(TEXT("View journal")) ||
                !Menu || !Menu->ReviewAtlasIdentity() || !Island || !PC->GetPawn()) return Fail();
            // No frame is rendered while the pawn is not the view target.
            // Exercise the real unsupported-view gate and always restore the view.
            AActor* Walker=PC->GetViewTarget();
            if (Walker!=PC->GetPawn()) return Fail();
            PC->SetViewTarget(Island);
            Menu->Show(EFieldPage::Journal);
            const bool Hidden=!UExplorerJourney::Find(PC) && !Menu->Rows.ContainsByPredicate([](const FFieldRow& Row){
                return Row.Label==TEXT("Map & discoveries") || Row.Label==TEXT("Instruments");
            });
            PC->SetViewTarget(Walker);
            Menu->Show(EFieldPage::Journal);
            if (!Hidden || !Go(TEXT("Map & discoveries")) || !At(EFieldPage::Survey)) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER ATLAS staleRegion=0 unsupportedVisible=0 restored=1"));
            ReviewIndex=1;
            return true;
        }
        case 21:
            Tap(EKeys::C);
            ReviewAt=Now+1.5;
            break;
        case 22:
            Tap(EKeys::RightMouseButton);
            ReviewAt=Now+1.5;
            break;
        case 23:
            if (!Camera || Camera->CameraPhase()!=int32(FieldKit::Phase::Viewing)) return Fail();
            Input(EKeys::LeftMouseButton,true);
            break;
        case 24:
            Input(EKeys::LeftMouseButton,false);
            ReviewAt=Now+1.6;
            break;
        case 25:
            if (!Camera || Camera->VerifiedPrints>1) return Fail();
            if (!Camera->VerifiedPrints)
            {
                if (++WaitForPrint>40) return Fail();
                ReviewAt=Now+.2;
                return true;
            }
            if (!Book.Entries.ContainsByPredicate([](const Journey::FEntry& E){return E.Kind==Journey::EEvent::Photo;}))
                return Fail();
            Tap(EKeys::RightMouseButton);
            ReviewAt=Now+1.;
            break;
        case 26:
            if (!Camera || Camera->CameraPhase()!=int32(FieldKit::Phase::Held)) return Fail();
            Tap(EKeys::C);
            ReviewAt=Now+1.2;
            break;
        case 27:
            if (!Camera || Camera->CameraPhase()!=int32(FieldKit::Phase::Stowed)) return Fail();
            Tap(EKeys::F10);
            break;
        case 28:
            if (!Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Photographs"))) return Fail();
            break;
        case 29:
            if (!At(EFieldPage::Album) || Menu->Rows.Num()!=3 || !Menu->HasReviewFocus(0)) return Fail();
            Key(EKeys::Enter);
            if (!At(EFieldPage::Print) || !Menu->ReviewAtlasPrint()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER ATLAS linked=1 wrongPlace=0 wrongWorld=0 wrongHash=0 wrongLeaf=0 unknown=0"));
            Shot(TEXT("MappedPrint"));
            break;
        case 30:
            if (!Go(TEXT("Show on map")) || !Focused(EFieldPage::Survey,TEXT("Discovery"))) return Fail();
            Shot(TEXT("PhotoPin"));
            break;
        case 31:
            if (!Go(TEXT("View place photograph")) || !Menu || !Menu->ReadingFiles()) return Fail();
            Key(EKeys::Up);
            if (!Menu || Menu->ReadingFiles()) return Fail();
            // Retry in the same tick, while the first decode still owns its
            // slot. Moving off the row must cancel even this deferred choice.
            if (!Go(TEXT("View place photograph")) || !Menu || !Menu->ReadingFiles() || !Session->NextPlacePhoto) return Fail();
            Key(EKeys::Up);
            if (!Menu || Menu->ReadingFiles()) return Fail();
            break;
        case 32:
            if (!At(EFieldPage::Survey) || Session->NextPlacePhoto ||
                !Go(TEXT("View place photograph")) || !Menu || !Menu->ReadingFiles()) return Fail();
            Key(EKeys::Up);
            if (!Menu || Menu->ReadingFiles() || !Go(TEXT("View place photograph")) ||
                !Menu || !Menu->ReadingFiles() || !Session->NextPlacePhoto) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER ATLAS cancelled=1 queuedCancel=1 queuedRetry=1"));
            break;
        case 33:
            if (!Focused(EFieldPage::PlacePhoto,TEXT("Back to map"))) return Fail();
            Shot(TEXT("PlacePrint"));
            break;
        case 34:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Survey,TEXT("View place photograph"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Print,TEXT("Show on map"))) return Fail();
            for (int32 I=0;I<4;++I) Key(EKeys::Escape);
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor) return Fail();
            ReviewIndex=8;
            return true;
        case 35:
            if (!Focused(EFieldPage::PlacePhoto,TEXT("Back to map"))) return Fail();
            Shot(TEXT("ReopenedPrint"));
            break;
        case 36:
            for (int32 I=0;I<5 && Menu;++I) Key(EKeys::Escape);
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS atlas restart, route and place note, linked print and release"));
            FPlatformMisc::RequestExit(false);
            return false;
        case 37:
            Input(EKeys::W,false);
            Input(EKeys::D,false);
            ReviewAt=Now+1.;
            break;
        case 38:
            Tap(EKeys::F10);
            break;
        case 39:
            if (!Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Map & discoveries"))) return Fail();
            ReviewIndex=2;
            return true;
        case 1:
            if (Reopen)
            {
                if (JourneyBook->HasTrip() || !HasNote() || Book.Survey.Num()<2 || !Go(TEXT("Read place notes"))) return Fail();
                ReviewIndex=6;
                return true;
            }
            if (!Focused(EFieldPage::Survey,TEXT("Map width"))) return Fail();
            Shot(TEXT("FirstMap"));
            ReviewIndex=40;
            return true;
        case 40:
            for (int32 I=0;I<3;++I) Key(EKeys::Escape);
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor) return Fail();
            // Walk off the grid corner before marking the observation so the
            // real lens and the player's feet are both in surveyed territory.
            if (!PC->FirstPersonWalk()) Tap(EKeys::V);
            Input(EKeys::W,true);
            Input(EKeys::D,true);
            ReviewAt=Now+.55;
            ReviewIndex=37;
            return true;
        case 2:
            if (!Go(TEXT("Add personal mark")) || !JourneyBook->HasTrip() || Book.Places.Num()!=1 ||
                !Go(TEXT("Write a place note")) || !At(EFieldPage::Write)) return Fail();
            break;
        case 3:
            for (const TCHAR C:Note)
                FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(C,FModifierKeysState(),uint32(0),false));
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Write,TEXT("Save entry"))) return Fail();
            break;
        case 4:
            Shot(TEXT("NewPlaceNote"));
            break;
        case 5:
            if (!Go(TEXT("Save entry")) || !HasNote() || !Focused(EFieldPage::Survey,TEXT("Write a place note")) ||
                !Go(TEXT("Read place notes"))) return Fail();
            break;
        case 6:
            if (!Focused(EFieldPage::SurveyNote,TEXT("Back")) || !Menu->ReviewNotePage(Note)) return Fail();
            Shot(Reopen ? TEXT("ReopenedPlaceNote") : TEXT("SavedPlaceNote"));
            break;
        case 7:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Survey,TEXT("Read place notes"))) return Fail();
            if (Reopen)
            {
                if (!Go(TEXT("View place photograph"))) return Fail();
                ReviewIndex=35;
                return true;
            }
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Journal,TEXT("Map & discoveries"))) return Fail();
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor) return Fail();
            ReviewIndex=21;
            return true;
        case 8:
            Input(EKeys::W,true);
            ReviewAt=Now+3.5;
            break;
        case 9:
            Input(EKeys::W,false);
            ReviewAt=Now+1.1;
            break;
        case 10:
            if (Book.Survey.Num()<2 || !Book.Entries.ContainsByPredicate([](const Journey::FEntry& Entry){
                return Entry.Kind==Journey::EEvent::Step;
            })) return Fail();
            Input(EKeys::F10,true);
            Input(EKeys::F10,false);
            break;
        case 11:
            if (!Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Map & discoveries")) ||
                !Focused(EFieldPage::Survey,TEXT("Discovery")) || Menu->Rows[Menu->Focus].Change || !Go(TEXT("Map width")) ||
                !Focused(EFieldPage::Survey,TEXT("Map width")) || Menu->Rows[Menu->Focus].Value!=TEXT("80 m")) return Fail();
            break;
        case 12: Shot(TEXT("Route")); break;
        case 13:
        {
            const int32 Samples=Book.Survey.Num();
            const int32 Entries=Book.Entries.Num();
            const FVector2D Start=Menu->ReviewChartCentre();
            Key(PC->BoundKey(EKeys::D));
            Key(PC->BoundKey(EKeys::D));
            Key(PC->BoundKey(EKeys::W));
            if (!Menu->ReviewChartCentre().Equals(Start+FVector2D(20,40),.01)) return Fail();
            if (Book.Survey.Num()!=Samples || Book.Entries.Num()!=Entries || !Focused(EFieldPage::Survey,TEXT("Map width"))) return Fail();
            break;
        }
        case 14: Shot(TEXT("Unsurveyed")); break;
        case 15:
        {
            const int32 Entries=Book.Entries.Num();
            const auto Selected=JourneyBook->Selected;
            const auto* Place=Book.Places.Find(Selected);
            if (!Place || Book.Order.Num()!=1 || !JourneyBook->HasTrip()) return Fail();
            const FVector2D Target(Place->At);
            const auto Panned=Menu->ReviewChartCentre();
            Key(EKeys::PageDown);
            Key(EKeys::Gamepad_LeftShoulder);
            if (!Focused(EFieldPage::Survey,TEXT("Map width")) || !Menu->ReviewChartCentre().Equals(Panned,.01) ||
                !Go(TEXT("Discovery")) || !Focused(EFieldPage::Survey,TEXT("Discovery")) ||
                !Menu->ReviewChartCentre().Equals(Target,.01) || JourneyBook->Selected!=Selected ||
                Book.Entries.Num()!=Entries || !JourneyBook->HasTrip()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER ATLAS browseFirst=1 singleCentre=1 newEntries=0 tripUnchanged=1"));
            if (!Go(TEXT("Centre on me")) || !Go(TEXT("End expedition")) || JourneyBook->HasTrip()) return Fail();
            Key(EKeys::Escape);
            if (!Go(TEXT("Instruments")) || !Go(TEXT("Mark my position")) || !JourneyBook->Pin) return Fail();
            break;
        }
        case 16:
            if (!Focused(EFieldPage::Instruments,TEXT("Mark my position")) || !Menu->ReviewInstruments()) return Fail();
            Key(EKeys::Up);
            if (!Focused(EFieldPage::Instruments,TEXT("Shoreline actions")) || !Menu->ReviewInstruments()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER ATLAS readingSheet=1 centreClear=1 hintMoved=1"));
            Shot(TEXT("Instruments"));
            break;
        case 17:
        {
            if (!JourneyBook->Pin || !Island ||
                !JourneyBook->Explored(Book.Region.World,Island->GetActorLocation()+*JourneyBook->Pin*100.)) return Fail();
            const int32 Samples=Book.Survey.Num(), Entries=Book.Entries.Num();
            const auto Selected=JourneyBook->Selected;
            Key(EKeys::Escape);
            if (!Go(TEXT("Map & discoveries")) || !At(EFieldPage::Survey)) return Fail();
            Key(PC->BoundKey(EKeys::A));
            if (!JourneyBook->Pin || Menu->ReviewChartCentre().Equals(FVector2D(*JourneyBook->Pin),.01) ||
                !Go(TEXT("Centre on pin")) || !Focused(EFieldPage::Survey,TEXT("Centre on pin")) ||
                !JourneyBook->Pin || !Menu->ReviewChartCentre().Equals(FVector2D(*JourneyBook->Pin),.01) ||
                Book.Survey.Num()!=Samples || Book.Entries.Num()!=Entries || JourneyBook->Selected!=Selected) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER ATLAS centredPin=1 surveyed=1 newEntries=0 selectionChanged=0"));
            ReviewIndex=41;
            return true;
        }
        case 41:
            Shot(TEXT("PersonalPin"));
            break;
        case 42:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Journal,TEXT("Map & discoveries")) || !Go(TEXT("Instruments"))) return Fail();
            if (!Go(TEXT("Shoreline actions")) || !At(EFieldPage::Shore)) return Fail();
            ReviewIndex=18;
            return true;
        case 18: Shot(TEXT("Shoreline")); break;
        case 19:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Instruments,TEXT("Shoreline actions"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Journal,TEXT("Instruments"))) return Fail();
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS atlas, place note, walk, pan, instruments and release"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
#else
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderAtlas"))) return Fail();
#endif
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderWalk")))
    {
        using Gesture=EExplorerGesture;
        auto* Walker=PC->GetCharacter();
        if (!Walker || !Session->Preferences.IsValid() || !FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir"))) return Fail();
        auto* Expression=Walker->FindComponentByClass<UExplorerExpression>();
        auto* Camera=Walker->FindComponentByClass<UFieldCamera>();
        if (!Expression || !Camera) return Fail();
        const bool Restart=FParse::Param(FCommandLine::Get(),TEXT("WalkRestart"));
        const bool Inherited=FParse::Param(FCommandLine::Get(),TEXT("WalkInherited"));
        if (ReviewIndex==0 || ReviewIndex==2 || ReviewIndex==42)
        {
            auto Device=GetWorld()->GetAudioDevice();
            if (!Device) return Fail();
            FAudioThread::RunCommandOnAudioThread([Device,Step=ReviewIndex]{
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER MIX step=%d effective=%.3f"),Step,Device->GetTransientPrimaryVolume());
            });
        }
        auto Input=[PC](FKey Action,bool Down){
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(Action),Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        auto Tap=[&Input](FKey Action){ Input(Action,true); Input(Action,false); };
        auto Free=[this,PC]{ return !Menu && !PC->IsPaused() && !PC->bShowMouseCursor; };
        const auto Current=Expression->Expression.Gesture;
        UE_LOG(LogTemp,Display,TEXT("WAYFINDER WALK phase=%d gesture=%d prints=%d key=%s"),Camera->CameraPhase(),
            int(Current),Camera->VerifiedPrints,*PC->KeyLabel(EKeys::E));
        switch (ReviewIndex)
        {
        case 0:
            if (!At(EFieldPage::Home) || !Menu->HasReviewFocus(0)) return Fail();
            if (Inherited && (PC->BoundKey(EKeys::W)!=EKeys::D || PC->BoundKey(EKeys::D)!=EKeys::E ||
                PC->BoundKey(EKeys::E)!=(Restart ? EKeys::Q : EKeys::W))) return Fail();
            if (Restart)
            {
                if (PC->BoundKey(EKeys::E)!=EKeys::Q || Session->Preferences->Options.Master!=95 ||
                    !Session->Preferences->Options.HighContrast || !Go(TEXT("The Explorer’s Journal")) ||
                    !Go(TEXT("Photographs")) || !At(EFieldPage::Album)) return Fail();
                ReviewIndex=40;
            }
            else
            {
                if (!Go(TEXT("Settings")) || !Go(TEXT("Keybinds")) || !Go(TEXT("Travel")) ||
                    !Go(TEXT("Field actions"))) return Fail();
                Key(EKeys::Q);
                if (!Focused(EFieldPage::Controls,TEXT("Field actions")) || PC->BoundKey(EKeys::E)!=EKeys::Q) return Fail();
            }
            break;
        case 1:
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Go(TEXT("Audio")) || !Focused(EFieldPage::Audio,TEXT("Master volume"))) return Fail();
            Key(EKeys::Left);
            if (!Go(TEXT("Apply")) || Session->Preferences->Options.Master!=95) return Fail();
            break;
        case 2:
            Shot(TEXT("SoundApplied"));
            break;
        case 3:
            if (!Go(TEXT("Interface")) || !Go(TEXT("High contrast")) || !Go(TEXT("Apply"))) return Fail();
            Key(EKeys::Escape); Key(EKeys::Escape);
            break;
        case 4:
            if (!Free()) return Fail();
            Tap(EKeys::F10);
            break;
        case 5:
            if (!At(EFieldPage::Home) || !PC->IsPaused()) return Fail();
            Shot(TEXT("Pause"));
            break;
        case 6:
            if (!Go(TEXT("Field actions")) || !At(EFieldPage::Actions) || PC->IsPaused()) return Fail();
            break;
        case 7:
            Shot(TEXT("FieldActions"));
            break;
        case 8:
            if (!Go(TEXT("Camera controls"))) return Fail();
            break;
        case 9:
            if (!Camera->Definition || !Camera->Definition->bToggleRaise ||
                !Menu || !Menu->Rows.ContainsByPredicate([PC](const FFieldRow& Row){
                    return Row.Label==TEXT("Raise / lower") && Row.Value==PC->KeyLabel(EKeys::RightMouseButton);
                })) return Fail();
            Shot(TEXT("CameraControls"));
            break;
        case 10:
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Focused(EFieldPage::Home,TEXT("Field actions")) || !PC->IsPaused()) return Fail();
            Key(EKeys::Escape);
            break;
        case 11:
            if (!Free()) return Fail();
            Tap(EKeys::E);
            break;
        case 12:
            if (!Focused(EFieldPage::Actions,TEXT("Wave")) || !Go(TEXT("Wave"))) return Fail();
            break;
        case 13:
            if (!Free() || Current!=Gesture::Wave) return Fail();
            Shot(TEXT("Wave"));
            ReviewAt=Now+2.8;
            break;
        case 14:
            if (!Free() || Current!=Gesture::Idle) return Fail();
            Tap(EKeys::E);
            break;
        case 15:
            if (!Go(TEXT("Sit down"))) return Fail();
            ReviewAt=Now+1.2;
            break;
        case 16:
            if (Menu)
            {
                if (!Focused(EFieldPage::Actions,TEXT("Sit down")) || Current!=Gesture::Idle ||
                    !Menu->Rows[Menu->Focus].Check) return Fail();
                const FText Reason=Menu->Rows[Menu->Focus].Check();
                if (Reason.IsEmpty()) return Fail();
                const FVector Location=Walker->GetActorLocation();
                const auto& Ground=Walker->GetCharacterMovement()->CurrentFloor.HitResult.ImpactNormal;
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER SEAT denied=%d position=%s normal=%s reason=%s"),
                    ReviewTimes.Num(),*Location.ToString(),*Ground.ToString(),*Reason.ToString());
                Shot(TEXT("ArrivalGrade"));
                ReviewTimes.Add(Now);
                ReviewIndex=60;
                return true;
            }
            if (!Free() || Current!=Gesture::Sit) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER SEAT accepted after=%d position=%s"),ReviewTimes.Num(),*Walker->GetActorLocation().ToString());
            Shot(TEXT("Seated"));
            break;
        // Preserve the exact landing for the support comparison. A refusal
        // is partial evidence even if the rest of the camera journey passes.
        case 60:
            Key(EKeys::Escape);
            if (!Free()) return Fail();
            ReviewIndex=20;
            return true;
        case 17: Tap(EKeys::E); break;
        case 18:
            if (!Focused(EFieldPage::Actions,TEXT("Stand up"))) return Fail();
            Shot(TEXT("Stand"));
            break;
        case 19:
            if (!Go(TEXT("Stand up"))) return Fail();
            ReviewAt=Now+1.5;
            break;
        case 20:
            if (!Free() || Current!=Gesture::Idle) return Fail();
            Tap(EKeys::C);
            ReviewAt=Now+1.5;
            break;
        case 21:
            Tap(EKeys::RightMouseButton);
            ReviewAt=Now+1.5;
            break;
        case 22:
            if (Camera->CameraPhase()!=int32(FieldKit::Phase::Viewing)) return Fail();
            Shot(TEXT("Finder"));
            break;
        case 23:
            Input(EKeys::LeftMouseButton,true);
            break;
        case 24:
            Input(EKeys::LeftMouseButton,false);
            ReviewAt=Now+2.;
            break;
        case 25:
            if (Camera->VerifiedPrints!=1) return Fail();
            Tap(EKeys::PageUp);
            break;
        case 26:
            if (!Camera->HasFieldPreview()) return Fail();
            Shot(TEXT("Review"));
            break;
        case 27: Tap(EKeys::I); break;
        case 28:
            if (!Camera->HasFieldPreview()) return Fail();
            Shot(TEXT("Detail"));
            break;
        case 29: Tap(EKeys::PageUp); break;
        case 30:
            if (Camera->HasFieldPreview()) return Fail();
            Tap(EKeys::RightMouseButton);
            ReviewAt=Now+1.;
            break;
        case 31:
            if (Camera->CameraPhase()!=int32(FieldKit::Phase::Held)) return Fail();
            Tap(EKeys::C);
            ReviewAt=Now+1.2;
            break;
        case 32:
            if (Camera->CameraPhase()!=int32(FieldKit::Phase::Stowed)) return Fail();
            Tap(EKeys::F10);
            break;
        case 33:
            if (!Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Photographs")) || !At(EFieldPage::Album)) return Fail();
            break;
        case 34: Shot(TEXT("Photograph")); break;
        case 35:
            if (!Go(TEXT("Add to favorites")) || !Go(TEXT("Album")) ||
                !Menu->Rows[2].Value.Equals(TEXT("Landscapes")) || !Go(TEXT("Export image only"))) return Fail();
            ReviewAt=Now+1.4;
            break;
        case 36: Shot(TEXT("Exported")); break;
        case 37:
            Key(EKeys::Escape);
            if (!Go(TEXT("Collection")) || !Focused(EFieldPage::Album,TEXT("Collection")) ||
                Menu->Rows[0].Value!=TEXT("★   Landscapes")) return Fail();
            Key(EKeys::Right);
            if (!Focused(EFieldPage::Album,TEXT("Collection")) || Menu->Rows[Menu->Focus].Value!=TEXT("Landscapes")) return Fail();
            Key(EKeys::Left);
            Key(EKeys::Up);
            if (!Menu->HasReviewFocus(0)) return Fail();
            break;
        case 38: Shot(TEXT("Favorites")); break;
        case 39:
            if (!ReviewTimes.IsEmpty())
            {
                UE_LOG(LogTemp,Warning,TEXT("WAYFINDER PARTIAL walk capture, seat unavailable"));
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS walk capture"));
            }
            FPlatformMisc::RequestExit(false);
            return false;
        case 41:
            if (!Go(TEXT("Collection")) || !Focused(EFieldPage::Album,TEXT("Collection")) ||
                Menu->Rows.Num()!=3 || Menu->Rows[0].Value!=TEXT("★   Landscapes")) return Fail();
            Key(EKeys::Up);
            Key(EKeys::Enter);
            break;
        case 42:
            if (!Focused(EFieldPage::Print,TEXT("Write about this"))) return Fail();
            Shot(TEXT("Restored"));
            break;
        case 43:
            for (int32 N=0;N<4;++N) Key(EKeys::Escape);
            break;
        case 44:
            if (!Free()) return Fail();
            Tap(EKeys::E);
            break;
        case 45:
            if (!Focused(EFieldPage::Actions,TEXT("Wave")) || !Go(TEXT("Point"))) return Fail();
            break;
        case 46:
            if (!Free() || Current!=Gesture::Point) return Fail();
            Shot(TEXT("Point"));
            break;
        case 47: Tap(EKeys::E); break;
        case 48: if (!Go(TEXT("End gesture"))) return Fail(); break;
        case 49:
            if (!Free() || Current!=Gesture::Idle) return Fail();
            WalkStart=Walker->GetActorLocation();
            Input(EKeys::W,true);
            break;
        case 50:
            Input(EKeys::W,false);
            WalkDistance=FVector::Dist2D(Walker->GetActorLocation(),WalkStart);
            if (!Free() || WalkDistance<10.) return Fail();
            Input(EKeys::V,true);
            break;
        case 51: Input(EKeys::V,false); break;
        case 52:
            if (!Free() || !PC->LocalWalkState().bFirstPerson) return Fail();
            Shot(TEXT("FirstPerson"));
            break;
        case 53:
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS walk restart moved_cm=%.1f"),WalkDistance);
            FPlatformMisc::RequestExit(false);
            return false;
        default: return Fail();
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("GazePreferences")))
    {
        // Reuse the existing standalone Slate review and its disposable profile.
        // Exercise focus and return navigation with actual routed key events.
        FString Sandbox;
        if (!FWayfinderOptions::GazeTrial() || !Session->Preferences.IsValid() ||
            !FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir")) ||
            !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Sandbox) ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Session->Preferences->Directory()),
                                     FPaths::ConvertRelativePathToFull(Sandbox))) return Fail();
        const bool Restart = FParse::Param(FCommandLine::Get(),TEXT("GazeRestart"));
        const auto& SavedOptions = Session->Preferences->Options;
        const auto* Rig = UFreeGazeCamera::Find(PC);
        FWayfinderOptions Migrated;
        Migrated.Scale = 130;
        Migrated.DaylightTenths = -7;
        FWayfinderOptions Reset;
        Reset.Scale = Migrated.Scale;
        FWayfinderOptions Applied = Migrated;
        Applied.Gaze.Shoulder = 44;
        Applied.Gaze.BlendMs = 500;
        Applied.Gaze.Vertical = 0;
        Applied.Gaze.Recovery = 2;
        Applied.Gaze.EyeDegrees = 65;
        Applied.Gaze.BreathPercent = 75;
        Applied.Gaze.RunPercent = 100;
        Applied.Gaze.SwayPercent = 0;
        Applied.Gaze.AccelPercent = 50;
        Applied.Gaze.RotationPercent = 75;
        const auto SavedAs = [&](const FWayfinderOptions& Wanted){
            return Session->Preferences->CanWrite && SavedOptions.Encode()==Wanted.Encode();
        };
        switch (ReviewIndex)
        {
        case 0:
            if (!At(EFieldPage::Home) || !SavedAs(Restart ? Applied : Migrated)) return Fail();
            if (Restart)
            {
                Key(EKeys::Escape);
                ReviewIndex = 8;
                break;
            }
            if (!Go(TEXT("Settings")) || !Go(TEXT("Camera"))) return Fail();
            Key(EKeys::Up);
            if (!Focused(EFieldPage::Camera,TEXT("Cancel"))) return Fail();
            Shot(TEXT("GazeFraming"));
            break;
        case 1:
            if (!Focused(EFieldPage::Camera,TEXT("Cancel")) ||
                !Go(TEXT("Camera movement")) || !Go(TEXT("Shoulder"))) return Fail();
            Key(EKeys::Escape);
            if (!Go(TEXT("Switch perspective")) || !PC->LocalWalkState().bFirstPerson ||
                !Focused(EFieldPage::Camera,TEXT("Switch perspective"))) return Fail();
            break;
        case 2:
            // Core accepts one perspective input per frame. Check the still-live
            // draft on the next tick before cancelling all pending changes.
            if (!Go(TEXT("Switch perspective")) || PC->LocalWalkState().bFirstPerson ||
                !Go(TEXT("Camera movement")) || !Menu || !Menu->Rows.IsValidIndex(0) ||
                Menu->Rows[0].Value!=TEXT("+44 cm") ||
                !Go(TEXT("Cancel")) ||
                !Focused(EFieldPage::Settings,TEXT("Camera")) || !SavedAs(Migrated)) return Fail();
            UE_LOG(LogTemp,Display,TEXT("GAZE_SETTINGS cancel PASS"));
            break;
        case 3:
            if (!Go(TEXT("Camera")) || !Go(TEXT("Camera movement")) ||
                !Go(TEXT("Shoulder")) || !Go(TEXT("View transition"))) return Fail();
            Shot(TEXT("GazeMovement"));
            break;
        case 4:
            if (!Go(TEXT("Camera response")) || !Go(TEXT("Vertical follow"))) return Fail();
            Key(EKeys::Gamepad_DPad_Left);
            Key(EKeys::Gamepad_DPad_Left);
            if (!Go(TEXT("Collision recovery"))) return Fail();
            Shot(TEXT("GazeResponse"));
            break;
        case 5:
            Key(EKeys::Gamepad_FaceButton_Right);
            if (!Focused(EFieldPage::Camera,TEXT("Camera response"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Camera,TEXT("Camera movement")) ||
                !Go(TEXT("First person")) || !Go(TEXT("Field of view")) || !Go(TEXT("Breathing"))) return Fail();
            Shot(TEXT("GazeEye"));
            break;
        case 6:
            if (!Go(TEXT("Stride and balance")) || !Go(TEXT("Running motion")) ||
                !Go(TEXT("Side sway")) || !Go(TEXT("Side sway")) ||
                !Go(TEXT("Acceleration and braking"))) return Fail();
            Key(EKeys::Left);
            Key(EKeys::Left);
            if (!Go(TEXT("Head pitch"))) return Fail();
            Key(EKeys::Left);
            Key(EKeys::Left);
            Shot(TEXT("GazeBalance"));
            ReviewIndex = 13;
            return true;
        case 13:
            // Leave the submenu on screen for a complete rendered frame.
            ReviewIndex = 6;
            if (!Focused(EFieldPage::Camera,TEXT("Head pitch"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Camera,TEXT("Stride and balance")) ||
                !Go(TEXT("Stride and balance"))) return Fail();
            if (!SavedAs(Migrated) || !Go(TEXT("Apply")) || !SavedAs(Applied) ||
                !Focused(EFieldPage::Settings,TEXT("Camera"))) return Fail();
            UE_LOG(LogTemp,Display,TEXT("GAZE_SETTINGS apply PASS"));
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            break;
        case 7:
        case 9:
            if (Menu || !Rig || !SavedAs(Applied) || Rig->ShoulderCm!=44.f || !FMath::IsNearlyEqual(Rig->SwitchSeconds,.5f) ||
                Rig->VerticalRate!=0.f || Rig->RecoveryRate!=9.f || Rig->EyeFov!=65.f ||
                !FMath::IsNearlyEqual(Rig->Breathing,.75f) || !FMath::IsNearlyEqual(Rig->RunMotion,1.f) ||
                Rig->LateralSway!=0.f || !FMath::IsNearlyEqual(Rig->AccelerationMotion,.5f) ||
                !FMath::IsNearlyEqual(Rig->PitchMotion,.75f)) return Fail();
            PC->ToggleView();
            // Allow for a low game clock rate during startup and shader work.
            ReviewTimes.Reset();
            ReviewTimes.Add(GetWorld()->GetTimeSeconds()+Rig->SwitchSeconds+.05);
            ReviewTimes.Add(Now+12.);
            break;
        case 8:
        case 10:
            if (ReviewTimes.Num()!=2 || Now>=ReviewTimes[1]) return Fail();
            if (GetWorld()->GetTimeSeconds()<ReviewTimes[0]) return true;
            if (!PC->LocalWalkState().bFirstPerson || !PC->PlayerCameraManager ||
                !FMath::IsNearlyEqual(PC->PlayerCameraManager->GetFOVAngle(),65.f,.1f)) return Fail();
            if (!Restart)
            {
                UE_LOG(LogTemp,Display,TEXT("GAZE_SETTINGS PASS saved eye=65"));
                FPlatformMisc::RequestExit(false);
                return false;
            }
            UE_LOG(LogTemp,Display,TEXT("GAZE_SETTINGS restart PASS eye=65"));
            Key(EKeys::F10);
            break;
        case 11:
            if (!Go(TEXT("Settings")) || !Go(TEXT("Camera")) || !Go(TEXT("Reset camera")) ||
                !Go(TEXT("Cancel")) || !SavedAs(Applied) || !Go(TEXT("Camera")) ||
                !Go(TEXT("Reset camera")) || !Go(TEXT("Apply")) ||
                !SavedAs(Reset)) return Fail();
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            break;
        case 12:
            if (Menu || !Rig || Rig->ShoulderCm!=22.f || Rig->EyeFov!=0.f ||
                Rig->RecoveryRate!=12.f || Rig->VerticalRate!=14.f ||
                Rig->HeadMotion!=.75f || Rig->Breathing!=.5f || Rig->Landing!=.75f ||
                Rig->RunMotion!=.75f || Rig->LateralSway!=.75f ||
                Rig->AccelerationMotion!=.75f || Rig->PitchMotion!=1.f ||
                !PC->PlayerCameraManager || !FMath::IsNearlyEqual(PC->PlayerCameraManager->GetFOVAngle(),90.f,.1f)) return Fail();
            UE_LOG(LogTemp,Display,TEXT("GAZE_SETTINGS PASS reset eye=90"));
            FPlatformMisc::RequestExit(false);
            return false;
        default:
            return Fail();
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("BindingReview")))
    {
        auto Input=[PC](FKey K,bool Down){
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        switch (ReviewIndex)
        {
        case 0:
            if (!Go(TEXT("Settings")) || !Go(TEXT("Keybinds"))) return Fail();
            break;
        case 1:
            Shot(TEXT("Keybinds"));
            break;
        case 2:
            if (!Go(TEXT("View")) || !Go(TEXT("Field guide"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Controls, TEXT("Field guide")) || PC->BoundKey(EKeys::H)!=EKeys::H) return Fail();
            Key(EKeys::Enter);
            Key(EKeys::Q);
            if (!Focused(EFieldPage::Controls, TEXT("Field guide")) || PC->BoundKey(EKeys::H)!=EKeys::Q) return Fail();
            break;
        case 3:
            Shot(TEXT("Rebound"));
            break;
        case 4:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Controls, TEXT("View")) || !Go(TEXT("Travel")) || !Go(TEXT("Left"))) return Fail();
            Key(EKeys::W);
            if (!Focused(EFieldPage::Confirm, TEXT("Cancel"))) return Fail();
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Controls, TEXT("Left")) || PC->BoundKey(EKeys::A)!=EKeys::A ||
                !Go(TEXT("Forward"))) return Fail();
            Key(EKeys::A);
            if (!At(EFieldPage::Confirm) || PC->BoundKey(EKeys::W)!=EKeys::W) return Fail();
            break;
        case 5:
            Shot(TEXT("KeySwap"));
            break;
        case 6:
            if (!Go(TEXT("Swap keys")) || PC->BoundKey(EKeys::W)!=EKeys::A || PC->BoundKey(EKeys::A)!=EKeys::W) return Fail();
            CloseFieldMenu();
            Input(EKeys::H,true);
            break;
        case 7:
            Input(EKeys::H,false);
            if (GuideOpen || Menu || PC->IsPaused()) return Fail();
            Input(EKeys::Q,true);
            break;
        case 8:
            Input(EKeys::Q,false);
            if (!GuideOpen) return Fail();
            Shot(TEXT("FieldGuide"));
            break;
        case 9:
            Input(EKeys::Q,true);
            Input(EKeys::LeftShift,true);
            Input(EKeys::A,true);
            break;
        case 10:
            if (GuideOpen || !PC->LocalWalkState().bSprinting || !PC->GetCharacter() ||
                PC->GetCharacter()->GetActorLocation().X<100.) return Fail();
            OpenFieldMenu();
            Input(EKeys::A,false);
            Input(EKeys::LeftShift,false);
            Input(EKeys::Q,false);
            break;
        case 11:
            if (PC->LocalWalkState().bSprinting || !PC->IsPaused() || !Go(TEXT("Settings")) ||
                !Go(TEXT("Keybinds")) || !Go(TEXT("Restore defaults")) || !Go(TEXT("Restore defaults"))) return Fail();
            if (PC->BoundKey(EKeys::W)!=EKeys::W || PC->BoundKey(EKeys::H)!=EKeys::H) return Fail();
            if (!Go(TEXT("Back")) || !Go(TEXT("Camera")) || !Go(TEXT("Daylight exposure"))) return Fail();
            break;
        case 12:
            Shot(TEXT("Exposure"));
            break;
        case 13:
            if (!Go(TEXT("Apply")) || Session->Preferences->Options.DaylightTenths!=-4) return Fail();
            Session->Preferences->ReadProfile();
            if (Session->Preferences->Options.DaylightTenths!=-4 || !Go(TEXT("Interface")) ||
                !Go(TEXT("Reset interface")) || !Go(TEXT("Apply"))) return Fail();
            Session->Preferences->ReadProfile();
            if (Session->Preferences->Options.DaylightTenths!=-4) return Fail();
            CloseFieldMenu();
            ReviewAt=Now+3.;
            break;
        case 14:
            Shot(TEXT("ExposureApplied"));
            break;
        case 15:
            OpenFieldMenu();
            break;
        case 16:
            if (!Menu || !Menu->HasKeyboardFocus()) return Fail();
            if (!Go(TEXT("Settings")) || !Go(TEXT("Camera")) ||
                !Go(TEXT("Reset camera")) || !Go(TEXT("Apply")) ||
                Session->Preferences->Options.DaylightTenths!=FWayfinderOptions::DefaultDaylight) return Fail();
            CloseFieldMenu();
            break;
        default:
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER keyboard bindings verified"));
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS bindings"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("FiveFaces")))
    {
        const int32 Face = ReviewIndex / 4;
        if (Face>0 && ReviewIndex%4==0) CloseFieldMenu();
        if (Face == 5)
        {
            UE_LOG(LogTemp, Display, TEXT("WAYFINDER PASS five faces"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        switch (ReviewIndex % 4)
        {
        case 0:
            if (Menu || !Island->IsShowcase()) return Fail();
            CleanView = true;
            Island->TransitionSeconds = 1.f;
            if (!Island->SelectFace(Face)) return Fail();
            if (Face == 0) PC->NextReferenceView();
            if (Face == 4) for (int32 I=0; I<5; ++I) PC->NextReferenceView();
            ReviewAt = Now + (Face==4 ? 8. : 4.);
            break;
        case 1:
            Shot(FString::Printf(TEXT("CleanFace%d"), Face+1));
            break;
        case 2:
            CleanView = false;
            OpenFieldMenu();
            if (!At(EFieldPage::Home) || Menu->Rows[1].Execute || Menu->Rows[2].Execute) return Fail();
            break;
        case 3:
            Shot(FString::Printf(TEXT("Face%d"), Face+1));
            break;
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderExtras")))
    {
        static const TCHAR* Groups[] = {TEXT("Travel"),TEXT("View"),TEXT("Journeys"),TEXT("Environment"),TEXT("Five Faces")};
        if (ReviewIndex < 10)
        {
            if (!ReviewIndex && (!Go(TEXT("Settings")) || !Go(TEXT("Keybinds")))) return Fail();
            if (ReviewIndex%2) Shot(FString::Printf(TEXT("Bindings%d"),ReviewIndex/2));
            else
            {
                if (ReviewIndex) Key(EKeys::Escape);
                if (!Go(Groups[ReviewIndex/2])) return Fail();
            }
        }
        else switch (ReviewIndex)
        {
        case 10:
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Go(TEXT("Developer")) || !Go(TEXT("Inspect live properties"))) return Fail();
            if (!Focused(EFieldPage::Inspect,TEXT("Section")) || !Menu->Rows[0].Value.StartsWith(TEXT("Player"))) return Fail();
            Key(EKeys::Left);
            if (!Focused(EFieldPage::Inspect,TEXT("Section")) || !Menu->Rows[0].Value.StartsWith(TEXT("Interface"))) return Fail();
            Key(EKeys::Right);
            if (!Menu->Rows[0].Value.StartsWith(TEXT("Player"))) return Fail();
            break;
        case 11:
            if (!Go(TEXT("Next page"))) return Fail();
            break;
        case 12: Shot(TEXT("Motion")); break;
        case 13:
            if (!Go(TEXT("Next page"))) return Fail();
            break;
        case 14: Shot(TEXT("Geography")); break;
        case 15:
            if (Go(TEXT("Next page")))
            {
                if (++ReviewPropertyPage>32) return Fail();
                Shot(FString::Printf(TEXT("Property%02d"),ReviewPropertyPage));
                return true;
            }
            if (!At(EFieldPage::Inspect)) return Fail();
            break;
        case 16: Shot(TEXT("Ink")); break;
        case 17:
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Go(TEXT("Camera")) || !Go(TEXT("Follow distance"))) return Fail();
            break;
        case 18: Shot(TEXT("Camera")); break;
        case 19:
            if (!Go(TEXT("Apply")) || !Go(TEXT("Interface")) || !Go(TEXT("Field display")) ||
                !Go(TEXT("Apply"))) return Fail();
            CloseFieldMenu();
            break;
        case 20:
        {
            const auto* Arm = PC->GetPawn()->FindComponentByClass<USpringArmComponent>();
            if (!Arm || !PC->PlayerCameraManager || Session->Preferences->Options.Distance != 65 ||
                Session->Preferences->Options.Mode != EWayfinderMode::Explorer) return Fail();
            const float Length = FVector::Dist(Arm->GetComponentLocation()+Arm->TargetOffset,
                PC->PlayerCameraManager->GetCameraLocation());
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER camera length=%.1f arm=%.1f"),Length,Arm->TargetArmLength);
            if (Length >= Arm->TargetArmLength*.8f) return Fail();
            Shot(TEXT("Explorer"));
            break;
        }
        case 21: OpenFieldMenu(); break;
        case 22:
            if (!Menu || !Menu->HasKeyboardFocus() || !Go(TEXT("Settings")) || !Go(TEXT("Camera")) ||
                !Go(TEXT("Switch perspective"))) return Fail();
            break;
        case 23:
            if (Menu || !PC->LocalWalkState().bFirstPerson) return Fail();
            Shot(TEXT("Eyes"));
            break;
        default:
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS camera and index"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderMeter")))
    {
        auto Readout = [this](const FString& Label)->FString{
            if (!Menu) return {};
            for (const auto& Row : Menu->Rows)
                if (Row.Label==Label) return Row.Value;
            return {};
        };
        if (FParse::Param(FCommandLine::Get(),TEXT("WalkTiming")))
        {
            // No screenshot, photograph or graph during the timed traversal.
            // Reopen through the real menu and retain both complete windows.
            auto* Walker=PC->GetCharacter();
            if (!Walker) return Fail();
            switch (ReviewIndex)
            {
            case 0:
                if (!Go(TEXT("Settings")) || !Go(TEXT("Developer")) || !Go(TEXT("Performance")) ||
                    !Go(TEXT("Start capture"))) return Fail();
                break;
            case 1:
                CloseFieldMenu();
                ReviewTimes={Walker->GetActorLocation().X,Walker->GetActorLocation().Y};
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1.f));
                ReviewAt=Now+10.;
                break;
            case 2:
            {
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0.f));
                const double Travel=FVector::Dist2D(Walker->GetActorLocation(),FVector(ReviewTimes[0],ReviewTimes[1],0.));
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER walk cm=%.1f"),Travel);
                if (Travel<500.) return Fail();
                OpenFieldMenu();
                break;
            }
            case 3:
                if (!Go(TEXT("Settings")) || !Go(TEXT("Developer")) || !Go(TEXT("Performance")) ||
                    !Go(TEXT("Stop capture")) || !Go(TEXT("Frame report"))) return Fail();
                break;
            case 4:
            {
                const auto* Source=Unwritten::Observatory::Session();
                if (!Source || Source->Read().Active() || !Source->Read().Snapshot().CleanTiming() ||
                    !Readout(TEXT("Before menu   ·   Mean / 1% low")).Contains(TEXT("FPS"))) return Fail();
                Shot(TEXT("Walk"));
                break;
            }
            default:
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS timed walk"));
                FPlatformMisc::RequestExit(false);
                return false;
            }
            ++ReviewIndex;
            return true;
        }
        switch (ReviewIndex)
        {
        case 0:
            if (!Session->OffersPerformance() || !Go(TEXT("Settings")) || !Go(TEXT("Developer"))) return Fail();
            break;
        case 1: Shot(TEXT("Tools")); break;
        case 2:
            if (!Go(TEXT("Performance")) || Readout(TEXT("Engine cadence"))!=TEXT("Unavailable") ||
                !Go(TEXT("Frame budget")) || !Go(TEXT("In-game graph"))) return Fail();
            {
                const FString Previous=Readout(TEXT("Show FPS"));
                if (Previous.IsEmpty() || !Go(TEXT("Show FPS")) || Readout(TEXT("Show FPS"))==Previous ||
                    !Go(TEXT("Show FPS")) || Readout(TEXT("Show FPS"))!=Previous) return Fail();
            }
            break;
        case 3: Shot(TEXT("Meter")); break;
        case 4:
            if (!Go(TEXT("Start capture"))) return Fail();
            ReviewAt = Now + 2.;
            break;
        case 5:
            if (!Readout(TEXT("Engine cadence")).Contains(TEXT("Hz")) ||
                !Readout(TEXT("Working set")).Contains(TEXT("GiB")) || !Menu->HasKeyboardFocus()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER live %s working set %s"),
                *Readout(TEXT("Engine cadence")),*Readout(TEXT("Working set")));
            Shot(TEXT("Live"));
            break;
        case 6:
            CloseFieldMenu();
            ReviewAt = Now+2.;
            break;
        case 7: Shot(TEXT("Graph")); break;
        case 8: CleanView = true; break;
        case 9: Shot(TEXT("Quiet")); break;
        case 10:
            CleanView = false;
            PC->Photograph();
            break;
        case 11: OpenFieldMenu(); break;
        case 12:
            if (!Menu || !Menu->HasKeyboardFocus() || !Go(TEXT("Settings")) || !Go(TEXT("Developer")) || !Go(TEXT("Performance")) ||
                !Go(TEXT("Stop capture")) || !Go(TEXT("Frame report"))) return Fail();
            break;
        case 13:
            if (!Readout(TEXT("Intervals")).Contains(TEXT("512"))) return Fail();
            if (!Readout(TEXT("Before menu   ·   Mean / 1% low")).Contains(TEXT("FPS"))) return Fail();
#if !UE_BUILD_SHIPPING
            if (const auto* Source = Unwritten::Observatory::Session();
                !Source || Source->Read().Active() || !Source->Read().Snapshot().HasPhotograph) return Fail();
#endif
            Shot(TEXT("Report"));
            break;
        case 14:
            Key(EKeys::F10);
            if (!At(EFieldPage::Performance) || !Menu->HasKeyboardFocus()) return Fail();
            break;
        case 15: Shot(TEXT("Stopped")); break;
        case 16:
            if (!Go(TEXT("Dismiss report")) || Readout(TEXT("Engine cadence"))!=TEXT("Unavailable")) return Fail();
            break;
        case 17: Shot(TEXT("Cleared")); break;
        case 18:
            Key(EKeys::Gamepad_FaceButton_Right);
            if (!At(EFieldPage::Developer)) return Fail();
            CloseFieldMenu();
            ReviewAt=Now+1.;
            break;
        case 19:
            if (FParse::Param(FCommandLine::Get(),TEXT("VerifyFPS")))
            {
                if (!Session->Preferences->ShowFPS || !RateLabel.EndsWith(TEXT(" FPS")) ||
                    FCString::Atoi(*RateLabel)<=0) return Fail();
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER counter without capture %s"),*RateLabel);
                Shot(TEXT("Counter"));
            }
            break;
        default:
            if (Menu || PC->bShowMouseCursor || PC->IsPaused()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS performance controls"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderCreek")))
    {
        // Only the isolated standalone review moves a pawn. Use the actual
        // course for this recipe and the same world coordinates as gameplay.
        if (!FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) || !Island || !PC->GetPawn()) return Fail();
        switch (ReviewIndex)
        {
        case 0:
        {
            const float Initial = Island->SunGlintScale;
            if (!Go(TEXT("Settings")) || !Go(TEXT("Developer")) || !Go(TEXT("World tuning")) ||
                !Go(TEXT("Waves & spray")) || !Go(TEXT("Daytime reflections"))) return Fail();
            if (Initial == Island->SunGlintScale) Key(EKeys::Left);
            if (Initial == Island->SunGlintScale || !Go(TEXT("Restore section")) ||
                Initial != Island->SunGlintScale) return Fail();
            break;
        }
        case 1: Shot(TEXT("Reflections")); break;
        case 2:
        {
            Key(EKeys::Escape); Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Go(TEXT("Interface")) || !Go(TEXT("Field display")) || !Go(TEXT("Field display")) ||
                !Go(TEXT("Interface size")) || !Go(TEXT("Interface size")) || !Go(TEXT("Apply"))) return Fail();
            CloseFieldMenu();
            const auto Course = Island->TraceCreekCourse();
            const FVector Here = PC->GetPawn()->GetActorLocation();
            FVector Point = FVector::ZeroVector;
            double Best = TNumericLimits<double>::Max();
            double Heading = 0.;
            bool Found = false;
            for (int32 I=1; I<Course.Num(); ++I)
            {
                const FVector P = (Course[I-1]+Course[I])*.5;
                const double Distance = FVector::DistSquared2D(Here,P);
                if (Distance >= Best || P.Z < 130.) continue;
                const auto Sample = Island->SampleEnvironment(P);
                if (!Sample.bValid || !Sample.Water.Valid || !Sample.Water.IsCreek) continue;
                Point = FVector(P.X,P.Y,Sample.FloorZ+117.);
                Heading = (Course[I]-Course[I-1]).Rotation().Yaw;
                Best = Distance;
                Found = true;
            }
            if (!Found || !PC->GetPawn()->SetActorLocation(Point,false,nullptr,ETeleportType::TeleportPhysics)) return Fail();
            PC->SetControlRotation(FRotator(-27.,Heading,0.));
            ReviewAt = Now + 2.;
            break;
        }
        case 3:
        {
            const auto Measurement = Island->SampleEnvironment(PC->GetPawn()->GetActorLocation());
            const auto& Water = Measurement.Water;
            if (!Measurement.bValid || !Water.Valid || !Water.IsCreek || Water.HasSwell ||
                Readings.Num()<2 || Readings[0].Find(TEXT("°"))!=3 ||
                !Readings.Last().StartsWith(TEXT("Creek ")) ||
                !Readings.Last().Contains(TEXT("m/s")) || !Readings.Last().EndsWith(TEXT("cm")) ||
                Menu || PC->IsPaused()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER creek velocityCmS=%.2f depthCm=%.2f shown=%s"),
                Water.ParticleVelocity.Size2D(),Water.MeanDepth,*Readings.Last());
            Shot(TEXT("Creek"));
            break;
        }
        case 4: CleanView = true; break;
        case 5: Shot(TEXT("CleanCreek")); break;
        case 6:
            if (FParse::Param(FCommandLine::Get(),TEXT("VerifyBoots")))
            {
                PC->ToggleView();
                PC->SetControlRotation(FRotator(-79.,PC->GetControlRotation().Yaw,0.));
                ReviewAt=Now+1.;
                break;
            }
            ReviewIndex=10;
            break;
        case 7:
        {
            const auto* Gear=PC->GetPawn()->FindComponentByClass<UExplorerGear>();
            if (!Gear || !Gear->NearBody || !PC->LocalWalkState().bFirstPerson) return Fail();
            Shot(TEXT("Boots"));
            break;
        }
        case 8:
            PC->ToggleView();
            PC->SetControlRotation(FRotator(-27.,PC->GetControlRotation().Yaw,0.));
            ReviewAt=Now+1.;
            break;
        case 9:
        {
            const auto* Gear=PC->GetPawn()->FindComponentByClass<UExplorerGear>();
            if (!Gear || Gear->NearBody || PC->LocalWalkState().bFirstPerson) return Fail();
            Shot(TEXT("Restored"));
            break;
        }
        default:
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS creek instruments"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderDeep")))
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))) return Fail();
        auto* Lens = Session->Lens.Get();
        if (!Lens) return Fail();
        switch (ReviewIndex)
        {
        case 0:
            if (!Go(TEXT("Through the Lens")) || !Go(TEXT("Frame the scene"))) return Fail();
            Key(EKeys::Right); Key(EKeys::Gamepad_DPad_Up);
            if (Lens->Pan!=2.f || Lens->Tilt!=2.f) return Fail();
            break;
        case 1: Shot(TEXT("Frame")); break;
        case 2:
            Key(EKeys::SpaceBar); Key(EKeys::Escape); Key(EKeys::Escape);
            if (!At(EFieldPage::Home) || Lens->Photographing || Lens->Pan!=0.f || Lens->Tilt!=0.f ||
                !Go(TEXT("Settings")) || !Go(TEXT("Developer")) || !Go(TEXT("World tuning"))) return Fail();
            break;
        case 3: Shot(TEXT("Tuning")); break;
        case 4:
        {
            const float Initial = Island->Choppiness;
            if (!Go(TEXT("Waves & spray")) || !Go(TEXT("Choppiness")) || Initial==Island->Choppiness ||
                !Go(TEXT("Restore section")) || Island->Choppiness!=Initial) return Fail();
            break;
        }
        case 5: Shot(TEXT("Waves")); break;
        case 6: Key(EKeys::Escape); if (!Go(TEXT("Wind front"))) return Fail(); break;
        case 7: Shot(TEXT("Wind")); break;
        case 8: Key(EKeys::Escape); if (!Go(TEXT("Light & transitions"))) return Fail(); break;
        case 9: Shot(TEXT("Light")); break;
        case 10:
        {
            Key(EKeys::Escape);
            const auto Original = Island->WindVelocity;
            const float Ambience = Island->Ambience;
            if (!Go(TEXT("Air & sound")) || !Go(TEXT("Base wind")) || !Go(TEXT("Wind toward")) ||
                !Go(TEXT("Ambient sound gain")) || Island->WindVelocity == Original || Island->Ambience == Ambience ||
                !Go(TEXT("Restore section")) || Island->WindVelocity != Original || Island->Ambience != Ambience) return Fail();
            break;
        }
        case 11: Shot(TEXT("Air")); break;
        case 12:
            Key(EKeys::Escape);
            if (!Go(TEXT("Menu appearance")) || !Go(TEXT("Brass")) || !Go(TEXT("Slate"))) return Fail();
            break;
        case 13: Shot(TEXT("Palette")); break;
        case 14:
            if (!Go(TEXT("Restore section"))) return Fail();
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Go(TEXT("Wading depth")) || !At(EFieldPage::Confirm)) return Fail();
            break;
        case 15: Shot(TEXT("Wading")); break;
        case 16:
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Go(TEXT("Display")) || !Go(TEXT("Resolution"))) return Fail();
            if (!Go(TEXT("Apply")) || !At(EFieldPage::KeepDisplay)) return Fail();
            break;
        case 17:
            Shot(TEXT("Revert"));
            ReviewAt = Now + 16.;
            break;
        default:
            if (!At(EFieldPage::Settings)) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS tuning and timeout"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderOptions")))
    {
        auto* Profile = Session->Preferences.Get();
        if (!Profile) return Fail();
        auto Lower = [&](const TCHAR* Name){
            if (!Go(Name)) return false;
            Key(EKeys::Left);
            return true;
        };
        switch (ReviewIndex)
        {
        case 0:
            if (!Go(TEXT("Settings")) || !Go(TEXT("Audio")) || !Lower(TEXT("Master volume")) ||
                !Lower(TEXT("Wind")) || !Lower(TEXT("Surf & streams")) || !Lower(TEXT("Rain")) ||
                !Lower(TEXT("Footsteps & splashes"))) return Fail();
            break;
        case 1: Shot(TEXT("Mix")); break;
        case 2:
            if (!Go(TEXT("Apply")) || Profile->Trimmed.Num() < 4 || !Go(TEXT("Look sensitivity")) ||
                !Go(TEXT("Mouse")) || !Go(TEXT("Right stick")) || !Go(TEXT("Invert mouse Y")) ||
                !Go(TEXT("Extra dead zone"))) return Fail();
            break;
        case 3: Shot(TEXT("Look")); break;
        case 4:
            if (!Go(TEXT("Apply")) || !Go(TEXT("Camera")) || !Go(TEXT("Field of view")) ||
                !Go(TEXT("Cancel")) || !Go(TEXT("Interface")) || !Go(TEXT("Reset interface")) || !Go(TEXT("Apply"))) return Fail();
            Profile->ReadProfile();
            if (Profile->Options.Master != 95 || Profile->Options.Wind != 95 || Profile->Options.Stick != 105 ||
                !Profile->Options.InvertMouse || Profile->Options.FieldOfView || Profile->Options.DeadZone != 5 ||
                Profile->Trimmed.Num() < 4 || !Go(TEXT("Graphics")) || !Go(TEXT("More detail settings")) ||
                !Go(TEXT("Textures")) || !Go(TEXT("Reset changes"))) return Fail();
            break;
        case 5: Shot(TEXT("Detail")); break;
        case 6:
            if (!Go(TEXT("Cancel")) || !Go(TEXT("Display")) || !Go(TEXT("Frame limit")) ||
                !Go(TEXT("Reset changes")) || !Go(TEXT("Cancel")) || !Go(TEXT("Audio")) ||
                !Go(TEXT("Reset volume")) || !Go(TEXT("Apply")) || !Profile->Trimmed.IsEmpty()) return Fail();
            break;
        default:
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS options"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderOptics")))
    {
        switch (ReviewIndex)
        {
        case 0:
            if (!Focused(EFieldPage::Home, TEXT("Enter Windward")) || !Go(TEXT("Through the Lens"))) return Fail();
            break;
        case 1:
            if (!Go(TEXT("Field of view")) || !Go(TEXT("Focus distance")) ||
                !Go(TEXT("Aperture")) || !Go(TEXT("Exposure bias"))) return Fail();
            break;
        case 2: Shot(TEXT("Optics")); break;
        case 3:
            if (!Go(TEXT("Take photograph"))) return Fail();
            ReviewAt = Now + 2.;
            break;
        case 4:
            if (!Go(TEXT("Add to field notes")) || !Focused(EFieldPage::Write, TEXT("Edit text"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Lens, TEXT("Add to field notes"))) return Fail();
            Key(EKeys::Enter);
            break;
        case 5: Shot(TEXT("Entry")); break;
        case 6:
            if (!Go(TEXT("Edit text"))) return Fail();
            Key(EKeys::Enter);
            if (!Menu->HasKeyboardFocus() || !Go(TEXT("Save entry")) || !At(EFieldPage::Notes)) return Fail();
            break;
        case 7: Shot(TEXT("SavedNote")); break;
        case 8:
            if (!Focused(EFieldPage::Notes, TEXT("Write a note")) || Menu->Rows.Num() < 3) return Fail();
            Key(EKeys::Down);
            if (Focused(EFieldPage::Notes,TEXT("Notebook"))) Key(EKeys::Down);
            if (Menu->LatestEntry().IsEmpty() || Menu->Rows[Menu->Focus].Label.Left(24)!=Menu->LatestEntry().Left(24)) return Fail();
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Read, TEXT("Copy into new entry")) ||
                !Menu->ReviewNotePage(Menu->LatestEntry())) return Fail();
            break;
        case 9: Shot(TEXT("Record")); break;
        case 10:
            Key(EKeys::Enter);
            if (!Go(TEXT("Cancel")) || !Focused(EFieldPage::Read, TEXT("Copy into new entry")) ||
                !Menu->ReviewNotePage(Menu->LatestEntry())) return Fail();
            Key(EKeys::Escape);
            if (!At(EFieldPage::Notes) || !Menu->HasReviewFocus(Menu->Focus) ||
                Menu->Rows[Menu->Focus].Label.Left(24)!=Menu->LatestEntry().Left(24)) return Fail();
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!At(EFieldPage::Home) || !Go(TEXT("Settings")) || !Go(TEXT("Developer")) ||
                !Go(TEXT("Weather controls")) || !Go(TEXT("Passing showers")) ||
                !FMath::IsNearlyEqual(Island->RainTarget(),.52f)) return Fail();
            break;
        case 11:
            if (!Go(TEXT("Clear rain")) || Island->RainTarget() > .001f) return Fail();
            Key(EKeys::Escape);
            if (!Go(TEXT("Five Faces")) || !Go(TEXT("Ocean Tempest")) ||
                !Focused(EFieldPage::Confirm, TEXT("Cancel"))) return Fail();
            Key(EKeys::Escape);
            if (Island->HasFace() || !Focused(EFieldPage::Faces, TEXT("Ocean Tempest"))) return Fail();
            break;
        case 12:
            Key(EKeys::Escape); Key(EKeys::Escape); Key(EKeys::Escape);
            if (!Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Photographs"))) return Fail();
            break;
        case 13: Shot(TEXT("Album")); break;
        case 14:
            if (!At(EFieldPage::Album) || Menu->Rows.Num() != 3 || !Menu->HasReviewFocus(0)) return Fail();
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Print,TEXT("Write about this")) || Menu->Rows.Num() != 5) return Fail();
            break;
        case 15: Shot(TEXT("Print")); break;
        case 16:
            Key(EKeys::Escape);
            if (!At(EFieldPage::Album)) return Fail();
            break;
        case 17:
            Key(EKeys::Escape); Key(EKeys::Escape);
            if (!At(EFieldPage::Home) || !Go(TEXT("Through the Lens")) || !Go(TEXT("Frame the scene"))) return Fail();
            break;
        case 18:
        {
            if (!At(EFieldPage::Frame)) return Fail();
            const auto& Geometry = Menu->GetCachedGeometry();
            const FVector2D Center = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(.5,.5));
            const TSet<FKey> Buttons = {EKeys::LeftMouseButton};
            const FPointerEvent Click(0,Center,Center,Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            if (!Menu->OnMouseButtonDown(Geometry,Click).IsEventHandled() || !At(EFieldPage::Lens)) return Fail();
            ReviewAt = Now + 2.;
            break;
        }
        case 19:
            if (!At(EFieldPage::Lens) || !Menu->Rows.ContainsByPredicate([](const FFieldRow& Row){
                return Row.Label == TEXT("Add to field notes");
            })) return Fail();
            Shot(TEXT("MouseConfirmation"));
            break;
        case 20:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Home, TEXT("Through the Lens")) || !Go(TEXT("The Explorer’s Journal")) ||
                !Focused(EFieldPage::Journal, TEXT("Field notes")) || !Go(TEXT("Photographs")) ||
                !At(EFieldPage::Album)) return Fail();
            break;
        case 21:
            if (!At(EFieldPage::Album) || Menu->Rows.Num()!=4 || !Menu->HasReviewFocus(0)) return Fail();
            Key(EKeys::Down);
            if (!At(EFieldPage::Album) || !Menu->HasReviewFocus(1)) return Fail();
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Print, TEXT("Write about this"))) return Fail();
            Key(EKeys::Enter);
            break;
        case 22:
            if (!At(EFieldPage::Write) || !Menu->HasFocusedDescendants()) return Fail();
            Key(EKeys::Enter);
            if (!Focused(EFieldPage::Write, TEXT("Save entry")) || !Go(TEXT("Cancel")) ||
                !Focused(EFieldPage::Print, TEXT("Write about this"))) return Fail();
            Key(EKeys::Escape);
            break;
        case 23:
            if (!At(EFieldPage::Album) || !Menu->HasReviewFocus(1)) return Fail();
            Shot(TEXT("ReturnPhoto"));
            break;
        case 24:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Journal, TEXT("Photographs"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Home, TEXT("The Explorer’s Journal")) || !Go(TEXT("Settings")) ||
                !Focused(EFieldPage::Settings, TEXT("Audio")) || !Go(TEXT("Camera")) ||
                !Go(TEXT("Cancel")) || !Focused(EFieldPage::Settings, TEXT("Camera"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Home, TEXT("Settings")) || !Go(TEXT("Exit")) ||
                !Focused(EFieldPage::Confirm, TEXT("Cancel"))) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Home, TEXT("Exit"))) return Fail();
            Key(EKeys::Escape);
            break;
        case 25:
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor || !Session->Lens.IsValid() ||
                Session->Lens->Photographing || Session->Lens->OpeningIsland.IsValid()) return Fail();
            Shot(TEXT("AfterLens"));
            break;
        case 26:
            Key(EKeys::H);
            break;
        case 27:
            if (!GuideOpen) return Fail();
            Key(EKeys::H);
            break;
        default:
            if (GuideOpen || Menu || PC->IsPaused() || PC->bShowMouseCursor) return Fail();
            UE_LOG(LogTemp, Display, TEXT("WAYFINDER keyboard return verified"));
            UE_LOG(LogTemp, Display, TEXT("WAYFINDER PASS optics and journal"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if ((SavedReview && !ReviewSecondRoute && ReviewIndex==1) ||
        (Shortcuts && (!SweepPages || ReviewSecondRoute) && (ReviewIndex==1 || ReviewIndex==5)))
    {
        auto Device=GetWorld()->GetAudioDevice();
        if (!Device) return Fail();
        FAudioThread::RunCommandOnAudioThread([Device,SavedReview,Step=ReviewIndex]{
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER OUTPUT restart=%d step=%d mix=%.3f"),
                SavedReview,Step,Device->GetTransientPrimaryVolume());
        });
    }
    if (SavedReview && !ReviewSecondRoute)
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir")) || !Session->Preferences.IsValid()) return Fail();
        switch (ReviewIndex)
        {
        case 0:
            if (Session->Preferences->Options.Master!=95 || !Session->Preferences->Options.HighContrast ||
                !Go(TEXT("Settings"))) return Fail();
            Key(EKeys::Right);
            if (!Focused(EFieldPage::Settings,TEXT("Master volume")) || Menu->Rows[Menu->Focus].Value!=TEXT("95%")) return Fail();
            break;
        case 1: Shot(TEXT("SavedQuick")); break;
        case 2:
            Key(EKeys::Escape);
            if (!Go(TEXT("The Explorer’s Journal"))) return Fail();
            break;
        case 3:
            if (!Menu || !Menu->LatestEntry().StartsWith(TEXT("Windward")) || !Menu->LatestEntry().Contains(TEXT("Rain ")) ||
                (Library && !Menu->LatestEntry().EndsWith(TEXT("%   ·   First walk")))) return Fail();
            Shot(TEXT("SavedJournal"));
            break;
        case 4:
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS restart settings and field note"));
            if (Library)
            {
                Key(EKeys::Escape);
                if (!Focused(EFieldPage::Home,TEXT("The Explorer’s Journal"))) return Fail();
                ReviewSecondRoute=true;
                ReviewIndex=0;
                return true;
            }
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (Library)
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir"))) return Fail();
        switch (ReviewIndex)
        {
        case 0:
            if (!Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Photographs")) || !Menu->ReadingFiles()) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Journal,TEXT("Photographs"))) return Fail();
            break;
        case 1:
            if (!Focused(EFieldPage::Journal,TEXT("Photographs")) || !Go(TEXT("Photographs"))) return Fail();
            break;
        case 2:
        {
            if (!At(EFieldPage::Album) || !Menu->HasReviewFocus(0)) return Fail();
            const auto Pages=Menu->ReviewPages();
            if (Pages.Current()!=0 || Pages.Last()<2 || Pages.Capacity!=5) return Fail();
            auto FindPageSlider=[](auto&& Self,SWidget& Node)->SWidget*{
                if (Node.GetType()==FName(TEXT("SSlider"))) return &Node;
                auto* Children=Node.GetChildren();
                for (int32 I=0;Children && I<Children->Num();++I)
                    if (auto* Found=Self(Self,Children->GetChildAt(I).Get())) return Found;
                return nullptr;
            };
            auto* Slider=FindPageSlider(FindPageSlider,*Menu);
            if (!Slider || Slider->GetCachedGeometry().GetLocalSize().X<20.) return Fail();
            auto& Slate=FSlateApplication::Get();
            const auto Window=Slate.FindWidgetWindow(Slider->AsShared());
            if (!Window) return Fail();
            const FVector2D Point=Slider->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2D(.994,.5));
            const TSet<FKey> Held={EKeys::LeftMouseButton}, Released;
            const FPointerEvent Down(0,Point,Point,Held,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            auto Hits=Window->GetHittestGrid().GetBubblePath(Point,0.f,false,Down.GetUserIndex());
            if (Hits.IsEmpty() || Hits.Last().Widget!=Slider->AsShared()) return Fail();
            const FWidgetPath Path(MakeArrayView(Hits));
            const FPointerEvent Up(0,Point,Point,Released,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            const bool Captured=Slate.RoutePointerDownEvent(Path,Down).IsEventHandled() && Slider->HasMouseCapture() &&
                Menu->ReviewPages().Current()==0;
            if (!Slate.RoutePointerUpEvent(Path,Up).IsEventHandled() || !Captured || Slider->HasMouseCapture() ||
                Menu->ReviewPages().Current()!=Pages.Last() || !Menu->HasReviewFocus(0)) return Fail();
            break;
        }
        case 3:
        {
            const auto Pages=Menu->ReviewPages();
            Shot(TEXT("AlbumEnd"));
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER BROWSE count=%d pages=%d pointerRelease=1"),Pages.Count,Pages.Last()+1);
            break;
        }
        case 4:
        {
            const auto Pages=Menu->ReviewPages();
            Key(EKeys::End);
            const int32 LastRow=Pages.Visible(Pages.Last())-1;
            if (!Menu->HasReviewFocus(LastRow)) return Fail();
            Key(EKeys::PageDown);
            if (Menu->ReviewPages().Current()!=Pages.Last() || !Menu->HasReviewFocus(LastRow)) return Fail();
            Key(EKeys::Gamepad_LeftShoulder);
            if (Menu->ReviewPages().Current()!=Pages.Last()-1 || !Menu->HasReviewFocus(LastRow)) return Fail();
            Key(EKeys::Gamepad_RightShoulder);
            if (Menu->ReviewPages().Current()!=Pages.Last() || !Menu->HasReviewFocus(LastRow)) return Fail();
            Key(EKeys::Home);
            if (Menu->ReviewPages().Current()!=0 || !Menu->HasReviewFocus(0)) return Fail();
            Key(EKeys::PageDown);
            if (Menu->ReviewPages().Current()!=1 || !Menu->HasReviewFocus(0)) return Fail();
            Key(EKeys::PageUp);
            if (Menu->ReviewPages().Current()!=0 || !Menu->HasReviewFocus(0) || !Go(TEXT("Older photographs")) ||
                !Go(TEXT("Newer photographs")) || !Go(TEXT("Collection")) || Menu->Rows.Num()!=2 ||
                Menu->ReviewPages().Count!=0 || !Focused(EFieldPage::Album,TEXT("Collection"))) return Fail();
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            if (Menu || PC->bShowMouseCursor || PC->IsPaused()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS private library, cancel, page, filter and close"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        }
        ++ReviewIndex;
        return true;
    }
    if (Shortcuts && (!SweepPages || ReviewSecondRoute))
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir")) || !Session->Preferences.IsValid()) return Fail();
        auto* Profile=Session->Preferences.Get();
        switch (ReviewIndex)
        {
        case 0:
            if (!Go(TEXT("Settings")) || !Focused(EFieldPage::Settings,TEXT("Audio"))) return Fail();
            Key(EKeys::Down);
            if (!Focused(EFieldPage::Settings,TEXT("Graphics"))) return Fail();
            Key(EKeys::Right);
            Key(EKeys::End);
            if (!Focused(EFieldPage::Settings,TEXT("Apply"))) return Fail();
            Key(EKeys::Left);
            if (!Focused(EFieldPage::Settings,TEXT("Graphics"))) return Fail();
            Key(EKeys::Gamepad_DPad_Right);
            Key(EKeys::Gamepad_FaceButton_Top);
            if (!Focused(EFieldPage::Settings,TEXT("Graphics"))) return Fail();
            Key(EKeys::Right);
            Key(EKeys::Gamepad_FaceButton_Left);
            if (!Focused(EFieldPage::Settings,TEXT("Apply"))) return Fail();
            Key(EKeys::Home);
            if (!Focused(EFieldPage::Settings,TEXT("Graphics"))) return Fail();
            Key(EKeys::Right);
            if (!Focused(EFieldPage::Settings,TEXT("Master volume"))) return Fail();
            break;
        case 1:
            Shot(TEXT("Quick"));
            break;
        case 2:
        {
            // Route press and release to the rendered slider through Slate.
            // Keep the desktop pointer untouched in this offscreen test.
            auto FindSlider=[](auto&& Self,SWidget& Node)->SWidget*{
                if (Node.GetType()==FName(TEXT("SSlider"))) return &Node;
                auto* Children=Node.GetChildren();
                for (int32 I=0;Children && I<Children->Num();++I)
                    if (auto* Found=Self(Self,Children->GetChildAt(I).Get())) return Found;
                return nullptr;
            };
            auto* Slider=FindSlider(FindSlider,*Menu);
            if (!Slider || Slider->GetCachedGeometry().GetLocalSize().X<10.) return Fail();
            const auto Geometry=Slider->GetCachedGeometry();
            const FVector2D AtCentre=Geometry.GetAbsolutePositionAtCoordinates(FVector2D(.5,.5));
            const TSet<FKey> LeftButtons={EKeys::LeftMouseButton}, RightButtons={EKeys::RightMouseButton};
            const FPointerEvent Press(0,AtCentre,AtCentre,LeftButtons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            auto& Slate=FSlateApplication::Get();
            // Pointer routing reads a virtual cursor slot for every widget.
            // A focus path from GeneratePathToWidgetUnchecked lacks those slots.
            const auto Window=Slate.FindWidgetWindow(Slider->AsShared());
            if (!Window) return Fail();
            auto Hits=Window->GetHittestGrid().GetBubblePath(AtCentre,0.f,false,Press.GetUserIndex());
            const int32 MenuIndex=Hits.IndexOfByPredicate([this](const FWidgetAndPointer& Hit){ return Hit.Widget==Menu; });
            if (MenuIndex<1 || Hits.Last().Widget!=Slider->AsShared()) return Fail();
            const FWidgetPath Path(MakeArrayView(Hits));
            const TSet<FKey> NoButtons;
            const FPointerEvent Release(0,AtCentre,AtCentre,NoButtons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            const bool Captured=Slate.RoutePointerDownEvent(Path,Press).IsEventHandled() && Slider->HasMouseCapture();
            if (!Slate.RoutePointerUpEvent(Path,Release).IsEventHandled() || !Captured || Slider->HasMouseCapture() ||
                Menu->Rows[Menu->Focus].Value!=TEXT("50%")) return Fail();
            const FPointerEvent BackPress(0,AtCentre,AtCentre,RightButtons,EKeys::RightMouseButton,0.f,FModifierKeysState());
            if (!Slate.RoutePointerDownEvent(Path,BackPress).IsEventHandled() ||
                !Focused(EFieldPage::Confirm,TEXT("Cancel"))) return Fail();
            // The dialog has replaced the slider subtree before the next paint.
            // Release on the still-mounted menu and its hit-tested ancestors.
            const FWidgetPath Dialog(MakeArrayView(Hits.GetData(),MenuIndex+1));
            const FPointerEvent BackRelease(0,AtCentre,AtCentre,NoButtons,EKeys::RightMouseButton,0.f,FModifierKeysState());
            Slate.RoutePointerUpEvent(Dialog,BackRelease);
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Settings,TEXT("Master volume")) || Menu->Rows[Menu->Focus].Value!=TEXT("50%") ||
                !Go(TEXT("Cancel"))) return Fail();
            Key(EKeys::Right);
            Key(EKeys::Left);
            if (Menu->Rows[Menu->Focus].Value!=TEXT("95%") || Profile->Options.Master==95) return Fail();
            Key(EKeys::PageDown);
            if (!Focused(EFieldPage::Confirm,TEXT("Cancel"))) return Fail();
            break;
        }
        case 3: Shot(TEXT("Protect")); break;
        case 4:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Settings,TEXT("Master volume")) || Menu->Rows[Menu->Focus].Value!=TEXT("95%")) return Fail();
            if (!Go(TEXT("High contrast")) || !Go(TEXT("Apply")) || Profile->Options.Master!=95 || !Profile->Options.HighContrast) return Fail();
            Key(EKeys::Gamepad_RightShoulder);
            if (!Focused(EFieldPage::Audio,TEXT("Master volume"))) return Fail();
            Key(EKeys::Left);
            break;
        case 5: Shot(TEXT("Mixer")); break;
        case 6:
            Key(EKeys::PageDown);
            if (!Go(TEXT("Discard changes")) || !Focused(EFieldPage::Graphics,TEXT("Scene preset")) || Profile->Options.Master!=95) return Fail();
            Key(EKeys::PageDown);
            if (!Focused(EFieldPage::Display,TEXT("Window mode"))) return Fail();
            Key(EKeys::PageDown);
            if (!Focused(EFieldPage::Camera,TEXT("Switch perspective"))) return Fail();
            Key(EKeys::LeftBracket);
            if (!Focused(EFieldPage::Camera,TEXT("Running motion"))) return Fail();
            Key(EKeys::Left);
            break;
        case 7: Shot(TEXT("Stride")); break;
        case 8:
            Key(EKeys::RightBracket);
            if (!Focused(EFieldPage::Camera,TEXT("Switch perspective"))) return Fail();
            Key(EKeys::PageUp);
            if (!Focused(EFieldPage::Confirm,TEXT("Cancel"))) return Fail();
            Key(EKeys::Escape);
            Key(EKeys::LeftBracket);
            if (Menu->Rows[Menu->Focus].Value!=TEXT("50%") || !Go(TEXT("Cancel"))) return Fail();
            if (!Focused(EFieldPage::Settings,TEXT("Camera"))) return Fail();
            Key(EKeys::Gamepad_LeftShoulder);
            if (!At(EFieldPage::Developer)) return Fail();
            Key(EKeys::PageUp);
            if (!Focused(EFieldPage::Interface,TEXT("Field display")) || !Go(TEXT("Interface size")) ||
                !Go(TEXT("Interface size"))) return Fail();
            break;
        case 9: Shot(TEXT("Large")); break;
        case 10:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Confirm,TEXT("Cancel"))) return Fail();
            break;
        case 11: Shot(TEXT("LargeProtect")); break;
        case 12:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Interface,TEXT("Interface size")) || Menu->Rows[Menu->Focus].Value!=TEXT("130%")) return Fail();
            Key(EKeys::Escape);
            if (!Go(TEXT("Discard changes")) || Profile->Options.Scale!=100 || !Go(TEXT("Keybinds")) ||
                !Go(TEXT("Travel")) || !Go(TEXT("Forward"))) return Fail();
            Key(EKeys::Gamepad_LeftShoulder);
            if (!Focused(EFieldPage::Controls,TEXT("Forward"))) return Fail();
            Key(EKeys::PageDown);
            if (!At(EFieldPage::Interface)) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Settings,TEXT("Interface")) || !Go(TEXT("Keybinds")) ||
                !Focused(EFieldPage::Controls,TEXT("Travel"))) return Fail();
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Home,TEXT("Settings"))) return Fail();
            if (!Go(TEXT("The Explorer’s Journal")) || !Go(TEXT("Record conditions"))) return Fail();
            break;
        case 13:
            if (!At(EFieldPage::Write)) return Fail();
            if (SweepPages)
            {
                // Use the text input route. Replacing DraftNote directly would
                // conceal a misplaced insertion point or selected observation.
                for (TCHAR Letter : FString(TEXT("   ·   First walk")))
                    if (!FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(Letter,FModifierKeysState(),0,false))) return Fail();
            }
            Shot(TEXT("Observation"));
            break;
        case 14:
            Key(EKeys::Enter);
            if (!Go(TEXT("Save entry")) || !At(EFieldPage::Notes)) return Fail();
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Journal,TEXT("Record conditions"))) return Fail();
            break;
        case 15:
            if (!Menu || !Menu->LatestEntry().StartsWith(TEXT("Windward")) ||
                !Menu->LatestEntry().Contains(TEXT("Rain ")) || Menu->LatestEntry().EndsWith(TEXT("·")) ||
                (SweepPages && !Menu->LatestEntry().EndsWith(TEXT("%   ·   First walk")))) return Fail();
            Shot(TEXT("Journal"));
            break;
        case 16:
            Key(EKeys::Escape);
            if (!Focused(EFieldPage::Home,TEXT("The Explorer’s Journal"))) return Fail();
            Key(EKeys::Escape);
            break;
        case 17:
            if (Menu || PC->IsPaused() || PC->bShowMouseCursor || !Session->Lens.IsValid() ||
                Session->Lens->Photographing || Session->Lens->OpeningIsland.IsValid()) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PASS shortcuts, protected drafts, capture and release"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++ReviewIndex;
        return true;
    }
    if (SweepPages)
    {
        if (!Menu) return Fail();
        static const EFieldPage Pages[] = {EFieldPage::Home, EFieldPage::Settings, EFieldPage::Audio, EFieldPage::Graphics,
            EFieldPage::Display, EFieldPage::Camera, EFieldPage::Controls, EFieldPage::Interface, EFieldPage::Developer,
            EFieldPage::Weather, EFieldPage::Faces, EFieldPage::Inspect, EFieldPage::Journal, EFieldPage::Notes,
            EFieldPage::Write, EFieldPage::Together, EFieldPage::Lens, EFieldPage::Look, EFieldPage::Graphics};
        const int32 Index = ReviewIndex/2;
        if (Shortcuts && Index==UE_ARRAY_COUNT(Pages))
        {
            if (!Island || !Island->HasAuthority() || Island->GetNetMode()!=NM_Standalone) return Fail();
            if (ReviewIndex%2) Shot(TEXT("Streams"));
            else
            {
                Menu->Show(EFieldPage::Settings);
                if (!Go(TEXT("Developer")) || !Go(TEXT("World tuning")) || !Go(TEXT("Streams & rain"))) return Fail();
                // Read the same fields used for emission, not the display strings.
                auto Adjust=[&](const TCHAR* Label,const float& Live,float Maximum){
                    const float Before=Live;
                    if (!Go(Label)) return false;
                    if (Before>=Maximum) Key(EKeys::Left);
                    const bool Changed=Live!=Before && Live>=0.f && Live<=Maximum;
                    return Go(TEXT("Restore section")) && Live==Before && Changed;
                };
                if (!Adjust(TEXT("Creek mouth spray"),Island->MouthSpray,1.f) ||
                    !Adjust(TEXT("Boulder spray"),Island->BoulderSpray,1.f) ||
                    !Adjust(TEXT("Stream foam"),Island->StreamFoam,1.f) ||
                    !Adjust(TEXT("Wading trail opacity"),Island->BootTrailOpacity,1.f) ||
                    !Adjust(TEXT("Rain on water"),Island->RainImpactRate,120.f)) return Fail();
                Key(EKeys::Up);
                if (!Focused(EFieldPage::Tuning,TEXT("Rain on water"))) return Fail();
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER water controls changed=5 restored=5"));
            }
            ++ReviewIndex;
            return true;
        }
        if (Shortcuts && Index==UE_ARRAY_COUNT(Pages)+1)
        {
            if (ReviewIndex%2)
            {
                if (!Focused(EFieldPage::Settings,TEXT("Apply")) || Session->Preferences->Options.Master==95 ||
                    !Menu->Rows.ContainsByPredicate([](const FFieldRow& R){
                        return R.Label==TEXT("Master volume") && R.Value==TEXT("95%");
                    })) return Fail();
                Shot(TEXT("ReadyToApply"));
            }
            else
            {
                Menu->Show(EFieldPage::Settings);
                Key(EKeys::Down);
                Key(EKeys::Right);
                if (!Focused(EFieldPage::Settings,TEXT("Master volume"))) return Fail();
                Key(EKeys::Left);
                if (Menu->Rows[Menu->Focus].Value!=TEXT("95%")) return Fail();
                Key(EKeys::End);
                if (!Focused(EFieldPage::Settings,TEXT("Apply")) || Session->Preferences->Options.Master==95) return Fail();
            }
            ++ReviewIndex;
            return true;
        }
        if (Index >= UE_ARRAY_COUNT(Pages))
        {
            if (Shortcuts)
            {
                Key(EKeys::Left);
                if (!Focused(EFieldPage::Settings,TEXT("Graphics")) || !Go(TEXT("Cancel"))) return Fail();
            }
            UE_LOG(LogTemp, Display, TEXT("WAYFINDER PASS page sweep"));
            if (Shortcuts)
            {
                Menu->Show(EFieldPage::Home);
                ReviewSecondRoute=true;
                ReviewIndex=0;
                return true;
            }
            CloseFieldMenu();
            FPlatformMisc::RequestExit(false);
            return false;
        }
        if (ReviewIndex%2) Shot(FString::Printf(TEXT("Page%02d"),Index));
        else
        {
            if (At(EFieldPage::Lens))
            {
                Key(EKeys::Escape);
                // Escape returns to the title view. Only leaving the menu
                // releases the island camera (checked at the end of the tour).
                if (!Focused(EFieldPage::Home,TEXT("Through the Lens")) || !Session->Lens.IsValid() ||
                    Session->Lens->Photographing || (Shortcuts && Session->Lens->OpeningIsland.Get()!=Island)) return Fail();
            }
            if (Pages[Index] == EFieldPage::Display || Pages[Index] == EFieldPage::Graphics)
            {
                Menu->Show(EFieldPage::Settings);
                if (!Go(Pages[Index] == EFieldPage::Display ? TEXT("Display") : TEXT("Graphics"))) return Fail();
            }
            else if (Pages[Index] == EFieldPage::Lens)
            {
                Menu->Show(EFieldPage::Home);
                if (!Go(TEXT("Through the Lens"))) return Fail();
            }
            else Menu->Show(Pages[Index]);
            if (Index == 18 && !Go(TEXT("More detail settings"))) return Fail();
        }
        ++ReviewIndex;
        return true;
    }
    switch (ReviewIndex)
    {
    case 0:
        if (!At(EFieldPage::Home) || !Menu->HasKeyboardFocus() || PC->IsPaused() ||
            Menu->Rows[1].Execute || !PC->WaymarkPage(0,1).IsEmpty()) return Fail();
        FirstWorld = Island->WorldId;
        Shot(TEXT("Front"));
        break;
    case 1:
        Key(EKeys::Gamepad_DPad_Down);
        if (!Menu || Menu->Focus != 2) return Fail();
        Key(EKeys::Gamepad_FaceButton_Bottom);
        if (!At(EFieldPage::Confirm) || Menu->Focus != 0) return Fail();
        break;
    case 2: Shot(TEXT("Confirm")); break;
    case 3:
        Key(EKeys::Gamepad_FaceButton_Right);
        if (!At(EFieldPage::Home) || Menu->Focus != 2 || Island->WorldId != FirstWorld) return Fail();
        if (!Go(TEXT("Settings"))) return Fail();
        break;
    case 4: Shot(TEXT("Settings")); break;
    case 5:
        if (!Go(TEXT("Interface")) || !Go(TEXT("Field display")) || !Go(TEXT("Field display")) || !Go(TEXT("Interface size"))
            || !Go(TEXT("High contrast")) || !Go(TEXT("Reduce menu motion"))) return Fail();
        break;
    case 6: Shot(TEXT("Contrast")); break;
    case 7:
        if (!Go(TEXT("Apply")) || !At(EFieldPage::Settings) || Session->Preferences->Options.Mode != EWayfinderMode::Expedition) return Fail();
        Key(EKeys::Escape); Key(EKeys::Escape);
        if (Menu || PC->bShowMouseCursor) return Fail();
        break;
    case 8: Shot(TEXT("Expedition")); break;
    case 9:
        Key(EKeys::F10);
        break;
    case 10:
        if (!At(EFieldPage::Home) || !PC->IsPaused() || !Go(TEXT("The Explorer’s Journal"))) return Fail();
        break;
    case 11:
        if (!Go(TEXT("Save this spot"))) return Fail();
        break;
    case 12:
        if (!At(EFieldPage::Receipt) || !PC->LocalWalkState().bJourneySucceeded || !Go(TEXT("View journal"))) return Fail();
        break;
    case 13: Shot(TEXT("Journal")); break;
    case 14:
        Key(EKeys::Escape);
        if (!Go(TEXT("Begin New Journey")) || !Go(TEXT("Begin New Journey"))) return Fail();
        ReviewAt = Now + 1.5;
        break;
    case 15:
        if (!At(EFieldPage::Receipt) || !PC->LocalWalkState().bJourneySucceeded || FirstWorld == Island->WorldId ||
            PC->WaymarkPage(0,3).Num() != 2 || !Go(TEXT("View journal"))) return Fail();
        break;
    case 16:
        if (!At(EFieldPage::Journal)) return Fail();
        if (!Go(TEXT("No. 2"),true)) return Fail();
        if (!Go(TEXT("Travel"))) return Fail();
        ReviewAt = Now + 1.4;
        break;
    case 17:
        if (FirstWorld != Island->WorldId || !PC->LocalWalkState().bJourneySucceeded) return Fail();
        Key(EKeys::Escape);
        if (!Go(TEXT("Continue Journey")) || !Go(TEXT("Travel"))) return Fail();
        ReviewAt = Now + 1.5;
        break;
    case 18:
        if (FirstWorld == Island->WorldId || !PC->LocalWalkState().bJourneySucceeded) return Fail();
        Key(EKeys::Escape);
        if (!Go(TEXT("Journey Together"))) return Fail();
        break;
    case 19: Shot(TEXT("Session")); break;
    case 20:
        Key(EKeys::Escape);
        if (!Go(TEXT("Exit")) || !At(EFieldPage::Confirm)) return Fail();
        Key(EKeys::Escape); Key(EKeys::Escape);
        if (Menu || PC->bShowMouseCursor || PC->IsPaused()) return Fail();
        PC->ToggleCleanView();
        break;
    case 21: Shot(TEXT("Clean")); break;
    default:
        UE_LOG(LogTemp, Display, TEXT("WAYFINDER PASS actions"));
        FPlatformMisc::RequestExit(false);
        return false;
    }
    ++ReviewIndex;
    return true;
}
#endif
