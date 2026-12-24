#include "../Radiance/TracingPolicy.h"
#include "WayfinderMenu.h"
#include "HighwoodSky.h"
#include "WayfinderII/RenderScale.h"
#include "../Radiance/Raster.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "Misc/App.h"
#if UE_BUILD_DEVELOPMENT
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Camera/PlayerCameraManager.h"
#endif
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
    Screen=FieldVideo::Panel(true);
    OriginalHDR=HDRDraft=FieldVideo::Output();
    Calibration=false;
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
        PreviewReady=CompassNative::DisplayPreview::CanKeep(ObserveDisplayPreview());
        if(PreviewReady)Add(TEXT("Keep changes"),[this]{FinishPreview(true);Show(EFieldPage::Settings,Category);});
        else Add(TEXT("Keep changes"),nullptr,TEXT("Waiting for actual output"));
        return;
    }
    if (Calibration)
    {
        Title=TEXT("HDR calibration");
        Detail=Screen.Reason;
        if (!OriginalHDR.HDR && !Screen.Key.IsEmpty())
        {
            Choice(TEXT("SDR brightness"),[this](int32 D){ HDRDraft.SDR=FMath::Clamp(HDRDraft.SDR+D,-10,10); Show(Page,Focus); },
                FString::FromInt(HDRDraft.SDR));
            Rows.Last().Hint=TEXT("Walking view midtones. Zero restores game brightness. Does not adjust HDR.");
        }
        if (!Screen.Available && !OriginalHDR.HDR)
        {
            Add(TEXT("HDR output"),nullptr,TEXT("Unavailable"));
            Add(TEXT("Screen"),nullptr,Screen.Name);
            if (!Screen.Key.IsEmpty())
            {
                Add(TEXT("Recommended"),[this]{ HDRDraft.SDR=0; Show(Page,Focus); });
                Add(TEXT("Restore previous"),[this]{ HDRDraft=OriginalHDR; Show(Page,Focus); });
                Add(TEXT("Apply"),[this]{ Preview(); });
            }
            Add(TEXT("Back"),[this]{ HDRDraft=OriginalHDR; Calibration=false; Show(Page); });
            return;
        }
        Add(TEXT("Native HDR"),[this]{ HDRDraft.HDR=!HDRDraft.HDR; Show(Page,Focus); },HDRDraft.HDR ? TEXT("On") : TEXT("Off"));
        Rows.Last().Hint=Screen.Name+TEXT("   /   ")+Screen.Reason;
        auto Nits=[this](const TCHAR* Label,int& N,int A,int B,int Step,const TCHAR* Hint){
            Choice(Label,[this,&N,A,B,Step](int32 D){ N=FMath::Clamp(N+D*Step,A,B); Show(Page,Focus); },
                FString::Printf(TEXT("%d nits"),N));
            Rows.Last().Hint=Hint;
        };
        Nits(TEXT("Peak highlight"),HDRDraft.Peak,300,2000,50,TEXT("Start with the screen estimate. Keep bright steps and sunlit cloud detail distinct."));
        Nits(TEXT("Paper white"),HDRDraft.White,80,300,10,TEXT("Check neutral stone and pale bark. Avoid a glaring diffuse white."));
        Nits(TEXT("Interface white"),HDRDraft.Ink,60,300,10,TEXT("Keep text and paper comfortable against dark woods and bright sky."));
        Choice(TEXT("Near black"),[this](int32 D){ HDRDraft.Black=FMath::Clamp(HDRDraft.Black+D,-4,4); Show(Page,Focus); },
            FString::FromInt(HDRDraft.Black));
        Rows.Last().Hint=TEXT("Adjust shadow gamma in the walking view. Check bark detail beside the black reference.");
        Choice(TEXT("HDR exposure"),[this](int32 D){ HDRDraft.EV=FMath::Clamp(HDRDraft.EV+D,-10,10); Show(Page,Focus); },
            FString::Printf(TEXT("%+.1f EV"),.1*HDRDraft.EV));
        Add(TEXT("Recommended"),[this]{ HDRDraft={}; HDRDraft.HDR=Screen.Available; HDRDraft.Peak=Screen.Suggested; Show(Page,Focus); });
        Add(TEXT("Restore previous"),[this]{ HDRDraft=OriginalHDR; Show(Page,Focus); });
        Add(TEXT("Apply"),[this]{ Preview(); });
        Add(TEXT("Cancel"),[this]{ HDRDraft=OriginalHDR; Calibration=false; Show(Page); });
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
    Add(TEXT("HDR calibration"),[this]{
        if (HasChanges()) { Detail=TEXT("First apply or reset display changes."); if (Description) Description->SetText(FText::FromString(Detail)); return; }
        ReadVideo();
        Calibration=true; Show(Page);
    },Screen.Active ? TEXT("HDR") : Screen.Available ? TEXT("Available") : TEXT("SDR"));
    Rows.Last().Hint=Screen.Reason;
    Add(TEXT("Reset changes"), [this]{ ReadVideo(); Show(Page, Focus); });
    Add(TEXT("Apply"), [this]{ Preview(); });
    Add(TEXT("Cancel"), [this]{ Back(); });
}

