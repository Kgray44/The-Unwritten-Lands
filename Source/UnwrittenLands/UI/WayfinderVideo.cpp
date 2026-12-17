#include "WayfinderMenu.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"

void SWayfinderMenu::ReadVideo()
{
    auto* Settings = GEngine->GetGameUserSettings();
    CurrentSize = PendingSize = Settings->GetScreenResolution();
    CurrentMode = PendingMode = Settings->GetFullscreenMode();
    PendingCap = Settings->GetFrameRateLimit();
    PendingSync = Settings->IsVSyncEnabled();
}

void SWayfinderMenu::Video()
{
    Kicker = TEXT("SETTINGS     /     SCREEN");
    if (Page == EFieldPage::KeepDisplay)
    {
        Title = TEXT("Keep this display?");
        Detail = FString::Printf(TEXT("Reverting automatically in %d seconds."), FMath::Max(0,FMath::CeilToInt32(PreviewEnds-FPlatformTime::Seconds())));
        Add(TEXT("Revert"), [this]{ Back(); });
        Add(TEXT("Keep changes"), [this]{ FinishPreview(true); Show(EFieldPage::Settings, Category); });
        return;
    }
    Title = TEXT("Display");
    Detail = TEXT("Display changes require confirmation within 15 seconds. Esc reverts.");
    const TCHAR* Window = PendingMode == EWindowMode::Windowed ? TEXT("Windowed") :
        PendingMode == EWindowMode::WindowedFullscreen ? TEXT("Borderless") : TEXT("Fullscreen");
    Add(TEXT("Window mode"), [this]{
        PendingMode = PendingMode == EWindowMode::Windowed ? EWindowMode::WindowedFullscreen :
            PendingMode == EWindowMode::WindowedFullscreen ? EWindowMode::Fullscreen : EWindowMode::Windowed;
        if (PendingMode == EWindowMode::WindowedFullscreen) PendingSize = GEngine->GetGameUserSettings()->GetDesktopResolution();
        Show(Page, Focus);
    }, Window);
    TArray<FIntPoint> Sizes;
    if (PendingMode == EWindowMode::Windowed) UKismetSystemLibrary::GetConvenientWindowedResolutions(Sizes);
    else if (PendingMode == EWindowMode::Fullscreen) UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);
    Sizes.RemoveAll([](FIntPoint S){ return S.X < 960 || S.Y < 540; });
    const FString Label = FString::Printf(TEXT("%d × %d"), PendingSize.X, PendingSize.Y);
    if (Sizes.Num()) Add(TEXT("Resolution"), [this, Sizes]{
        PendingSize = Sizes[(Sizes.IndexOfByKey(PendingSize)+1)%Sizes.Num()];
        Show(Page, Focus);
    }, Label);
    else Add(TEXT("Resolution"), nullptr, Label);
    Add(TEXT("Frame limit"), [this]{
        const TArray<float> Rates = {0,30,45,60,90,120,144,165,240};
        PendingCap = Rates[(Rates.IndexOfByKey(PendingCap)+1)%Rates.Num()];
        Show(Page, Focus);
    }, PendingCap > 0 ? FString::Printf(TEXT("%.0f fps"), PendingCap) : TEXT("Uncapped"));
    Add(TEXT("Vertical sync"), [this]{ PendingSync = !PendingSync; Show(Page, Focus); }, PendingSync ? TEXT("On") : TEXT("Off"));
    Add(TEXT("Reset changes"), [this]{ ReadVideo(); Show(Page, Focus); });
    Add(TEXT("Apply"), [this]{ Preview(); });
    Add(TEXT("Cancel"), [this]{ Back(); });
}

void SWayfinderMenu::Preview()
{
    if (PendingMode == CurrentMode && PendingSize == CurrentSize)
    {
        FinishPreview(true);
        Back();
        return;
    }
    PreviewDisplay = true;
    PreviewEnds = FPlatformTime::Seconds() + 15.;
    UGameUserSettings::RequestResolutionChange(PendingSize.X, PendingSize.Y, PendingMode, false);
    Show(EFieldPage::KeepDisplay);
    RegisterActiveTimer(1.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWayfinderMenu::RevertTimer));
}

EActiveTimerReturnType SWayfinderMenu::RevertTimer(double, float)
{
    if (!PreviewDisplay) return EActiveTimerReturnType::Stop;
    if (FPlatformTime::Seconds() >= PreviewEnds || !Session->HUD.IsValid())
    {
        FinishPreview(false);
        Show(EFieldPage::Settings, Category);
        return EActiveTimerReturnType::Stop;
    }
    Show(EFieldPage::KeepDisplay, Focus);
    return EActiveTimerReturnType::Continue;
}

