#include "WayfinderMenu.h"

#if !UE_BUILD_SHIPPING
#include "../ObservatoryAccess.h"
#include "WayfinderTail.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Text/STextBlock.h"

namespace WFStats = Unwritten::Observatory;

// The module owns the engine delegate. This HUD only owns the capture it
// explicitly started. Never cache the module pointer between frames.
class FWayfinderPerformance
{
public:
    bool Recording = false;
    bool Started = false;
    FString Failure;

    // Save only the tail before Slate opens. Log after stopping so log I/O
    // cannot create a slow frame in the measurement it describes.
    struct FTail : FWayfinderTail
    {
        void Report(const TCHAR* Phase) const
        {
            if (!Count) return;
            UE_LOG(LogTemp,Display,TEXT("GENESIS_FRAME_WINDOW phase=%s frames=%d mean_fps=%.3f low_fps=%.3f tail=%d photo=%d"),
                Phase,Retained,Mean,Low,Count,int32(Photo));
            for (int32 I=0; I<Count; ++I)
            {
                const auto& F=Frames[I];
                UE_LOG(LogTemp,Display,TEXT("GENESIS_SLOW_FRAME phase=%s id=%llu ms=%.4f menu=%d photo=%d"),
                    Phase,static_cast<unsigned long long>(F.Id),F.Ms,
                    int32((F.Markers & uint32(WFStats::EMarker::Menu))!=0),
                    int32((F.Markers & uint32(WFStats::EMarker::Photograph))!=0));
            }
        }
    };
    FTail BeforeMenu;

    void Stop()
    {
        if (Recording)
            if (auto* Source = WFStats::Session())
            {
                Source->Stop();
                FTail Final;
                Final.Read(Source->Read());
                BeforeMenu.Report(TEXT("before_menu"));
                Final.Report(TEXT("stop"));
            }
        Recording = false;
    }
    int32 Target = 60;
    bool Chart = false;
    double RefreshAt = 0.;
    FString Legend;
    TArray<float> Plot;
    TOptional<double> PreviousMean;

    void Refresh(double Now)
    {
        if (Now < RefreshAt) return;
        RefreshAt = Now + .15;
        Plot.Reset();
        const auto* Source = WFStats::Session();
        if (!Source || !Source->Read().Active()) return;
        const auto& Window = Source->Read();
        const auto S = Window.Snapshot();
        const auto Clock = Source->NowMs();
        if (!S.Valid() || S.Clock!=WFStats::EClock::EngineEndFrame || !Clock.IsSet() ||
            Clock.GetValue()-S.CapturedMs>1000.) return;
        Legend = FString::Printf(TEXT("Engine   %.1f ms    /    p95   %.1f ms"),S.MeanMs,S.P95Ms);
        const int32 Count = int32(S.Count);
        for (int32 I=FMath::Max(0,Count-60); I<Count; ++I)
            if (const auto* Frame=Window.At(I))
                Plot.Add(float(FMath::Clamp(Frame->Milliseconds/S.BudgetMs,0.,2.)));
    }
};

bool FWayfinderSession::OffersPerformance() const
{
    return PC.IsValid() && PC->GetWorld() && PC->GetWorld()->WorldType==EWorldType::Game;
}

void FWayfinderSession::MarkPerformance(bool Photo, bool Opening)
{
    if (Performance && Performance->Recording)
        if (auto* Source=WFStats::Session())
        {
            if (Opening) Performance->BeforeMenu.Read(Source->Read());
            Source->Mark(Photo ? WFStats::EMarker::Photograph : WFStats::EMarker::Menu);
        }
}

void FWayfinderSession::EndPerformance()
{
    if (Performance) Performance->Stop();
    Performance.Reset();
}

#if WITH_EDITOR
bool FWayfinderSession::ReviewPerformance(int32 Condition)
{
    if (!OffersPerformance()) return false;
    EndPerformance();
    if (!Condition) return true;
    auto* Source = WFStats::Session(true);
    if (!Source || !Source->Start(1000./60.)) return false;
    Performance = MakeShared<FWayfinderPerformance>();
    Performance->Recording = Performance->Started = true;
    Performance->Chart = Condition==2;
    return true;
}
#endif