void SWayfinderMenu::Preview()
{
    if(PreviewDisplay||FieldVideo::Previewing()){Applied=TEXT("Finish the existing display preview first.");Show(Page);return;}
    PreviewHDR=Calibration;
    if(!PreviewHDR && PendingMode==CurrentMode && PendingSize==CurrentSize)
    {
        FinishPreview(true); // non-risky VSync/frame cap; no display mode preview.
        SavedSettings();return;
    }
    auto* PC=Session&&Session->PC.IsValid()?Session->PC.Get():nullptr;
    auto* World=PC?PC->GetWorld():nullptr;
    auto* Client=World?World->GetGameViewport():nullptr;
    const auto Now=FieldVideo::Panel(true);
    if(!PC||!PC->IsLocalController()||!Client||!Client->Viewport||!FApp::HasFocus()||Now.Key.IsEmpty()||Screen.Key!=Now.Key||
       (PreviewHDR&&HDRDraft.HDR&&!Now.Available))
    {
        PreviewHDR=false;if(PC&&GEngine&&GEngine->GetGameUserSettings())ReadVideo();Applied=TEXT("No confirmed foreground display; no risky output change was made.");Show(Page);return;
    }
    PreviewWorld=World;PreviewSurface=Client->Viewport;PreviewMonitorKey=Now.Key;
    PreviewDisplay=true;PreviewReady=false;PreviewEnds=FPlatformTime::Seconds()+15.;
    FieldVideo::Preview(true); // revoke lens comparison and block competing native edits for every risky display preview.
    if(PreviewHDR)FieldVideo::Present(HDRDraft);
    else UGameUserSettings::RequestResolutionChange(PendingSize.X, PendingSize.Y, PendingMode, false);
    Show(EFieldPage::KeepDisplay);
    Countdown=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this,&SWayfinderMenu::RevertTimer),.25f);
}

CompassNative::DisplayPreview::Observation SWayfinderMenu::ObserveDisplayPreview()const
{
    CompassNative::DisplayPreview::Observation O;
    O.Active=PreviewDisplay&&FieldVideo::Previewing();O.Now=FPlatformTime::Seconds();O.Deadline=PreviewEnds;O.Focused=FApp::HasFocus();
    auto* PC=Session&&Session->PC.IsValid()?Session->PC.Get():nullptr;
    auto* World=PC?PC->GetWorld():nullptr;auto* Client=World?World->GetGameViewport():nullptr;
    auto* Surface=Client?Client->Viewport:nullptr;
    O.Owner=Session&&Session->HUD.IsValid()&&PC&&PC->IsLocalController()&&PreviewWorld.IsValid()&&World==PreviewWorld.Get();
    O.SameSurface=Surface&&Surface==PreviewSurface;
    if(O.Owner&&O.SameSurface)
    {
        const auto Now=FieldVideo::Panel();O.KnownMonitor=!Now.Key.IsEmpty()&&!PreviewMonitorKey.IsEmpty();O.SameMonitor=Now.Key==PreviewMonitorKey;
        O.Applied=PreviewHDR?FieldVideo::Good(Now,HDRDraft):(Surface->GetSizeXY()==PendingSize&&Surface->GetWindowMode()==PendingMode);
    }
    return O;
}

bool SWayfinderMenu::RevertTimer(float)
{
    if(!PreviewDisplay)return false;
    using namespace CompassNative::DisplayPreview;
    const auto O=ObserveDisplayPreview();const auto DecisionNow=Check(O);
    if(DecisionNow==Decision::Revert)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(FParse::Param(FCommandLine::Get(),TEXT("CompassWindowedPreviewReview")))
            UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED_WATCHDOG actual_expired=%d focused=%d applied=%d active=%d owner=%d surface=%d monitor=%d"),
                O.Now>=O.Deadline,O.Focused,O.Applied,O.Active,O.Owner,O.SameSurface,O.KnownMonitor&&O.SameMonitor);