void SWayfinderMenu::FinishPreview(bool Keep)
{
    if (!GEngine) return;
    auto* Settings = GEngine->GetGameUserSettings();
    if (!Settings) return;
    if (Keep)
    {
        if (PreviewDisplay)
        {
            Settings->SetFullscreenMode(PendingMode);
            Settings->SetScreenResolution(PendingSize);
            Settings->ConfirmVideoMode();
        }
        Settings->SetFrameRateLimit(PendingCap);
        Settings->SetVSyncEnabled(PendingSync);
        // Keep the actual scene groups, including any Core preset, unchanged.
        Settings->ScalabilityQuality = Scalability::GetQualityLevels();
        Settings->ApplyNonResolutionSettings();
        Settings->SaveSettings();
    }
    else if (PreviewDisplay)
        UGameUserSettings::RequestResolutionChange(CurrentSize.X, CurrentSize.Y, CurrentMode, false);
    PreviewDisplay = false;
}

void SWayfinderMenu::Cleanup()
{
    if (Page == EFieldPage::Lens) LeaveLens();
    if (PreviewDisplay) FinishPreview(false);
    if (auto Timer = RequestTimer.Pin()) UnRegisterActiveTimer(Timer.ToSharedRef());
    RequestTimer.Reset();
}

void SWayfinderMenu::Graphics()
{
    Title = TEXT("Graphics");
    Kicker = QualityPage ? TEXT("SETTINGS     /     DETAIL") : TEXT("SETTINGS     /     SCENE");
    Detail = TEXT("Scene presets leave textures and resolution alone. Apply saves the selected groups on this device.");
    auto Group = [this](FString Name, int32& Value){
        const TCHAR* Names[] = {TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Epic"),TEXT("Cinematic")};
        Add(Name, [this, &Value]{ Value = (Value+1)%5; Show(Page,Focus); },
            Value >= 0 && Value < 5 ? Names[Value] : TEXT("Custom"));
    };
    if (!QualityPage)
    {
        int32 Preset = Levels.ShadowQuality;
        if (Levels.EffectsQuality != Preset || Levels.ReflectionQuality != Preset ||
            Levels.GlobalIlluminationQuality != Preset || Levels.PostProcessQuality != Preset) Preset = -1;
        Add(TEXT("Scene preset"), [this,Preset]{
            const int32 Level = Preset == 1 ? 2 : Preset == 2 ? 3 : 1;
            Levels.ShadowQuality = Levels.EffectsQuality = Levels.ReflectionQuality =
                Levels.GlobalIlluminationQuality = Levels.PostProcessQuality = Level;
            Show(Page,Focus);
        }, Preset == 1 ? TEXT("Performance") : Preset == 2 ? TEXT("Balanced") :
            Preset == 3 ? TEXT("High") : TEXT("Custom"));
        Group(TEXT("Shadows"), Levels.ShadowQuality);
        Group(TEXT("Lighting"), Levels.GlobalIlluminationQuality);
        Group(TEXT("Reflections"), Levels.ReflectionQuality);
        Group(TEXT("Effects"), Levels.EffectsQuality);
        Group(TEXT("Post processing"), Levels.PostProcessQuality);
        Add(TEXT("More detail settings"), [this]{ QualityPage=1; Show(Page); }, TEXT("1 / 2"));
    }
    else
    {
        Group(TEXT("View distance"), Levels.ViewDistanceQuality);
        Group(TEXT("Anti-aliasing"), Levels.AntiAliasingQuality);
        Group(TEXT("Textures"), Levels.TextureQuality);
        Group(TEXT("Foliage"), Levels.FoliageQuality);
        Group(TEXT("Shading"), Levels.ShadingQuality);
        Add(TEXT("Scene settings"), [this]{ QualityPage=0; Show(Page); }, TEXT("2 / 2"));
        Add(TEXT("Reset changes"), [this]{ Levels = OriginalLevels; Show(Page, Focus); });
    }
    Add(TEXT("Apply"), [this]{
        auto* Settings = GEngine->GetGameUserSettings();
        Settings->ScalabilityQuality = Levels;
        Scalability::SetQualityLevels(Levels);
        Settings->SaveSettings();
        Back();
    });
    Add(TEXT("Cancel"), [this]{ Back(); });
}