void SWayfinderMenu::PerformancePage()
{
    static_assert(WFStats::FSummary::Version == 1);
    if (!Session->Performance) Session->Performance = MakeShared<FWayfinderPerformance>();
    auto& State = *Session->Performance;
    auto* Source = WFStats::Session();
    const bool Active = State.Recording && Source && Source->Read().Active();
    const auto Snapshot = State.Started && Source ? Source->Read().Snapshot() : WFStats::FSummary{};
    Kicker = Active ? TEXT("DEVELOPER     /     RECORDING") :
        Snapshot.Count ? TEXT("DEVELOPER     /     STOPPED") : TEXT("DEVELOPER     /     LOCAL");
    Title = PerformanceReport ? TEXT("Frame report") : TEXT("Performance");
    if (PerformanceReport)
    {
        Add(TEXT("Intervals"),nullptr);
        Add(TEXT("FPS   ·   Mean / 1% low"),nullptr);
        Add(TEXT("Before menu   ·   Mean / 1% low"),nullptr);
        Add(TEXT("Frame time   ·   p99 / Worst"),nullptr);
        Add(TEXT("Over 33.3  /  50 ms"),nullptr);
        Add(TEXT("Over budget"),nullptr);
        Add(TEXT("Free system RAM"),nullptr);
        Add(TEXT("Previous mean"),nullptr);
        Add(TEXT("Back"),[this]{ Back(); });
    }
    else
    {
        Add(Active ? TEXT("Stop capture") : TEXT("Start capture"),[this]{
            auto& Capture = *Session->Performance;
            Capture.Failure.Reset();
            if (Capture.Recording) Capture.Stop();
            else
            {
                auto* Current = WFStats::Session(true);
                const auto Last = Capture.Started && Current ? Current->Read().Snapshot() : WFStats::FSummary{};
                if (!Current || !Current->Start(1000./Capture.Target))
                {
                    Capture.Failure=TEXT("Could not start. A capture may already be running in this game.");
                    Show(Page);
                    return;
                }
                Capture.Recording = Capture.Started = true;
                Capture.BeforeMenu.Count=0;
                if (Last.CleanTiming()) Capture.PreviousMean = Last.MeanMs;
                else Capture.PreviousMean.Reset();
                Capture.RefreshAt = 0.;
            }
            Show(Page);
        }, Active ? TEXT("Recording") : Snapshot.Count ? TEXT("New window") : TEXT("Local"));
        const FString Limit = FString::Printf(TEXT("%.2f ms"),1000./State.Target);
        if (Active) Add(TEXT("Frame budget"),nullptr,Limit);
        else Choice(TEXT("Frame budget"),[this](int32 D){
            auto& Rate = Session->Performance->Target;
            Rate = Cycle<int32>({30,45,60,90,120,144,165,240},Rate,D);
            Show(Page,Focus);
        },Limit);
        Add(TEXT("In-game graph"),[this]{
            auto& ShowChart = Session->Performance->Chart;
            ShowChart = !ShowChart;
            Show(Page,Focus);
        }, State.Chart ? TEXT("During capture") : TEXT("Off"));
        Add(TEXT("Engine cadence"),nullptr);
        Add(TEXT("Median  /  p95"),nullptr);
        Add(TEXT("Working set"),nullptr);
        Add(TEXT("Frame report"),[this]{ PerformanceReport=true; Show(Page); });
        Add(TEXT("Show FPS"),[this]{
            Session->Performance->Failure = Session->Preferences->ToggleFPS() ? TEXT("") :
                TEXT("Could not save the FPS setting. Previous preference preserved.");
            Show(Page,Focus);
        },Session->Preferences->ShowFPS ? TEXT("On") : TEXT("Off"));
        if (!Active && Snapshot.Count)
            Add(TEXT("Dismiss report"),[this]{
                auto& Capture = *Session->Performance;
                const int32 Rate = Capture.Target;
                const bool Graph = Capture.Chart;
                Session->Performance = MakeShared<FWayfinderPerformance>();
                Session->Performance->Target = Rate;
                Session->Performance->Chart = Graph;
                Show(Page);
            });
        Add(TEXT("Back"),[this]{ Back(); });
    }
    UpdateReadout();
    if (Active) RegisterActiveTimer(.15f,FWidgetActiveTimerDelegate::CreateSP(this,
        &SWayfinderMenu::RefreshReadout,Generation));
}