#endif
        Countdown.Reset();FinishPreview(false);
        Applied=TEXT("Display preview expired, lost focus or could not be verified. Previous display requested; nothing was saved.");
        Show(EFieldPage::Settings,Category);return false;
    }
    if(Page==EFieldPage::KeepDisplay&&PreviewReady!=(DecisionNow==Decision::KeepAvailable))Show(EFieldPage::KeepDisplay,0);
    if(PreviewHDR&&HDRDraft.HDR&&DecisionNow==Decision::KeepAvailable)Radiance::SetSteps(HDRDraft.Peak,HDRDraft.White);
    if(Description&&Page==EFieldPage::KeepDisplay)
        Description->SetText(FText::FromString(FString::Printf(TEXT("%s Reverting automatically in %d seconds."),
            DecisionNow==Decision::Wait?TEXT("Waiting for actual output."):TEXT("Actual output verified."),FMath::Max(0,FMath::CeilToInt32(PreviewEnds-FPlatformTime::Seconds())))));
    return true;
}

void SWayfinderMenu::FinishPreview(bool Keep)
{
    FTSTicker::RemoveTicker(Countdown);Countdown.Reset();
    const bool HadPreview=PreviewDisplay;
    // Confirm is not an exemption from the watchdog: re-read actual owner,
    // mode, monitor, focus and wall-clock deadline inside the commit action.
    if(HadPreview)Keep=Keep&&CompassNative::DisplayPreview::CanKeep(ObserveDisplayPreview());
    const auto ClearLease=[&]{if(HadPreview)FieldVideo::Preview(false);PreviewDisplay=PreviewHDR=Calibration=PreviewReady=false;PreviewWorld.Reset();PreviewSurface=nullptr;PreviewMonitorKey.Reset();PreviewEnds=0.;};
    auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr;
    if(!Settings){ClearLease();return;}
    if(PreviewHDR)
    {
        const auto Now=FieldVideo::Panel(true);
        Keep=Keep&&!Now.Key.IsEmpty()&&Now.Key==PreviewMonitorKey&&FieldVideo::Good(Now,HDRDraft)&&FApp::HasFocus()&&FPlatformTime::Seconds()<PreviewEnds;
        if(Keep)FieldVideo::Confirm(HDRDraft,Now.Key);
        else FieldVideo::Present(Now.Key==Screen.Key&&(!OriginalHDR.HDR||Now.Available)?OriginalHDR:FieldVideo::FOutput{});
        Applied=Keep?TEXT("Display calibration kept."):TEXT("Calibration cancelled or unsupported. Display restored.");
        Radiance::SetSteps(0,0);ClearLease();return;
    }
    if(Keep)
    {
        if(HadPreview){Settings->SetFullscreenMode(PendingMode);Settings->SetScreenResolution(PendingSize);Settings->ConfirmVideoMode();Applied=TEXT("Display changes kept.");}
        Settings->SetFrameRateLimit(PendingCap);Settings->SetVSyncEnabled(PendingSync);
        Settings->ScalabilityQuality=Scalability::GetQualityLevels();Settings->ApplyNonResolutionSettings();
        if(FWayfinderScaleDriver{}.CanSaveGroups())Settings->SaveSettings();else Settings->SaveConfig(CPF_Config,*GGameUserSettingsIni);
    }
    else if(HadPreview)
    {
        UGameUserSettings::RequestResolutionChange(CurrentSize.X,CurrentSize.Y,CurrentMode,false);
        Applied=TEXT("Display change not confirmed. Previous display requested; nothing saved.");
    }
    ClearLease();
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
    Detail = FieldVideo::SavedStatus()+TEXT(". Scene presets leave textures and resolution alone.");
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
    const auto HardwareReady=FieldVideo::Capable();
    if (QualityPage==0)
    {
        const int32 Index=FieldVideo::PresetIndex(VideoDraft,Levels);
        const TCHAR* Presets[]={TEXT("Performance"),TEXT("Balanced"),TEXT("Quality"),TEXT("Ultra"),
            TEXT("RTX"),TEXT("RTX Ultra"),TEXT("Cinematic"),TEXT("Hardware GI"),TEXT("Ray sun + mist · zero"),TEXT("Custom")};
        Choice(TEXT("Scene preset"), [this,Index,HardwareReady](int32 D){
            int32 Next=Index==9 ? 1 : (Index+D+9)%9;
            if (!HardwareReady && (Next==4 || Next==5)) Next=D>0 ? 6 : 3;
            if (!HardwareReady && Next>=7) Next=D>0 ? 0 : 6;
            VideoDraft=FieldVideo::Preset(Next,Levels);
            Show(Page,Focus);
        },Presets[Index]);
        Rows.Last().Hint=TEXT("Hardware GI uses virtual shadows. Ray sun + mist traces both with zero added skylight. Restart to switch hardware rays.");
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
        Add(TEXT("More detail settings"), [this]{ QualityPage=1; Show(Page); }, TEXT("Detail"));
        Add(TEXT("Reset changes"), [this]{ Levels=OriginalLevels; VideoDraft=FieldVideo::Quality(); SaveError.Reset(); Show(Page, Focus); });
        Add(TEXT("Restore defaults"),[this]{ VideoDraft=FieldVideo::Preset(2,Levels); Show(Page,Focus); },TEXT("Quality"));
    }
    else if (QualityPage==1)
    {
        Group(TEXT("View distance"), Levels.ViewDistanceQuality);
        Group(TEXT("Anti-aliasing / TSR"), Levels.AntiAliasingQuality);
        Group(TEXT("Textures"), Levels.TextureQuality);
        Group(TEXT("Foliage"), Levels.FoliageQuality);
        Group(TEXT("Material shading"), Levels.ShadingQuality);
        Group(TEXT("Landscape"), Levels.LandscapeQuality);
        Add(TEXT("Scene settings"), [this]{ QualityPage=0; Show(Page); });
        Add(TEXT("Reset changes"), [this]{ Levels=OriginalLevels; VideoDraft=FieldVideo::Quality(); SaveError.Reset(); Show(Page, Focus); });
    }
    else
    {
        auto& Q=VideoDraft;
        const auto StepOption=[this](const TCHAR* Label,int32& N,TArray<FString> Names,const FString& Hint)
        {
            const int32 Count=Names.Num();
            Choice(Label,[this,&N,Count](int32 D){ N=(N+D+Count)%Count; Show(Page,Focus); },Names[N]);
            Rows.Last().Hint=Hint;
        };
        const auto Toggle=[this](const TCHAR* Label,bool& B,bool Enabled,const FString& Hint)
        {
            if (Enabled) Add(Label,[this,&B]{ B=!B; Show(Page,Focus); },B ? TEXT("On") : TEXT("Off"));
            else Add(Label,nullptr,TEXT("Unavailable"));
            Rows.Last().Hint=Hint;
        };
        const TArray<FString> Switches={TEXT("Default"),TEXT("Off"),TEXT("On")};
        const TArray<FString> Range={TEXT("Auto"),TEXT("Low"),TEXT("High"),TEXT("Very high")};
        if (QualityPage==2)
        {
            Title=TEXT("Lighting");
            Detail=FieldVideo::Status();
            if (HardwareReady)
                Add(TEXT("Hardware rays"),[this]{
                    VideoDraft.Hardware=!VideoDraft.Hardware;
                    if (Radiance::Tracing::CompanionGI(VideoDraft.Hardware,Levels.GlobalIlluminationQuality,Levels.ReflectionQuality))
                        VideoDraft.Lumen=true;
                    Show(Page,Focus);
                },Q.Hardware ? TEXT("On") : TEXT("Off"));
            else Add(TEXT("Hardware rays"),nullptr,TEXT("Unavailable"));
            Rows.Last().Hint=HardwareReady ?
                TEXT("Apply then fully restart the game. Uses more GPU memory. Enabling also selects Hardware Lumen at High GI/reflections; override it below.") :
                TEXT("Needs project ray shaders, DX12 and a supported GPU. Conventional lighting remains available.");
            const bool HW=HardwareReady && Q.Hardware;
            if (HW)
                Add(TEXT("Ray traced sun"),[this]{
                    VideoDraft.Sun=!VideoDraft.Sun;
                    VideoDraft.Fog=VideoDraft.Sun;
                    Show(Page,Focus);
                },Q.Sun ? TEXT("On") : TEXT("Off"));
            else Add(TEXT("Ray traced sun"),nullptr,TEXT("Unavailable"));
            Rows.Last().Hint=TEXT("Off uses virtual shadow maps. On also selects mist shadows to prevent sunlit fog under dense trees.");
            if (HW && Q.Sun)
            {
                Add(TEXT("Sun samples"),[this]{VideoDraft.Samples=3-VideoDraft.Samples; Show(Page,Focus);},FString::FromInt(Q.Samples));
                Rows.Last().Hint=TEXT("Choose 1 or 2 rays per pixel. Two rays cost extra GPU time.");
            }
            Toggle(TEXT("Ray traced mist"),Q.Fog,HW && Q.Sun,TEXT("Extra GPU work. Disabling this can wash out shadowed woods with bright haze."));
            Toggle(TEXT("Hardware Lumen"),Q.Lumen,HW,TEXT("Light bouncing off nearby surfaces. GI and reflections share this path. Set both to High or better."));
            if (HW && Q.Lumen)
                StepOption(TEXT("Hit lighting"),Q.Reflections,{TEXT("Surface cache"),TEXT("Reflections")},
                    TEXT("Light reflection hits individually at extra cost. GI keeps the surface cache. Separate water reflections are unchanged."));
            if (HW && Q.Lumen)
            {
                Choice(TEXT("Highwood shade"),[this](int32 D){
                    int32& Step=VideoDraft.Shelter;
                    Step=FieldVideo::ShiftShade(Step,D);
                    Show(Page,Focus);
                },Q.Shelter==FieldVideo::ForestAuto ? FString(TEXT("Forest eye · auto")) :
                    Q.Shelter>=FieldVideo::FirstEye ? FString::Printf(TEXT("Eye +%d EV"),Q.Shelter-FieldVideo::FirstEye+1) :
                    Q.Shelter>=FieldVideo::AdaptiveSky ? FString::Printf(TEXT("Adapt %d"),FieldVideo::LastAdaptive-Q.Shelter+1) :
                    FString::Printf(TEXT("%.4f"),FieldVideo::SkySteps[FMath::Clamp(Q.Shelter,0,FieldVideo::LastSky)]));
                Rows.Last().Hint=Q.Shelter==FieldVideo::ForestAuto ?
                    TEXT("Exposure only. Up to +3 EV in shade, +4 in sustained darkness. Right for original, left for fixed limits.") :
                    Q.Shelter>=FieldVideo::FirstEye ?
                    TEXT("Exposure only in dark woods. The lift fades toward sunlight. No extra skylight. Right to reduce.") :
                    TEXT("Zero keeps original light. Left for Forest eye, fixed limits, then Adapt with fill. Right from zero adds fixed skylight.");
            }
            if (HW && (Levels.GlobalIlluminationQuality<2 || Levels.ReflectionQuality<2))
                Detail=TEXT("Set Lighting and Reflections to High or above on Scene for Hardware GI. ")+FieldVideo::SavedStatus();
            else if (Q.Hardware!=FieldVideo::Running()) Detail=TEXT("Restart required for this hardware choice. ")+FieldVideo::Status();
        }
        if (QualityPage==3)
        {
            Title=TEXT("Atmosphere");
            StepOption(TEXT("Fog detail"),Q.Grid,Range,TEXT("Smaller fog cells cost more. Requires volumetric fog in the shadow group."));
            StepOption(TEXT("Cloud ray budget"),Q.Clouds,Range,TEXT("Caps cloud samples at 64, 128 or 256. The cloud material may use fewer."));
            StepOption(TEXT("Contact shadows"),Q.Contact,Switches,TEXT("Uses the contact length on each light where authored."));
            StepOption(TEXT("Shadow distance"),Q.Distance,{TEXT("Auto"),TEXT("65%"),TEXT("100%"),TEXT("140%")},TEXT("Distance-scaled shadow paths only. Virtual shadow clipmaps have their own reach."));
            StepOption(TEXT("Lumen contact AO"),Q.AO,Switches,TEXT("Short-range ambient occlusion for Lumen. Can improve ground contact."));
            StepOption(TEXT("Indirect detail"),Q.Indirect,Range,TEXT("Screen probe spacing of 32, 16 or 8 pixels. Tighter spacing is costly."));
        }
        if (QualityPage==4)
        {
            Title=TEXT("Image");
            StepOption(TEXT("Anti-aliasing"),Q.AA,{TEXT("Default"),TEXT("FXAA"),TEXT("TAA"),TEXT("TSR"),TEXT("Off")},TEXT("TSR reconstructs fine branches at reduced render scale. Set quality under Detail."));
            StepOption(TEXT("Sharpen"),Q.Sharp,{TEXT("Default"),TEXT("0"),TEXT("0.25"),TEXT("0.50"),TEXT("0.75")},TEXT("High sharpening can outline grass."));
            StepOption(TEXT("Dynamic resolution"),Q.Dynamic,Switches,TEXT("On uses engine frame budgets on supported displays. Apply Off before setting a fixed scale."));
            StepOption(TEXT("Depth of field"),Q.Focus,Switches,TEXT("Walking lens only. Photography has its own focus and aperture."));
            StepOption(TEXT("Bloom"),Q.Bloom,Switches,TEXT("Gentle glow around bright sources. Default follows daylight."));
            StepOption(TEXT("Lens flare"),Q.Flare,Switches,TEXT("Flare depends on post-processing quality and view angle."));
            StepOption(TEXT("Film grain"),Q.Grain,Switches,TEXT("Subtle grain for ordinary gameplay."));
            StepOption(TEXT("Color fringe"),Q.Fringe,Switches,TEXT("Optional lens dispersion around edges."));
        }
        Add(TEXT("Reset category"), [this]{
            if (QualityPage==2)
            {
                VideoDraft.Hardware=VideoDraft.Sun=VideoDraft.Lumen=VideoDraft.Fog=false;
                VideoDraft.Reflections=0; VideoDraft.Samples=1; VideoDraft.Shelter=0;
            }
            if (QualityPage==3)
                VideoDraft.Grid=VideoDraft.Clouds=VideoDraft.Contact=VideoDraft.Distance=VideoDraft.AO=VideoDraft.Indirect=0;
            if (QualityPage==4)
                VideoDraft.AA=VideoDraft.Sharp=VideoDraft.Dynamic=VideoDraft.Focus=VideoDraft.Bloom=
                    VideoDraft.Flare=VideoDraft.Grain=VideoDraft.Fringe=0;
            Show(Page,Focus);
        });
        if (QualityPage==2)
            Add(TEXT("Recommended"),[this,HardwareReady]{ VideoDraft=FieldVideo::Preset(HardwareReady ? 7 : 1,Levels); Show(Page,Focus); },
                HardwareReady ? TEXT("Hardware GI") : TEXT("Balanced"));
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
        FieldVideo::Save(VideoDraft);
        Settings->ScalabilityQuality = Driver.Read();
        Settings->SaveSettings();
        Applied=FieldVideo::SavedStatus();
        GazePage=0;
        Back();
    });
    if (!SaveError.IsEmpty()) Rows.Last().Hint = Detail = SaveError;
    Add(TEXT("Cancel"), [this]{ Back(); });
}

