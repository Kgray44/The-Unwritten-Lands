#include "WayfinderMenu.h"
#include "WayfinderLens.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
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
        const auto* Camera = Session->PC->PlayerCameraManager.Get();
        const auto& View = Camera->GetCameraCacheView();
        PhotoRecord = FString::Printf(TEXT("%s   ·   %.0f°   ·   bearing %.0f°"),
            *FPaths::GetCleanFilename(ShotPath), View.FOV, FRotator::ClampAxis(View.Rotation.Yaw));
        if (const auto* Island = Session->Island())
        {
            const auto Sample = Island->SampleEnvironment(View.Location);
            if (Sample.bValid)
                PhotoRecord += FString::Printf(TEXT("   ·   wind %.1f m/s   ·   rain %.0f%%"), Sample.Wind.Size(),Sample.Rain*100.f);
        }
        RegisterActiveTimer(.2f, FWidgetActiveTimerDelegate::CreateSP(this,&SWayfinderMenu::CheckShot));
        Reopen(TEXT("Checking capture…"));
    });
    Choice(TEXT("Field of view"), [this](int32 D){
        auto& Angle = Session->Lens->Angle;
        Angle = Cycle<int32>({0,20,30,40,50,60,70,80,90,100,110},Angle,D);
        Reopen({});
    }, Lens->Angle ? FString::Printf(TEXT("%d°"), Lens->Angle) : TEXT("Current"));
    Choice(TEXT("Focus distance"), [this](int32 D){
        const TArray<int32> Distances = {0,1,2,3,5,10,20,50,100,200};
        auto& Distance = Session->Lens->FocusMetres;
        Distance = Cycle(Distances,Distance,D);
        Reopen({});
    }, Lens->FocusMetres ? FString::Printf(TEXT("%d m"), Lens->FocusMetres) : TEXT("Game default"));
    if (Lens->FocusMetres)
        Choice(TEXT("Aperture"), [this](int32 D){
            const TArray<float> Stops = {1.4f,2.f,2.8f,4.f,5.6f,8.f,11.f,16.f};
            auto& Iris = Session->Lens->Iris;
            Iris = Cycle(Stops,Iris,D);
            Reopen({});
        }, FString::Printf(TEXT("f/%.1f"), Lens->Iris));
    else Add(TEXT("Aperture"),nullptr,TEXT("Set focus first"));
    Choice(TEXT("Exposure bias"), [this](int32 D){
        auto& EV = Session->Lens->Compensation;
        EV = Cycle<float>({-2.f,-1.5f,-1.f,-.5f,0.f,.5f,1.f,1.5f,2.f},EV,D);
        Reopen({});
    }, FString::Printf(TEXT("%+.1f EV"), Lens->Compensation));
    Add(TEXT("Reset lens"), [this]{ Session->Lens->ResetOptics(); Reopen({}); });
    if (!PhotoRecord.IsEmpty() && ShotPath.IsEmpty())
        Add(TEXT("Add to field notes"), [this]{
            LeaveLens();
            DraftNote = PhotoRecord;
            NoteError.Reset();
            Show(EFieldPage::Write);
        });
    Add(TEXT("Back"), [this]{ Back(); });
}

EActiveTimerReturnType SWayfinderMenu::CheckShot(double, float)
{
    if (ShotPath.IsEmpty() || Page != EFieldPage::Lens || !Session->HUD.IsValid()) return EActiveTimerReturnType::Stop;
    const bool Saved = IFileManager::Get().FileSize(*ShotPath) > 0;
    if (!Saved && FPlatformTime::Seconds() - ShotTime < 5.) return EActiveTimerReturnType::Continue;
    ShotPath.Reset();
    if (!Saved) PhotoRecord.Reset();
    Reopen(Saved ? TEXT("Photograph saved in Screenshots.") : TEXT("Could not verify the photograph."));
    return EActiveTimerReturnType::Stop;
}

void SWayfinderMenu::LeaveLens()
{
    if (!ShotPath.IsEmpty()) PhotoRecord.Reset();
    ShotPath.Reset();
    if (Session->HUD.IsValid()) Session->HUD->Viewfinder(false);
    Feedback.Reset();
}