EActiveTimerReturnType SWayfinderMenu::RefreshReadout(double, float, uint32 Revision)
{
    if (Page!=EFieldPage::Performance || Revision!=Generation || !Session->HUD.IsValid() ||
        !Session->Performance || !Session->Performance->Recording) return EActiveTimerReturnType::Stop;
    UpdateReadout();
    return EActiveTimerReturnType::Continue;
}

void SWayfinderMenu::UpdateReadout()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Wayfinder_Readout);
    const auto& State = *Session->Performance;
    const auto* Source = WFStats::Session();
    const auto S = Source && State.Started ? Source->Read().Snapshot() : WFStats::FSummary{};
    const auto Clock = Source ? Source->NowMs() : TOptional<double>{};
    const bool Active = State.Recording && Source && Source->Read().Active();
    const bool Fresh = !Active || (Clock.IsSet() && Clock.GetValue()-S.CapturedMs<1000.);
    const bool Ready = Fresh && S.Valid() && S.Clock==WFStats::EClock::EngineEndFrame;
    const FString Missing = TEXT("Unavailable");
    auto Set = [this](int32 Index,FString Text){
        if (Text==Rows[Index].Value) return;
        Rows[Index].Value = MoveTemp(Text);
        if (!Building && MeterWidgets.IsValidIndex(Index)) MeterWidgets[Index]->SetText(FText::FromString(Rows[Index].Value));
    };
    auto Ram = [&](WFStats::ECounter Key)->FString{
        const auto& V = S.Session[static_cast<std::size_t>(Key)];
        if (!Ready || !V.Valid() || WFStats::Unit(Key)!=WFStats::EUnit::Bytes ||
            V.Source!=WFStats::ESource::WindowsMemory) return Missing;
        const auto Age = V.AgeMs(Active ? Clock.GetValue() : S.CapturedMs);
        if (!Age || *Age>3000.) return Missing;
        return FString::Printf(TEXT("%.2f GiB"),V.Latest/1073741824.);
    };
    if (PerformanceReport)
    {
        Set(0,Ready ? FString::Printf(TEXT("%d / 512   ·   %.1f s"),int32(S.Count),S.ElapsedMs*.001) : Missing);
        Set(1,Ready ? FString::Printf(TEXT("%.1f FPS  /  %.1f FPS"),S.MeanHz,S.Low1PctHz) : Missing);
        const auto& Before=State.BeforeMenu;
        Set(2,Before.Count ? FString::Printf(TEXT("%.1f FPS  /  %.1f FPS"),Before.Mean,Before.Low) : Missing);
        Set(3,Ready ? FString::Printf(TEXT("%.1f ms  /  %.1f ms"),S.P99Ms,S.MaximumMs) : Missing);
        Set(4,Ready ? FString::Printf(TEXT("%d  /  %d"),int32(S.Over33),int32(S.Over50)) : Missing);
        Set(5,Ready ? FString::Printf(TEXT("%d  >  %.2f ms"),int32(S.OverBudget),S.BudgetMs) : Missing);
        Set(6,Ram(WFStats::ECounter::AvailableRamBytes));
        Set(7,State.PreviousMean.IsSet() ? FString::Printf(TEXT("%.2f ms"),State.PreviousMean.GetValue()) : Missing);
    }
    else
    {
        Set(3,Ready ? FString::Printf(TEXT("%.1f Hz   /   %.1f ms"),S.MeanHz,S.MeanMs) : Missing);
        Set(4,Ready ? FString::Printf(TEXT("%.1f  /  %.1f ms"),S.MedianMs,S.P95Ms) : Missing);
        Set(5,Ram(WFStats::ECounter::ProcessResidentBytes));
    }
    Detail = !Active && !S.Count ? TEXT("Show FPS works without capture. It measures engine frames per second during play. The budget is a reference line only.") :
        S.HasPhotograph ? TEXT("Includes a photograph. Start a new capture for timing comparisons.") :
        !Ready ? TEXT("Waiting for valid engine intervals. Display and GPU timings are unavailable.") :
        !Active ? TEXT("1% low uses the slowest frames. 99% of frames took at most the p99 time. Higher FPS and lower frame times are better.") :
        TEXT("Engine end frame. Readout every 0.15 s. Windows memory about once a second. Display FPS unavailable.");
    if (!State.Failure.IsEmpty()) Detail=State.Failure;
    else if (PerformanceReport && Ready && !S.HasPhotograph)
    {
        const int32 Slowest=(int32(S.Count)+99)/100;
        Detail=FString::Printf(TEXT("1%% low uses the slowest %d %s. 99%% took %.1f ms or less. The longest frame took %.1f ms."),
            Slowest,Slowest==1 ? TEXT("frame") : TEXT("frames"),S.P99Ms,S.MaximumMs);
    }
    if (!Building && Description && !Description->GetText().ToString().Equals(Detail))
        Description->SetText(FText::FromString(Detail));
}