#if UE_BUILD_DEVELOPMENT
// Qualified private BookRoute only; actions go through actual menu callbacks.
bool AWayfinderHUD::ProbeRadianceCommand(const FString& Command)
{
    const auto* Cmd=FCommandLine::Get();
    FString Dir;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    if (!FApp::IsUnattended() || !FParse::Param(Cmd,TEXT("RadiancePackagedProof")) ||
        !FParse::Param(Cmd,TEXT("BookRoute")) || !FParse::Param(Cmd,TEXT("WaymarkTest")) ||
        !FParse::Param(Cmd,TEXT("RenderOffscreen")) || !FParse::Param(Cmd,TEXT("SaveToUserDir")) ||
        Root.IsEmpty() || FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty() ||
        !FParse::Value(Cmd,TEXT("UserDir="),Dir) || !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) ||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-Radiance")) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir) ||
        !Session || !Session->PC.IsValid() || GetNetMode()!=NM_Standalone) return false;
    const auto Go=[this](const FString& Label){
        if (!Menu) return false;
        const int32 Index=Menu->Rows.IndexOfByPredicate([&](const FFieldRow& Row){return Row.Label==Label && !!Row.Execute;});
        if (Index==INDEX_NONE) return false;
        Menu->FocusRow(Index); Menu->Choose(Index); return true;
    };
    const auto S=FieldVideo::TracingState();
    const auto Q=FieldVideo::Quality();
    if (Command.StartsWith(TEXT("RadianceProfile")))
    {
        const FString Tail=Command.RightChop(15);
        const bool Begin=Tail.StartsWith(TEXT("Begin"));
        const bool End=Tail.StartsWith(TEXT("End"));
        if ((!Begin && !End) || Menu || !Session->PC->PlayerCameraManager) return false;
        const FString Phase=Tail.RightChop(Begin ? 5 : 3);
        const bool On=Phase==TEXT("On") && S.Master && S.GI && S.Reflections && !S.Sun && !S.Mist;
        const bool LiveOff=Phase==TEXT("LiveOff") && Q.Hardware && !Q.Lumen && S.Master && !S.GI && !S.Reflections;
        const bool LiveOn=Phase==TEXT("LiveOn") && S.Master && S.GI && S.Reflections && S.Sun && S.Mist;
        const bool ColdOff=Phase==TEXT("ColdOff") && !Q.Hardware && !S.Master && !S.GI && !S.Reflections;
        if (!(On || LiveOff || LiveOn || ColdOff)) return false;
        const auto* Camera=Session->PC->PlayerCameraManager.Get();
        const FVector P=Camera->GetCameraLocation();
        const FRotator R=Camera->GetCameraRotation();
        const auto* Exposure=IConsoleManager::Get().FindConsoleVariable(TEXT("r.EyeAdaptationQuality"));
        if (!Exposure || Exposure->GetInt()!=0) return false;
        UE_LOG(LogTemp,Display,TEXT("RADIANCE_PROFILE phase=%s boundary=%s frame=%llu xyz=%.4f,%.4f,%.4f aim=%.5f,%.5f,%.5f fov=%.4f luminance=%.8f fixed_exposure=1"),
            *Phase,Begin ? TEXT("begin") : TEXT("end"),GFrameCounter,P.X,P.Y,P.Z,R.Pitch,R.Yaw,R.Roll,Camera->GetFOVAngle(),Radiance::LastLuminance());
        return true;
    }
    if (Command==TEXT("RadianceOff")) return !Q.Hardware && !S.Master && !S.GI && !S.Reflections && !S.Sun && !S.Mist && S.LumenCVar==0;
    if (Command==TEXT("RadiancePendingOn")) return Q.Hardware && Q.Lumen && !S.Master && !S.GI;
    if (Command==TEXT("RadianceOn")) return Q.Hardware && Q.Lumen && S.Master && S.GI && S.Reflections && !S.Sun && !S.Mist && S.SunLights>0;
    if (Command==TEXT("RadianceLiveOff")) return Q.Hardware && !Q.Lumen && S.Master && !S.GI && !S.Reflections && S.LumenCVar==0;
    if (Command==TEXT("RadianceLiveOn")) return Q.Hardware && Q.Lumen && S.Master && S.GI && S.Reflections && S.Sun && S.Mist;
    if (Command==TEXT("RadiancePendingOff")) return !Q.Hardware && S.Master && !S.GI && !S.Reflections && !S.Sun && !S.Mist;
    if (Command==TEXT("RadianceOpen")) { if (!Menu) OpenFieldMenu(); return Menu.IsValid(); }
    if (Command==TEXT("RadianceClose")) { CloseFieldMenu(); return !Menu; }
    if (Command==TEXT("RadianceSettings")) return Go(TEXT("Settings"));
    if (Command==TEXT("RadianceGraphics")) return Go(TEXT("Graphics"));
    if (Command==TEXT("RadianceLighting"))
    {
        if (!Menu || Menu->Page!=EFieldPage::Graphics) return false;
        auto& Slate=FSlateApplication::Get();
        for (int N=0;N<2;++N)
        {
            const FKeyEvent E(EKeys::RightBracket,FModifierKeysState(),0,false,0,0);
            Slate.ProcessKeyDownEvent(E); Slate.ProcessKeyUpEvent(E);
        }
        return Menu->Rows.ContainsByPredicate([](const FFieldRow& Row){return Row.Label==TEXT("Hardware rays");});
    }
    if (Command==TEXT("RadianceRecommended")) return Go(TEXT("Recommended"));
    if (Command==TEXT("RadianceLumen")) return Go(TEXT("Hardware Lumen"));
    if (Command==TEXT("RadianceSun")) return Go(TEXT("Ray traced sun"));
    if (Command==TEXT("RadianceMaster")) return Go(TEXT("Hardware rays"));
    if (Command==TEXT("RadianceApply")) return Go(TEXT("Apply")) && Menu && Menu->Page==EFieldPage::Settings;
    return false;
}
#endif
