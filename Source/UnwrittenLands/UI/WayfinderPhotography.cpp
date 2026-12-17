#include "WayfinderMenu.h"
#include "WayfinderLens.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

void SWayfinderMenu::LensPage()
{
    Title = TEXT("Through the Lens");
    Kicker = TEXT("PHOTOGRAPHY     /     LOCAL");
    auto* Lens = Session->Lens.Get();
    if (!Lens)
    {
        Detail = TEXT("The view is unavailable.");
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    Detail = Feedback.IsEmpty() ? TEXT("Frame your shot before opening the lens. The photograph omits all controls.") : Feedback;
    Add(TEXT("Take photograph"), [this]{
        if (FScreenshotRequest::IsScreenshotRequested() || !ShotPath.IsEmpty() ||
            !Session->PC->PlayerCameraManager) return;
        Session->PC->Photograph();
        if (!FScreenshotRequest::IsScreenshotRequested()) { Reopen(TEXT("Capture unavailable.")); return; }
        ShotPath = FScreenshotRequest::GetFilename();
        ShotTime = FPlatformTime::Seconds();
        RegisterActiveTimer(.2f, FWidgetActiveTimerDelegate::CreateSP(this,&SWayfinderMenu::CheckShot));
        Reopen(TEXT("Checking capture…"));
    });
    Add(TEXT("Field of view"), [this]{
        auto& Angle = Session->Lens->Angle;
        Angle = Angle >= 110 ? 0 : Angle ? Angle+10 : 20;
        Reopen({});
    }, Lens->Angle ? FString::Printf(TEXT("%d°"), Lens->Angle) : TEXT("Current"));
    Add(TEXT("Focus distance"), [this]{
        const TArray<int32> Distances = {0,1,2,3,5,10,20,50,100,200};
        auto& Distance = Session->Lens->FocusMetres;
        Distance = Distances[(Distances.IndexOfByKey(Distance)+1)%Distances.Num()];
        Reopen({});
    }, Lens->FocusMetres ? FString::Printf(TEXT("%d m"), Lens->FocusMetres) : TEXT("Game default"));
    if (Lens->FocusMetres)
        Add(TEXT("Aperture"), [this]{
            const TArray<float> Stops = {1.4f,2.f,2.8f,4.f,5.6f,8.f,11.f,16.f};
            auto& Iris = Session->Lens->Iris;
            Iris = Stops[(Stops.IndexOfByKey(Iris)+1)%Stops.Num()];
            Reopen({});
        }, FString::Printf(TEXT("f/%.1f"), Lens->Iris));
    else Add(TEXT("Aperture"),nullptr,TEXT("Set focus first"));
    Add(TEXT("Exposure bias"), [this]{
        auto& EV = Session->Lens->Compensation;
        EV = EV >= 2.f ? -2.f : EV+.5f;
        Reopen({});
    }, FString::Printf(TEXT("%+.1f EV"), Lens->Compensation));
    Add(TEXT("Reset lens"), [this]{ Session->Lens->ResetOptics(); Reopen({}); });
    Add(TEXT("Back"), [this]{ Back(); });
}

EActiveTimerReturnType SWayfinderMenu::CheckShot(double, float)
{
    if (ShotPath.IsEmpty() || Page != EFieldPage::Lens || !Session->HUD.IsValid()) return EActiveTimerReturnType::Stop;
    const bool Saved = IFileManager::Get().FileSize(*ShotPath) > 0;
    if (!Saved && FPlatformTime::Seconds() - ShotTime < 5.) return EActiveTimerReturnType::Continue;
    ShotPath.Reset();
    Reopen(Saved ? TEXT("Photograph saved in Screenshots.") : TEXT("Could not verify the photograph."));
    return EActiveTimerReturnType::Stop;
}

void SWayfinderMenu::LeaveLens()
{
    ShotPath.Reset();
    if (Session->HUD.IsValid()) Session->HUD->Viewfinder(false);
    Feedback.Reset();
}