void AWayfinderHUD::DrawPerformance()
{
    if (GuideOpen || !Canvas || !GEngine || !Session->Preferences.IsValid() || Canvas->ClipX<320 || Canvas->ClipY<180 ||
        (FScreenshotRequest::IsScreenshotRequested() && !FScreenshotRequest::ShouldShowUI())) return;
    const auto& Style = Session->Preferences->Options;
    if (Session->Preferences->ShowFPS)
    {
        const double Now = FPlatformTime::Seconds();
        const double Span = Now-RateStart;
        if (RateStart==0. || Span>=.25)
        {
            if (RateStart!=0. && Span<2. && GFrameCounter>RateFrame)
                RateLabel = FString::Printf(TEXT("%.0f FPS"),double(GFrameCounter-RateFrame)/Span);
            else RateLabel = TEXT("… FPS");
            RateStart=Now;
            RateFrame=GFrameCounter;
        }
        const float Size = FMath::Clamp(Canvas->ClipY/900.f,1.f,2.f)*Style.Scale*.01f;
        auto* Font = GEngine->GetMediumFont();
        float W=0.f,H=0.f;
        GetTextSize(RateLabel,W,H,Font,Size);
        const float Left = Canvas->ClipX-W-38*Size;
        DrawRect(Style.HighContrast ? FLinearColor::Black : SlateSea,Left,22*Size,W+16*Size,H+10*Size);
        DrawText(RateLabel,Style.HighContrast ? FLinearColor::White : Paper,Left+8*Size,27*Size,Font,Size);
    }
    if (!Session->Performance || !Session->Performance->Chart || !Session->Performance->Recording ||
        Canvas->ClipX<640 || Canvas->ClipY<360) return;
    auto& State = *Session->Performance;
    State.Refresh(FPlatformTime::Seconds());
    if (!State.Plot.Num() || !Session->Preferences.IsValid()) return;
    const float Scale = FMath::Min(FMath::Clamp(Canvas->ClipY/900.f,1.f,2.f)*Style.Scale*.01f, Canvas->ClipX/645.f);
    const float X = 22*Scale, Y = 22*Scale;
    DrawRect(Style.HighContrast ? FLinearColor::Black : SlateSea,X,Y,284*Scale,92*Scale);
    FCanvasTextItem Header(FVector2D(X+14*Scale,Y+10*Scale),FText::FromString(State.Legend),
        FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(11.f*Scale)),Style.HighContrast ? FLinearColor::White : Paper);
    Header.Font=GEngine->GetMediumFont();
    Canvas->DrawItem(Header);
    for (int32 I=1; I<State.Plot.Num(); ++I)
    {
        const float U=X+(266.f+(I-State.Plot.Num()+1)*4.25f)*Scale;
        DrawLine(U-4.25f*Scale,Y+(80-23*State.Plot[I-1])*Scale,U,Y+(80-23*State.Plot[I])*Scale,Paper,1.5f*Scale);
    }
    DrawLine(X+14*Scale,Y+57*Scale,X+270*Scale,Y+57*Scale,Brass,Scale);
}

#else
bool FWayfinderSession::OffersPerformance() const { return false; }
void FWayfinderSession::MarkPerformance(bool, bool) {}
void FWayfinderSession::EndPerformance() {}
#if WITH_EDITOR
bool FWayfinderSession::ReviewPerformance(int32) { return false; }
#endif
void SWayfinderMenu::PerformancePage() {}
void AWayfinderHUD::DrawPerformance() {}
#endif
