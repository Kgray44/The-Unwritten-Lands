#include "WayfinderMenu.h"
#include "WayfinderII/RenderScale.h"
#include "../Radiance/Raster.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    struct FWayfinderScaleDriver
    {
        IConsoleVariable* Group = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ResolutionQuality"));
        IConsoleVariable* Screen = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));

        static bool AllowsScale(IConsoleVariable* Variable)
        {
            if (!Variable) return false;
            const auto Flags = Variable->GetFlags();
            return (Flags & ECVF_ReadOnly)==0 && (Flags & ECVF_SetByMask)<=ECVF_SetByScalability;
        }

        bool CanSaveGroups() const
        {
            return AllowsScale(Group) && !Scalability::IsTemporaryQualityLevelActive();
        }

        bool Writable() const
        {
            if (!GEngine || !CanSaveGroups() || !AllowsScale(Screen)) return false;
            FDynamicResolutionStateInfos Info{};
            GEngine->GetDynamicResolutionCurrentStateInfos(Info);
            return Info.Status==EDynamicResolutionStatus::Disabled ||
                Info.Status==EDynamicResolutionStatus::Unsupported;
        }

        float Percentage() const { return Screen->GetFloat(); }
        void SetPercentage(float Value) const { Screen->Set(Value,ECVF_SetByScalability); }
        Scalability::FQualityLevels Read() const { return Scalability::GetQualityLevels(); }
        void Write(const Scalability::FQualityLevels& Value) const { Scalability::SetQualityLevels(Value); }
    };

    FString WayfinderScaleLabel(float Value)
    {
        if (Value==0.f) return TEXT("Auto");
        if (Value==100.f) return TEXT("Native 100%");
        if (Value==75.f || Value==85.f) return FString::Printf(TEXT("%.0f%%"),Value);
        return FString::Printf(TEXT("Custom %.2f%%"),Value);
    }
}

