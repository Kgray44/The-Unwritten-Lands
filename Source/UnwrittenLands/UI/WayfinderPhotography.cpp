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
    if (Page == EFieldPage::Frame) return;
    Detail = Feedback.IsEmpty() ? TEXT("Frame the scene to pan, tilt or toggle the grid. Photographs omit all controls.") : Feedback;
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
        PhotoTimer = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &SWayfinderMenu::CheckShot),.2f);
        Reopen(TEXT("Checking capture…"));
    });
    Add(TEXT("Frame the scene"), [this]{ Show(EFieldPage::Frame); }, TEXT("Full screen"));
    Choice(TEXT("Field of view"), [this](int32 D){
        auto& Angle = Session->Lens->Angle;
        Angle = Cycle<int32>({20,30,40,50,60,70,0,80,90,100,110},Angle,D);
        Reopen({});
    }, Lens->Angle ? FString::Printf(TEXT("%d°"), Lens->Angle) : TEXT("Current"));
    Choice(TEXT("Focus distance"), [this](int32 D){
        const TArray<int32> Distances = {1,2,0,3,5,10,20,50,100,200};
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

bool SWayfinderMenu::CheckShot(float)
{
    if (ShotPath.IsEmpty() || Page != EFieldPage::Lens || !Session->HUD.IsValid()) return false;
    const bool Saved = IFileManager::Get().FileSize(*ShotPath) > 0;
    if (!Saved && FPlatformTime::Seconds() - ShotTime < 5.) return true;
    ShotPath.Reset();
    if (!Saved) PhotoRecord.Reset();
    Reopen(Saved ? TEXT("Photograph saved in Screenshots.") : TEXT("Could not verify the photograph."));
    const float Scale = GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale();
    if (Scale > 0.f) SlatePrepass(Scale);
    return false;
}

void SWayfinderMenu::FrameKey(FKey Key, bool Repeat)
{
    auto* Lens = Session->Lens.Get();
    if (!Lens) { Back(); return; }
    if (Key==EKeys::PageUp || Key==EKeys::Gamepad_RightShoulder ||
        Key==EKeys::PageDown || Key==EKeys::Gamepad_LeftShoulder)
    {
        const int Delta=(Key==EKeys::PageUp || Key==EKeys::Gamepad_RightShoulder) ? -1 : 1;
        const auto* PC=Session->PC.Get();
        const int Current=Lens->Angle ? Lens->Angle : PC && PC->PlayerCameraManager ?
            FMath::RoundToInt(PC->PlayerCameraManager->GetFOVAngle()/10.f)*10 : 90;
        Lens->Angle=FMath::Clamp(Current+10*Delta,20,110);
    }
    else if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) Lens->Pan -= 2.f;
    else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) Lens->Pan += 2.f;
    else if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up) Lens->Tilt += 2.f;
    else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down) Lens->Tilt -= 2.f;
    else if (!Repeat)
    {
        if (Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Left)
        {
            Thirds = !Thirds;
            Show(Page);
        }
        else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::LeftMouseButton)
        {
            Show(EFieldPage::Lens);
            Choose(0);
        }
        else if (Key == EKeys::Escape || Key == EKeys::F10 || Key == EKeys::Gamepad_FaceButton_Right ||
                 Key == EKeys::Gamepad_Special_Right) Back();
    }
    Lens->Pan = FRotator::NormalizeAxis(Lens->Pan);
    Lens->Tilt = FMath::Clamp(Lens->Tilt,-85.f,85.f);
}

void SWayfinderMenu::LeaveLens()
{
    FTSTicker::RemoveTicker(PhotoTimer);
    PhotoTimer.Reset();
    if (!ShotPath.IsEmpty()) PhotoRecord.Reset();
    ShotPath.Reset();
    if (Session->HUD.IsValid()) Session->HUD->Viewfinder(false);
    Feedback.Reset();
}
