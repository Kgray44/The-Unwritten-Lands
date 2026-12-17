// Detached game-thread CSV lifecycle and paired view fixtures.
#include "Performance/Observatory/ViewInterval.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace
{
using namespace Unwritten::Observatory;
constexpr std::uint64_t Base = (1ull << 33) + 19;

void Check(bool Passed)
{
    if (!Passed) std::abort();
}

FViewInterval Timeline(int Rows)
{
    FViewInterval Span;
    Check(Span.Begin(Base, 0));
    for (int I=0; I<Rows; ++I)
    {
        if (I == Rows-1) Check(Span.StopRequested(Base+I, I));
        Check(Span.EndFrame(Base+I, I));
    }
    Check(Span.EndFrame(Base+Rows, Rows));
    Check(Span.Finish(Base+Rows, Rows+1));
    return Span;
}

FViewSample Sample(int I, bool Peer)
{
    const int W = Peer ? 701 : 969;
    return {Base+I, {W, 601, W+207, 780, .875f, 1, 4, W+207, 800, 0, 0, 0, 10, 0, true},
            I == 7 ? 0u : 81u, I == 8 ? 78.f : 74.f, I == 7};
}

void Both(int Rows, int Fault)
{
    auto Host = std::make_unique<FViewJournal>(EViewRole::Host);
    auto Peer = std::make_unique<FViewJournal>(EViewRole::Peer);
    FPairedRaster Result;
    auto Span = Timeline(Rows);
    auto Read = [&]() { return Span.Inspect(*Host, *Peer, Result); };
    Check(Read() == EViewStatus::Pending);
    const int Sentinel = Rows-5;
    for (int I=0; I<Sentinel; ++I)
    {
        auto A = Sample(I, false);
        if (I == 3) A.Layout.RasterX += 10; // deliberately outside measured interval
        if (I == 8)
        {
            if (Fault == 1) A.Layout.RasterLeft += 2;
            if (Fault == 2) A.Layout.ViewX += 2;
            if (Fault == 3) A.Layout.ScreenPercentage = false;
            if (Fault == 4) A.Layout.SecondaryMethod = 1;
            if (Fault == 5) A.Layout.SecondaryFraction = .7f;
        }
        Host->Append(A);
        if (I != 8 || Fault != 6) Peer->Append(Sample(I, true));
    }
    Host->Append(Sample(Sentinel, false));
    if (!Fault) Check(Read() == EViewStatus::Pending);
    Peer->Append(Sample(Sentinel, true));
    if (Fault)
    {
        Check(Read() == (Fault == 6 ? EViewStatus::Incomplete : EViewStatus::Changed));
        Check(Result.RawFrames == 0 && !Result.Pair.Complete());
        return;
    }
    Check(Read() == EViewStatus::Complete && Result.RawFrames == std::uint32_t(Rows));
    Check(Result.Pair.Host.Samples == std::uint32_t(Rows-10));
    Check(Result.Pair.Peer.Layout.RasterX == 701 && Result.Pair.Host.Layout.OutputTop == 10);
    if (Rows >= 16)
    {
        Check(Result.Pair.Host.Cuts == 1 && Result.Pair.Peer.KeyChanges == 2);
        Check(Result.Host.MinFov == 74 && Result.Host.MaxFov == 78 && Result.Peer.UnknownKeys == 1);
    }
    Check(Span.Inspect(*Peer, *Host, Result) == EViewStatus::Incomplete);
    Check(!Result.Pair.Complete());
}

void Broken()
{
    for (int Mode=0; Mode<10; ++Mode)
    {
        FViewInterval Span;
        if (Mode == 0) { Check(!Span.Begin(Base, 1)); continue; }
        Check(Span.Begin(Base, 0));
        if (Mode == 1) { Check(!Span.Begin(Base, 0)); continue; }
        if (Mode == 2) { Check(!Span.StopRequested(Base, 0)); continue; }
        if (Mode == 3) { Check(!Span.EndFrame(Base, 1)); continue; }
        if (Mode == 4) { Check(!Span.EndFrame(Base+1, 0)); continue; }
        for (int I=0; I<11; ++I) Check(Span.EndFrame(Base+I, I));
        if (Mode == 5) { Check(!Span.Finish(Base+11, 11)); continue; }
        Check(Span.StopRequested(Base+11, 11));
        if (Mode == 6) { Check(!Span.StopRequested(Base+11, 11)); continue; }
        Check(Span.EndFrame(Base+11, 11));
        if (Mode == 7) { Check(!Span.Finish(Base+12, 12)); continue; }
        Check(Span.EndFrame(Base+12, 12));
        if (Mode == 8) Check(!Span.EndFrame(Base+13, 13));
        if (Mode == 9) Check(!Span.Finish(Base+12, 12));
        Check(!Span.Finish(Base+12, 13));
    }
    FViewInterval Limit;
    Check(Limit.Begin(Base, 0));
    for (int I=0; I<int(FViewInterval::MaxRows); ++I) Check(Limit.EndFrame(Base+I, I));
    Check(!Limit.EndFrame(Base+FViewInterval::MaxRows, FViewInterval::MaxRows));
}
}

int main()
{
    Broken();
    for (int I=0; I<=6; ++I) Both(438, I);
    for (int N : {11, 604, 637, int(FViewInterval::MaxRows)}) Both(N, 0);
    std::printf("PASS: CSV callback sequence, catch-up, trim, role separation, drift, FOV, gaps, capacity. Bytes/role=%zu\n",
                sizeof(FViewJournal));
}