void SWayfinderMenu::ReadVideo()
{
    auto* Settings = GEngine->GetGameUserSettings();
    CurrentSize = PendingSize = Settings->GetScreenResolution();
    CurrentMode = PendingMode = Settings->GetFullscreenMode();
    if (auto* Viewport = Session->PC->GetWorld()->GetGameViewport(); Viewport && Viewport->Viewport)
    {
        const FIntPoint Live = Viewport->Viewport->GetSizeXY();
        if (Live.X > 0 && Live.Y > 0) CurrentSize = PendingSize = Live;
        CurrentMode = PendingMode = Viewport->Viewport->GetWindowMode();
    }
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
        Add(TEXT("Keep changes"), [this]{ FinishPreview(true); Applied=TEXT("Display changes kept."); Show(EFieldPage::Settings, Category); });
        return;
    }
    Title = TEXT("Display");
    Detail = TEXT("Display changes require confirmation within 15 seconds. Esc reverts.");
    const TCHAR* Window = PendingMode == EWindowMode::Windowed ? TEXT("Windowed") :
        PendingMode == EWindowMode::WindowedFullscreen ? TEXT("Borderless") : TEXT("Fullscreen");
    Choice(TEXT("Window mode"), [this](int32 D){
        PendingMode = Cycle<EWindowMode::Type>({EWindowMode::Windowed,EWindowMode::WindowedFullscreen,EWindowMode::Fullscreen}, PendingMode,D);
        if (PendingMode == CurrentMode) PendingSize = CurrentSize;
        else if (PendingMode == EWindowMode::WindowedFullscreen)
        {
            const auto Desktop = GEngine->GetGameUserSettings()->GetDesktopResolution();
            PendingSize = Desktop.X > 0 && Desktop.Y > 0 ? Desktop : CurrentSize;
        }
        Show(Page, Focus);
    }, Window);
    TArray<FIntPoint> Sizes;
    if (PendingMode == EWindowMode::Windowed)
    {
        UKismetSystemLibrary::GetConvenientWindowedResolutions(Sizes);
        // Headless displays and non-standard aspect ratios may yield no suggestions.
        FIntPoint Limit = GEngine->GetGameUserSettings()->GetDesktopResolution();
        if (Limit.X < 960 || Limit.Y < 540) Limit = CurrentSize;
        const FIntPoint Common[] = {{960,540},{1024,576},{1152,648},{1280,720},{1366,768},
            {1600,900},{1920,1080},{2560,1440},{3440,1440},{3840,2160}};
        for (const auto Size : Common)
            if (Size.X <= Limit.X && Size.Y <= Limit.Y) Sizes.AddUnique(Size);
        if (CurrentMode == EWindowMode::Windowed) Sizes.AddUnique(CurrentSize);
    }
    else if (PendingMode == EWindowMode::Fullscreen) UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);
    Sizes.RemoveAll([](FIntPoint S){ return S.X < 960 || S.Y < 540; });
    Sizes.Sort([](FIntPoint A, FIntPoint B){ return A.X == B.X ? A.Y < B.Y : A.X < B.X; });
    if (!Sizes.IsEmpty() && !Sizes.Contains(PendingSize) && PendingMode != CurrentMode)
    {
        PendingSize = Sizes.Last();
        for (const auto Size : Sizes)
            if (Size.X >= CurrentSize.X && Size.Y >= CurrentSize.Y) { PendingSize = Size; break; }
    }
    const FString Label = FString::Printf(TEXT("%d × %d"), PendingSize.X, PendingSize.Y);
    if (Sizes.Num()) Choice(TEXT("Resolution"), [this, Sizes](int32 D){
        PendingSize = Cycle(Sizes,PendingSize,D);
        Show(Page, Focus);
    }, Label);
    else Add(TEXT("Resolution"), nullptr, Label);
    Choice(TEXT("Frame limit"), [this](int32 D){
        const TArray<float> Rates = {0,30,45,60,90,120,144,165,240};
        PendingCap = Cycle(Rates,PendingCap,D);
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
        SavedSettings();
        return;
    }
    PreviewDisplay = true;
    PreviewEnds = FPlatformTime::Seconds() + 15.;
    UGameUserSettings::RequestResolutionChange(PendingSize.X, PendingSize.Y, PendingMode, false);
    Show(EFieldPage::KeepDisplay);
    Countdown = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &SWayfinderMenu::RevertTimer),.25f);
}

bool SWayfinderMenu::RevertTimer(float)
{
    if (!PreviewDisplay) return false;
    if (FPlatformTime::Seconds() >= PreviewEnds || !Session->HUD.IsValid())
    {
        Countdown.Reset();
        FinishPreview(false);
        Applied=TEXT("Time expired. Your previous display has been restored.");
        Show(EFieldPage::Settings, Category);
        return false;
    }
    if (Description && Page == EFieldPage::KeepDisplay)
        Description->SetText(FText::FromString(FString::Printf(TEXT("Reverting automatically in %d seconds."),
            FMath::Max(0,FMath::CeilToInt32(PreviewEnds-FPlatformTime::Seconds())))));
    return true;
}

void SWayfinderMenu::FinishPreview(bool Keep)
{
    FTSTicker::RemoveTicker(Countdown);
    Countdown.Reset();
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
        // Save only display properties if SaveSettings would persist a forced scale.
        if (FWayfinderScaleDriver{}.CanSaveGroups()) Settings->SaveSettings();
        else Settings->SaveConfig(CPF_Config,*GGameUserSettingsIni);
    }
    else if (PreviewDisplay)
        UGameUserSettings::RequestResolutionChange(CurrentSize.X, CurrentSize.Y, CurrentMode, false);
    PreviewDisplay = false;
}

void SWayfinderMenu::Cleanup()
{
    CancelRead();
    if (Fitting) CloseWardrobe();
    if (Page == EFieldPage::Lens || Page == EFieldPage::Frame) LeaveLens();
    if (PreviewDisplay) FinishPreview(false);
    FTSTicker::RemoveTicker(RequestTimer);
    RequestTimer.Reset();
}

