// Detached RT/GT handoff test. Synthetic layouts and frame IDs only.
#include "Performance/Observatory/ViewJournal.h"
#include <cstdlib>
#include <cstdio>
#include <limits>
#include <memory>
#include <thread>

using namespace Unwritten::Observatory;
namespace
{
void Verify(bool OK)
{
    if (!OK) std::abort();
}

FViewSample Sample(std::uint64_t Frame, bool Peer=false)
{
    const auto W = Peer ? 800 : 1280;
    return {Frame, {W, 720, 2*W, 1440, 1.f, 1, 4}, Frame >= 13 ? 9u : 8u, 75.f, Frame == 13};
}

void Pair()
{
    auto A = std::make_unique<FViewJournal>(EViewRole::Host);
    auto B = std::make_unique<FViewJournal>(EViewRole::Peer);
    auto Read = [&]() { return ReadViews(*A,*B,10,16); };
    for (unsigned I=8; I<=16; ++I)
    {
        A->Append(Sample(I));
        if (I < 16) B->Append(Sample(I,true));
    }
    Verify(!Read().Complete() && Read().Peer.Status == EViewStatus::Pending);
    B->Append(Sample(16,true));
    const auto V = Read();
    Verify(V.Complete() && V.Peer.Samples == 6 && V.Host.Cuts == 1 && V.Host.KeyChanges == 1);
    Verify(V.Host.Layout.RasterX == 1280 && V.Peer.Layout.OutputX == 1600);
    Verify(V.SameLayouts(V));
    auto Other = V;
    Other.Peer.Layout.AA = 2;
    Verify(!V.SameLayouts(Other));
    Verify(!ReadViews(*B,*A,10,16).Complete());
    Verify(!ReadViews(*A,*A,10,16).Complete());
    Verify(!ReadViews(*A,*B,16,16).Complete());
    Verify(!ReadViews(*A,*B,7,16).Complete());
    A->Append(Sample(16));
    Verify(Read().Host.Status == EViewStatus::Incomplete);
}

void RejectBad()
{
    for (int Mode=0; Mode<8; ++Mode)
    {
        auto Log = std::make_unique<FViewJournal>(EViewRole::Host);
        Log->Append(Sample(0));
        auto Middle = Sample(1);
        if (Mode == 0) Middle.Layout.OutputY = 0;
        if (Mode == 1) Middle.Layout.SecondaryFraction = std::numeric_limits<float>::quiet_NaN();
        if (Mode == 2) Middle.FovDegrees = 180;
        if (Mode == 3) Log->Reject();
        if (Mode == 4) Middle.Frame = 0;
        if (Mode == 6) Middle.Layout.RasterY = 600;
        if (Mode == 7) Middle.Layout.PrimaryMethod = 0;
        if (Mode != 5) Log->Append(Middle);
        Log->Append(Sample(2));
        Verify(Log->Read(0,2).Status == (Mode >= 6 ? EViewStatus::Changed : EViewStatus::Incomplete));
    }
}

void Publish()
{
    auto Log = std::make_unique<FViewJournal>(EViewRole::Host);
    std::thread Producer([&]() {
        for (unsigned I=0; I<FViewJournal::Capacity; ++I) Log->Append(Sample(I));
    });
    FViewSample S{};
    unsigned N=0;
    for (unsigned I=0; I<100000 && N<FViewJournal::Capacity; ++I)
    {
        if (!Log->Copy(N,S)) { std::this_thread::yield(); continue; }
        Verify(S.Frame == N && S.Layout == Sample(N).Layout && S.ViewKey == Sample(N).ViewKey);
        ++N;
    }
    Producer.join();
    for (; N<FViewJournal::Capacity; ++N) Verify(Log->Copy(N,S) && S.Frame == N);
    Verify(!Log->Copy(N,S));
    Verify(Log->Read(0,N-1).Status == EViewStatus::Complete);
    Verify(Log->Read(1,N).Status == EViewStatus::Incomplete);
    Log->Append(Sample(N));
    Verify(Log->Read(0,N-1).Status == EViewStatus::Incomplete);
}
}

int main()
{
    Pair();
    RejectBad();
    Publish();
    std::printf("PASS: roles, range, cuts, drift, invalid, publish, overflow. Slots=%u bytes/role=%zu\n",
                FViewJournal::Capacity, sizeof(FViewJournal));
}
