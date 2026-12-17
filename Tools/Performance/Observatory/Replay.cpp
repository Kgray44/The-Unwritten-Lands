// Standalone C++20 tests and bounded replay. No Unreal process or raw CSV IO.
#include "../../../Source/UnwrittenLands/Performance/Observatory/SummaryJson.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <limits>

#ifdef NDEBUG
#error This test needs assertions
#endif

using namespace Unwritten::Observatory;

static FInterval Sample(double Ms)
{
    FInterval Frame;
    Frame.Milliseconds = Ms;
    return Frame;
}

static void Test()
{
    FFrameWindow Window;
    FSummaryJson Export;
    assert(!Window.Push(Sample(16)));
    assert(!Window.Start(EClock::RenderedFrame, 0));
    assert(Window.Start(EClock::RenderedFrame, 20));
    assert(!Window.Start(EClock::CsvFrameTime, 20));
    assert(!Window.At(0) && !Window.Snapshot().Valid());
    assert(Export.Encode(Window.Snapshot()).empty());

    for (int I = 101; I > 0; --I) assert(Window.Push(Sample(I)));
    const auto Run = Window.Snapshot();
    assert(Run.Valid() && Run.Accepted == 101 && Run.ElapsedMs == 5151);
    assert(Run.MedianMs == 51 && Run.P95Ms == 96 && Run.P99Ms == 100);
    assert(Run.OverBudget == 81 && Run.MaximumMs == 101 && Run.WorstInterval == 1);
    assert(Run.RenderedHz() == 1000. / 51 && Run.Low1PctHz == 1000. / 100.5);
    Window.Stop();
    assert(!Window.Observe(ECounter::VisibleInstances, 1));
    assert(!Window.Push(Sample(20)) && Window.Snapshot().Accepted == 101);

    assert(Window.Start(EClock::EngineEndFrame, 50));
    for (double Ms : {33.3, 33.300001, 50., 50.000001}) assert(Window.Push(Sample(Ms)));
    const auto Hitches = Window.Snapshot();
    assert(Hitches.Over33 == 3 && Hitches.Over50 == 1 && Hitches.OverBudget == 1);
    assert(Hitches.MedianMs == (33.300001 + 50.) / 2 && !Hitches.RenderedHz());

    for (double Bad : {0., -1., std::numeric_limits<double>::quiet_NaN(),
                       std::numeric_limits<double>::infinity()})
        assert(!Window.Push(Sample(Bad)));
    auto BadScope = Sample(12);
    BadScope.GpuMs = -1.;
    assert(!Window.Push(BadScope));
    assert(!Window.Observe(ECounter::GeneratedHz, -1));
    assert(!Window.Observe(ECounter::Count, 1));
    assert(!Window.Observe(ECounter::CollisionReady, 2));
    assert(!Window.Observe(ECounter::VsmPages, 1.5));
    assert(!Window.Observe(ECounter::GeneratedHz, 60, ESource::WindowsMemory));
    assert(Window.Observe(ECounter::AvailableRamBytes, 0, ESource::WindowsMemory));
    assert(!Window.Observe(ECounter::AvailableRamBytes, 10));
    assert(!Window.Snapshot().Valid() && Window.Snapshot().Rejected == 11);
    Window.Stop();

    assert(Window.Start(EClock::EngineEndFrame, 16));
    auto Photo = Sample(100);
    Photo.Markers = static_cast<std::uint32_t>(EMarker::Photograph);
    assert(Window.Push(Photo));
    for (std::size_t I = 0; I < FFrameWindow::Capacity; ++I)
        assert(Window.Push(Sample(10)));
    assert(Window.Observe(ECounter::GrassTiles, 2));
    auto Event = Sample(61);
    Event.GameMs = 0;
    Event.GpuMs = 53;
    Event.Markers = static_cast<std::uint32_t>(EMarker::Camera);
    assert(Window.Push(Event));
    assert(Window.Observe(ECounter::GrassTiles, 0));
    const auto Ring = Window.Snapshot();
    assert(Ring.Count == 512 && Ring.Accepted == 514 && Ring.HasPhotograph);
    assert(Ring.Valid() && !Ring.CleanTiming());
    assert(Window.At(0)->Milliseconds == 10 && !Window.At(512));
    assert(Window.At(511)->Milliseconds == 61);
    assert(Ring.WorstInterval == 514 && Ring.Worst.Markers == Event.Markers);
    assert(Ring.Game.Samples == 1 && Ring.Game.Latest == 0 && !Ring.Render.Valid());
    assert(Ring.Gpu.Latest == 53 && !Ring.Gpu.PeriodMs() && Ring.MedianMs == 10);
    const auto Tiles = Ring.Session[static_cast<std::size_t>(ECounter::GrassTiles)];
    assert(Tiles.Samples == 2 && Tiles.Latest == 0 && Tiles.Peak == 2 && Tiles.Mean == 1);
    assert(Tiles.PeriodMs() == 61 && Tiles.AgeMs(Ring.CapturedMs + 50) == 50);
    assert(!Tiles.AgeMs(-1));
    const auto Json = Export.Encode(Ring);
    assert(Json.find("\"rendered_hz\":null") != Json.npos);
    assert(Json.find("\"visible_instances\":null") != Json.npos);
    assert(Json.find("\"photograph\":true") != Json.npos);
    assert(Json.find("\"generated_hz\":null") != Json.npos);
    assert(Json.find("\"game_ms\":{\"n\":1") != Json.npos);
    assert(Json.find("\"gpu_ms\":{\"n\":1") != Json.npos);
    auto Corrupt = Ring;
    Corrupt.MedianMs = std::numeric_limits<double>::quiet_NaN();
    assert(Export.Encode(Corrupt).empty());
}