void SWayfinderMenu::Graphics()
{
    Title = TEXT("Graphics");
    Kicker = QualityPage ? TEXT("SETTINGS     /     DETAIL") : TEXT("SETTINGS     /     SCENE");
    Detail = TEXT("Scene presets leave textures and resolution alone. Apply saves the selected groups on this device.");
    const FWayfinderScaleDriver ScaleDriver;
    if (!ScaleDriver.CanSaveGroups())
        Detail = TEXT("Graphics are temporarily overridden. Reopen Graphics after the override ends to apply changes.");
    else if (!ScaleDriver.Writable())
        Detail = TEXT("Another setting controls internal resolution. You can still adjust scene detail.");
    auto Group = [this](FString Name, int32& Value){
        const TCHAR* Names[] = {TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Epic"),TEXT("Cinematic")};
        Choice(Name, [this, &Value](int32 D){ Value = (Value+D+5)%5; Show(Page,Focus); },
            Value >= 0 && Value < 5 ? Names[Value] : TEXT("Custom"));
    };
    if (!QualityPage)
    {
        int32 Preset = Levels.ShadowQuality;
        if (Levels.EffectsQuality != Preset || Levels.ReflectionQuality != Preset ||
            Levels.GlobalIlluminationQuality != Preset || Levels.PostProcessQuality != Preset) Preset = -1;
        Choice(TEXT("Scene preset"), [this,Preset](int32 D){
            const int32 Level = Cycle<int32>({1,2,3},Preset,D);
            Levels.ShadowQuality = Levels.EffectsQuality = Levels.ReflectionQuality =
                Levels.GlobalIlluminationQuality = Levels.PostProcessQuality = Level;
            Show(Page,Focus);
        }, Preset == 1 ? TEXT("Medium") : Preset == 2 ? TEXT("High") :
            Preset == 3 ? TEXT("Epic") : TEXT("Custom"));
        if (ScaleDriver.Writable())
        {
            Choice(TEXT("Internal resolution"), [this](int32 D){
                Levels.ResolutionQuality = WayfinderII::RenderScale::Step(Levels.ResolutionQuality,D);
                SaveError.Reset();
                Show(Page,Focus);
            },WayfinderScaleLabel(Levels.ResolutionQuality));
            Rows.Last().Hint=TEXT("Auto can render below 75%. Native uses the full display resolution and can reduce frame rate.");
        }
        else
        {
            Add(TEXT("Internal resolution"),nullptr,TEXT("Overridden"));
            Rows.Last().Hint=Detail;
        }
        FIntPoint LastInput,LastOutput;
        if (Radiance::LastRaster(LastInput,LastOutput))
        {
            Rows.Last().Hint+=FString::Printf(TEXT(" Last view %d x %d rendered, %d x %d output."),
                LastInput.X,LastInput.Y,LastOutput.X,LastOutput.Y);
        }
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
        Add(TEXT("Reset changes"), [this]{ Levels = OriginalLevels; SaveError.Reset(); Show(Page, Focus); });
    }
    Add(TEXT("Apply"), [this]{
        auto* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
        if (!Settings) return;
        FWayfinderScaleDriver Driver;
        using WayfinderII::RenderScale::EResult;
        const auto Result = WayfinderII::RenderScale::Apply(OriginalLevels.ResolutionQuality,Levels,Driver);
        if (Result!=EResult::Applied)
        {
            SaveError = Result==EResult::GroupLocked
                ? TEXT("Graphics are temporarily overridden. Reopen Graphics after the override ends.")
                : Result==EResult::Changed
                ? TEXT("Render scale changed elsewhere. Reopen Graphics to refresh your settings.")
                : TEXT("Render scale could not be applied. Check for an override or reset changes under More detail settings.");
            Show(Page,Focus);
            return;
        }
        Settings->ScalabilityQuality = Driver.Read();
        Settings->SaveSettings();
        SavedSettings();
    });
    if (!SaveError.IsEmpty()) Rows.Last().Hint = Detail = SaveError;
    Add(TEXT("Cancel"), [this]{ Back(); });
}
