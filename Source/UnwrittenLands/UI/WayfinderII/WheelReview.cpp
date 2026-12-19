#include "../WayfinderHUD.h"
#if WITH_EDITOR
#include "GestureWheel.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Widgets/SViewport.h"

void AWayfinderHUD::StartWheelReview()
{
    FString Root;
    const auto* Args=FCommandLine::Get();
    if (GetWorld()->WorldType!=EWorldType::Game || GetNetMode()!=NM_Standalone ||
        !FParse::Param(Args,TEXT("WheelReview")) || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
        !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("WaymarkTest")) ||
        !FParse::Param(Args,TEXT("SaveToUserDir")) || !FParse::Value(Args,TEXT("UserDir="),Root) ||
        !FPaths::GetCleanFilename(Root).StartsWith(TEXT("WayfinderTest-")) ||
        FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return;
    const FString Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD"));
    const auto Folder=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    if (Folder.IsEmpty() || !FPaths::IsSamePath(FPaths::GetPath(Root),Folder/TEXT("Tests")) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Root)) return;
    struct FViewerCheck
    {
        uint32 Version=0;
        FString First;
        bool Interrupted=false;
        FGuid Portrait;
        TWeakObjectPtr<ACharacter> Walker;
        double ResumeDeadline=0.;
    };
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,
        [this,Signal,Stage=FParse::Param(Args,TEXT("WheelTiming")) ? 0 : -7,Start=FPlatformTime::Seconds(),Next=0.,Opened=0.,Frame=0,Viewer=MakeShared<FViewerCheck>(),Timers=TArray<float>()](float Dt) mutable {
        const double Now=FPlatformTime::Seconds();
        auto Fail=[&]{
            UE_LOG(LogTemp,Error,TEXT("WII FAIL stage=%d"),Stage);
            FPlatformMisc::RequestExit(false);
            return false;
        };
        if (Now>Start+130. || !Session || !Session->PC.IsValid() || !Viewport.IsValid() ||
            IFileManager::Get().FileExists(*Signal) || (Now>Start+40. && !Session->IsReady())) return Fail();
        if (!Session->IsReady() || GetWorld()->GetTimeSeconds()<3. || FScreenshotRequest::IsScreenshotRequested()) return true;
        auto* PC=Session->PC.Get();
        const auto Expression=FieldActions::Read(PC->GetCharacter());
        const auto G=Expression.Gesture;
        auto Shot=[](FString Label){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Label+TEXT(".png")),true,false);
        };
        if (Now<Next)
        {
            // Reserve samples for the seat transition and rise even at high FPS.
            const int Limit=Stage<6 ? 12 : Stage<8 ? 20 : Stage<10 ? 39 :
                Stage<13 ? 49 : Stage<15 ? 64 : Stage<18 ? 73 : 90;
            if (Stage>1 && Stage<=18 && Frame<Limit && FParse::Param(FCommandLine::Get(),TEXT("WheelReel")))
            {
                UE_LOG(LogTemp,Display,TEXT("WII frame=%d time=%.6f stage=%d"),Frame,Now,Stage);
                Shot(FString::Printf(TEXT("Film%03d"),Frame++));
            }
            return true;
        }
        auto& App=FSlateApplication::Get();
        auto Press=[&](FKey K){
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));
        };
        auto Up=[&](FKey K){ App.ProcessKeyUpEvent(FKeyEvent(K,FModifierKeysState(),0,false,0,0)); };
        auto Tap=[&](FKey K){
            App.ProcessKeyDownEvent(FKeyEvent(K,FModifierKeysState(),0,false,0,0));
            Up(K);
        };
        auto Open=[&](EFieldPage Page,const TCHAR* Title){
            if (!Menu || Menu->Page!=Page || !Menu->HasKeyboardFocus()) return false;
            for (int I=0;I<Menu->Rows.Num();++I)
            {
                if (Menu->Rows.IsValidIndex(Menu->Focus) && Menu->Rows[Menu->Focus].Label==Title)
                { Tap(EKeys::Enter); return true; }
                Tap(EKeys::Down);
            }
            return false;
        };
        const auto Key=PC->BoundKey(EKeys::E);
        const bool Active=Wheel && Wheel->HasKeyboardFocus() && Viewport->IgnoreInput() && !PC->IsPaused();
        const bool Free=!Menu && !Wheel && !PC->IsPaused() && !Viewport->IgnoreInput() && !PC->bShowMouseCursor;
        using Kind=EExplorerGesture;
        if (FParse::Param(FCommandLine::Get(),TEXT("WheelTiming")))
        {
            if (Stage>5) { UE_LOG(LogTemp,Display,TEXT("WII TIMING END")); FPlatformMisc::RequestExit(false); return false; }
            if (Stage%3==1 && Timers.Num()==8)
            {
                if (!Active || !Wheel->FirstPaint) return Fail();
                UE_LOG(LogTemp,Display,TEXT("WII input-to-paint ms=%.3f"),1000.*(Wheel->FirstPaint-Opened));
                Tap(Stage==1 ? EKeys::Up : EKeys::Down);
            }
            if (Timers.Num()>=25 && (Stage%3==1 ? !Active || Wheel->Selection()!=(Stage==1 ? 0 : 3) : !Free))
                return Fail();
            Timers.Add(Dt*1000.f);
            if (Timers.Num()<145) return true;
            if (Stage%3==1 ? !Active : !Free) return Fail();
            Timers.RemoveAt(0,25);
            Timers.Sort();
            UE_LOG(LogTemp,Display,TEXT("WII timing=%d active=%d n=120 p50=%.2f p95=%.2f p99=%.2f MiB=%.1f"),
                Stage,Active,Timers[59],Timers[113],Timers[118],FPlatformMemory::GetStats().UsedPhysical/1048576.);
            Timers.Reset();
            if (Stage%3==0) { Opened=FPlatformTime::Seconds(); Press(Key); }
            if (Stage%3==1) { Tap(EKeys::Escape); Up(Key); }
            ++Stage;
            return true;
        }
        // The standalone book pauses the world. Portrait uses game seconds,
        // so let the original pose expire naturally after leaving settings.
        if (Stage==61)
        {
            if (!Free || !Viewer->Walker.IsValid() || Viewer->Walker.Get()!=PC->GetCharacter() ||
                Now>Viewer->ResumeDeadline) return Fail();
            if (G==Kind::Portrait && Expression.Ticket==Viewer->Portrait) return true;
            if (G!=Kind::Idle) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WII input ready after portrait"));
        }
        if (Stage==40 && (!Menu || Menu->Page!=EFieldPage::Print ||
            Menu->ReviewGeneration()!=Viewer->Version+(Menu->ReadingFiles() ? 0u : 1u))) return Fail();
        if (Stage>25 && Menu && Menu->ReadingFiles()) return true;
        UE_LOG(LogTemp,Display,TEXT("WII stage=%d open=%d active=%d free=%d gesture=%d capture=%d"),
            Stage,IsGestureWheelOpen(),Active,Free,int(G),int(Viewport->GetMouseCaptureMode()));
        const auto View=Viewport->GetGameViewportWidget();
        UE_LOG(LogTemp,Display,TEXT("WII focus=%d captured=%d wheelCaptured=%d lock=%d hide=%d"),
            View && View->HasKeyboardFocus(),View && View->HasMouseCapture(),
            Wheel && Wheel->HasMouseCapture(),int(Viewport->GetMouseLockMode()),Viewport->HideCursorDuringCapture());
        Next=Now+.5;
        switch (Stage)
        {
        case -7: TryFrontDoor(); Next=Now+1.; break;
        case -6: if (!Menu || !Session->FrontDoor) return Fail(); Shot(TEXT("Landing")); break;
        case -5: Tap(EKeys::Enter); break;
        case -4: if (!Free) return Fail(); Press(EKeys::F10); break;
        case -3: if (!Menu || !PC->IsPaused()) return Fail(); Shot(TEXT("Pause")); break;
        case -2: Tap(EKeys::Escape); break;
        case -1:
        {
            if (!Free) return Fail();
            if (FParse::Param(FCommandLine::Get(),TEXT("WheelRemap")))
            {
                FString Reason;
                if (!PC->BindLocalKey(EKeys::E,EKeys::Q,Reason) || PC->BoundKey(EKeys::E)!=EKeys::Q) return Fail();
            }
            break;
        }
        case 0: if (!Free) return Fail(); Shot(TEXT("World")); break;
        case 1: Press(Key); break;
        case 2: if (!Active) return Fail(); Shot(TEXT("Neutral")); break;
        case 3: Up(Key); break;
        case 4: if (!Free || G!=Kind::Idle) return Fail(); Press(Key); break;
        case 5:
        {
            if (!Active) return Fail();
            const auto& Geo=Wheel->GetCachedGeometry();
            const FVector2D At=Geo.LocalToAbsolute(Geo.GetLocalSize()*.5f);
            const TSet<FKey> Buttons;
            App.ProcessMouseMoveEvent(FPointerEvent(0,At-FVector2D(0,90),At,Buttons,EKeys::Invalid,0,FModifierKeysState()));
            break;
        }
        case 6: if (!Active || Wheel->Selection()!=0) return Fail(); Shot(TEXT("WaveAim")); break;
        case 7: Up(Key); break;
        case 8: if (!Free || G!=Kind::Wave) return Fail(); Shot(TEXT("Wave")); Next=Now+2.9; break;
        case 9: Press(EKeys::Gamepad_Special_Left); break;
        case 10: if (!Active) return Fail();
            App.ProcessAnalogInputEvent(FAnalogInputEvent(EKeys::Gamepad_RightY,FModifierKeysState(),0,false,0,0,-1.f));
            break;
        case 11: if (!Active || Wheel->Selection()!=3) return Fail(); Shot(TEXT("SeatAim")); break;
        case 12: Up(EKeys::Gamepad_Special_Left); Next=Now+1.; break;
        case 13: if (!Free || (G!=Kind::Sit && G!=Kind::Idle)) return Fail();
            Shot(G==Kind::Sit ? TEXT("Seated") : TEXT("Refused")); break;
        case 14: Press(Key); break;
        case 15: if (!Active) return Fail(); Tap(EKeys::Right); break;
        case 16: Shot(TEXT("Step")); break;
        case 17: if (G==Kind::Sit) Up(Key); else Tap(EKeys::Escape); Next=Now+1.; break;
        case 18: if (!Free || G!=Kind::Idle) return Fail(); Press(Key); break;
        case 19: if (!Active) return Fail(); Tap(EKeys::Gamepad_DPad_Left); Tap(EKeys::Gamepad_FaceButton_Right); Up(Key); break;
        case 20: if (!Free || G!=Kind::Idle) return Fail();
            Session->Preferences->Options.HighContrast=true;
            Session->Preferences->Options.Scale=130;
            Press(EKeys::F10); break;
        case 21:
            if (!Open(EFieldPage::Home,TEXT("Gestures"))) return Fail();
            break;
        case 22: if (!Active) return Fail(); Tap(EKeys::Left); break;
        case 23: Shot(TEXT("Contrast")); break;
        case 24: Tap(EKeys::Enter); break;
        case 25: if (!Free || G!=Kind::Portrait || !Expression.Ticket.IsValid()) return Fail();
            Viewer->Portrait=Expression.Ticket;
            Viewer->Walker=PC->GetCharacter();
            UE_LOG(LogTemp,Display,TEXT("WII END neutral mouse-wave pad-aim cancel toggle-confirm"));
            if (!FParse::Param(FCommandLine::Get(),TEXT("WheelPages")))
            {
                FPlatformMisc::RequestExit(false);
                return false;
            }
            Press(EKeys::F10);
            break;
        case 26: if (!Open(EFieldPage::Home,TEXT("The Explorer’s Journal"))) return Fail(); break;
        case 27: if (!Menu || Menu->Page!=EFieldPage::Journal) return Fail(); Shot(TEXT("LargeJournal")); break;
        case 28: Tap(EKeys::Escape); break;
        case 29:
            Session->Preferences->Options.HighContrast=false;
            Session->Preferences->Options.Scale=100;
            if (!Open(EFieldPage::Home,TEXT("Through the Lens"))) return Fail();
            break;
        case 30: if (!Open(EFieldPage::Lens,TEXT("Frame the scene"))) return Fail(); break;
        case 31:
            if (!Menu || Menu->Page!=EFieldPage::Frame) return Fail();
            Tap(EKeys::Gamepad_RightShoulder);
            Tap(EKeys::SpaceBar);
            break;
        case 32: Shot(TEXT("Finder")); break;
        case 33: Tap(EKeys::Enter); Next=Now+1.5; break;
        case 34:
            if (!Open(EFieldPage::Lens,TEXT("Take photograph"))) return Fail();
            Next=Now+1.5;
            break;
        case 35:
            if (!Menu || Menu->Page!=EFieldPage::Lens) return Fail();
            Tap(EKeys::Escape);
            if (!Open(EFieldPage::Home,TEXT("The Explorer’s Journal"))) return Fail(); break;
        case 36: if (!Menu || Menu->Page!=EFieldPage::Journal) return Fail(); Shot(TEXT("Journal")); break;
        case 37: if (!Open(EFieldPage::Journal,TEXT("Photographs"))) return Fail(); break;
        case 38: if (!Menu || Menu->Page!=EFieldPage::Album || Menu->Rows.Num()<3) return Fail(); Shot(TEXT("Album")); break;
        case 39:
            if (!Menu || Menu->Page!=EFieldPage::Album || Menu->Rows.Num()<4) return Fail();
            Tap(EKeys::Enter);
            Viewer->First=Menu->ReviewPrintName();
            if (!Menu || Menu->Page!=EFieldPage::Print || !Menu->ReadingFiles() ||
                !Menu->HasReviewFocus(0) || Menu->Rows[0].Label!=TEXT("Back")) return Fail();
            Tap(EKeys::Escape);
            if (!Menu || Menu->Page!=EFieldPage::Album || !Menu->HasReviewFocus(0)) return Fail();
            Tap(EKeys::Down);
            if (!Menu->HasReviewFocus(1)) return Fail();
            Tap(EKeys::Enter);
            if (!Menu || Menu->Page!=EFieldPage::Print || !Menu->ReadingFiles() ||
                Viewer->First.IsEmpty() || Menu->ReviewPrintName()==Viewer->First) return Fail();
            Viewer->Version=Menu->ReviewGeneration();
            Menu->ReviewBeforeUpload=[Viewer](SWayfinderMenu& Book){
                auto KeyTap=[](FKey Button){
                    auto& Slate=FSlateApplication::Get();
                    Slate.ProcessKeyDownEvent(FKeyEvent(Button,FModifierKeysState(),0,false,0,0));
                    Slate.ProcessKeyUpEvent(FKeyEvent(Button,FModifierKeysState(),0,false,0,0));
                };
                if (Book.ReviewGeneration()!=Viewer->Version || !Book.ReadingFiles() ||
                    !Book.ReviewUploadedName.IsEmpty()) return;
                KeyTap(EKeys::Escape);
                if (Book.Page!=EFieldPage::Album || !Book.HasReviewFocus(1)) return;
                KeyTap(EKeys::Up);
                if (!Book.HasReviewFocus(0)) return;
                KeyTap(EKeys::Enter);
                if (Book.Page!=EFieldPage::Print || Book.ReviewPrintName()!=Viewer->First ||
                    !Book.ReadingFiles()) return;
                Viewer->Version=Book.ReviewGeneration();
                Viewer->Interrupted=true;
            };
            break;
        case 40:
        {
            int32 Width=0,Height=0;
            PC->GetViewportSize(Width,Height);
            if (!Viewer->Interrupted || !Menu || Menu->Page!=EFieldPage::Print || Menu->Rows.Num()<2 ||
                Menu->ReviewUploadedName!=Viewer->First || Menu->ReviewUploadedSize!=FIntPoint(Width,Height) ||
                !Menu->HasReviewFocus(0) || Menu->Rows[0].Label!=TEXT("Write about this")) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WII PRINT queued and decoded cancellation, alternate image %dx%d, focus restored"),Width,Height);
            Shot(TEXT("Print"));
            break;
        }
        case 41: Tap(EKeys::Escape); break;
        case 42: Tap(EKeys::Escape); break;
        case 43: Tap(EKeys::Escape); break;
        case 44: if (!Open(EFieldPage::Home,TEXT("Settings"))) return Fail(); break;
        case 45: if (!Menu || Menu->Page!=EFieldPage::Settings) return Fail(); Shot(TEXT("Settings")); break;
        case 46: Tap(EKeys::Escape); break;
        case 47: Tap(EKeys::Escape); break;
        case 48:
            if (!Free) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WII PAGES END"));
            if (FParse::Param(FCommandLine::Get(),TEXT("WheelInput")))
            {
                if (WayfinderII::ReadGestureInput(*Session->GestureFile)!=WayfinderII::EGestureInput::Missing)
                    return Fail();
                Press(EKeys::F10);
                break;
            }
            FPlatformMisc::RequestExit(false);
            return false;
        case 49: if (!Open(EFieldPage::Home,TEXT("Settings"))) return Fail(); break;
        case 50: if (!Open(EFieldPage::Settings,TEXT("Interface"))) return Fail(); break;
        case 51: if (!Open(EFieldPage::Interface,TEXT("Gesture input"))) return Fail(); break;
        case 52: if (!Open(EFieldPage::GestureInput,TEXT("Press and confirm"))) return Fail(); break;
        case 53: if (!Open(EFieldPage::GestureInput,TEXT("Cancel"))) return Fail(); break;
        case 54:
            if (Session->PressToOpen() ||
                WayfinderII::ReadGestureInput(*Session->GestureFile)!=WayfinderII::EGestureInput::Missing ||
                !Open(EFieldPage::Interface,TEXT("Gesture input"))) return Fail();
            break;
        case 55: if (!Open(EFieldPage::GestureInput,TEXT("Press and confirm"))) return Fail(); break;
        case 56: Shot(TEXT("PressMode")); break;
        case 57: if (!Open(EFieldPage::GestureInput,TEXT("Apply"))) return Fail(); break;
        case 58:
            if (!Session->PressToOpen()) return Fail();
            Session->LoadGestureInput();
            if (!Session->PressToOpen()) return Fail();
            Tap(EKeys::Escape);
            break;
        case 59: Tap(EKeys::Escape); break;
        case 60: Tap(EKeys::Escape); Viewer->ResumeDeadline=Now+8.; break;
        case 61: if (!Free || G!=Kind::Idle) return Fail(); Press(Key); break;
        case 62: if (!Active) return Fail(); Up(Key); break;
        case 63:
            if (!Active) return Fail();
            Tap(EKeys::Up);
            App.ProcessKeyDownEvent(FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0));
            Tap(EKeys::Right);
            if (!Wheel || Wheel->Selection()!=1) return Fail();
            Tap(EKeys::Gamepad_DPad_Left);
            if (!Wheel || Wheel->Selection()!=0) return Fail();
            Up(EKeys::Enter);
            break;
        case 64:
            if (!Active || G!=Kind::Idle || Wheel->Selection()!=0 || !View) return Fail();
            App.SetKeyboardFocus(View,EFocusCause::SetDirectly);
            break;
        case 65: if (!Free || G!=Kind::Idle) return Fail(); Press(EKeys::Gamepad_Special_Left); break;
        case 66: if (!Active) return Fail(); Up(EKeys::Gamepad_Special_Left); break;
        case 67:
            if (!Active) return Fail();
            Tap(EKeys::Gamepad_DPad_Up);
            Tap(EKeys::Gamepad_FaceButton_Bottom);
            break;
        case 68:
            if (!Free || G!=Kind::Wave) return Fail();
            UE_LOG(LogTemp,Display,TEXT("WII INPUT END cancel apply reload changed-aim focus-loss pad-confirm"));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        ++Stage;
        return true;
    }));
}
#endif