#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
static bool Record(FFrameWindow& Window, const FInterval& Frame)
{
    return Window.Push(Frame);
}

// Synthetic API cost only, no UE delegates, memory sampling, painting or GPU.
// Keep the disabled call and snapshot sort observable to the optimizer.
static double Measure(int Mode)
{
    FFrameWindow Window;
    if (Mode) Window.Start(EClock::EngineEndFrame, 1000. / 60);
    auto Frame = Sample(16);
    constexpr int Iterations = 120000;
    double Checksum = 0;
    const auto Begin = std::chrono::steady_clock::now();
    for (int I = 1; I <= Iterations; ++I)
    {
        Frame.Milliseconds = 10. + I % 17;
        Checksum += Record(Window, Frame);
        if (Mode == 2 && I % 9 == 0) Checksum += Window.Snapshot().Low1PctHz;
    }
    const auto End = std::chrono::steady_clock::now();
    assert(Mode ? Checksum >= Iterations : Checksum == 0);
    assert(Window.Snapshot().Accepted == (Mode ? Iterations : 0));
    return std::chrono::duration<double, std::nano>(End - Begin).count() / Iterations;
}

int main(int Argc, char** Argv)
{
    if (Argc == 2 && std::string_view(Argv[1]) == "--replay")
    {
        FFrameWindow Window;
        Window.Start(EClock::CsvFrameTime, 1000. / 60);
        std::size_t N = 0;
        double Ms;
        while (std::cin >> Ms)
            if (++N > Window.Capacity || !Window.Push(Sample(Ms))) return 1;
        if (!N || !std::cin.eof()) return 1;
        Window.Stop();
        FSummaryJson Export;
        std::cout << Export.Encode(Window.Snapshot()) << '\n';
        return 0;
    }
    Test();
    std::cout << "PASS ring, validity, pace, scopes, events and export. Bytes " << sizeof(FFrameWindow) << '\n';
    std::cout << "Synthetic ns/interval, disabled, record only, snapshot every ninth interval\n";
    for (int Round = -1; Round < 9; ++Round)
    {
        double Ns[3];
        for (int I = 0; I < 3; ++I)
        {
            const int Mode = (I + Round + 3) % 3;
            Ns[Mode] = Measure(Mode);
        }
        if (Round >= 0) std::cout << Ns[0] << ',' << Ns[1] << ',' << Ns[2] << '\n';
    }
}
