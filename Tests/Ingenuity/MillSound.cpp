#define INGENUITY_MILL_PCM_TEST
#include "../../Source/UnwrittenLands/Engineering/MillSound.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

namespace
{
void Require(bool Ok,int Line)
{
    if (Ok) return;
    std::fprintf(stderr,"Mill PCM check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(Expression) Require((Expression),__LINE__)

struct FStats { double Rms; int Peak, Rises; };

FStats Measure(FMillMix Mix)
{
    FMillSynth A,B;
    FMillSynth::Block X,Y;
    double Squares=0.;
    int Peak=0, Rises=0, Previous=0;
    for (int N=0;N<32;++N)
    {
        A.Fill(Mix,X);
        B.Fill(Mix,Y);
        CHECK(X==Y);
        for (const int S : X)
        {
            Squares+=double(S)*S;
            Peak=std::max(Peak,std::abs(S));
            if (Previous<=0 && S>0) ++Rises;
            Previous=S;
        }
    }
    CHECK(Peak<32767);
    if (Mix.Audible()) CHECK(Peak>100);
    for (int K=0;K<8;++K) A.Fill({},X);
    CHECK(std::all_of(X.begin(),X.end(),[](int V) { return V==0; }));
    return {std::sqrt(Squares/(32.*FMillSynth::Frames))/32767.,Peak,Rises};
}

void Route()
{
    Machine M;
    auto Advance=[&](int Steps)
    {
        for (int K=0;K<Steps;++K) CHECK(M.Advance(Machine::Step));
        CHECK(M.Valid());
        return FMillMix::Read(M);
    };
    CHECK(!FMillMix::Read(M).Audible());
    for (int K=0;K<4;++K) CHECK(M.Command(Action::Snap));
    CHECK(M.Command(Action::Open));
    const auto Stall=Advance(1);
    CHECK(Stall.Flow>0 && !Stall.Shaft);
    for (int K=0;K<3;++K) CHECK(M.Command(Action::Open));
    const auto LiftMix=Advance(60);
    CHECK(LiftMix.Flow>Stall.Flow && LiftMix.Shaft>0 && !LiftMix.Generator);
    CHECK(M.Command(Action::Select));
    const auto Running=Advance(360);
    CHECK(Running.Generator>0 && Running.Shaft>0 && !Running.Pump && !Running.Blade);
    for (int K=0;K<4;++K) CHECK(M.Command(Action::Close));
    CHECK(M.Command(Action::Select));
    CHECK(!Advance(10).Audible() && M.LightJ>0.);
    CHECK(M.Command(Action::Select));
    const auto Return=Advance(20);
    CHECK(Return.Pump>0 && Return.Flow>0 && !Return.Shaft && !Return.Blade);
    CHECK(M.Command(Action::Select));
    const auto Stroke=Advance(9);
    CHECK(Stroke.Blade>0 && !Stroke.Shaft && !Stroke.Pump && !Stroke.Flow);
    CHECK(Advance(5).Blade!=Stroke.Blade);
    CHECK(M.Command(Action::Brake));
    CHECK(!FMillMix::Read(M).Audible());
    const auto Spill=Measure(Stall), Hoist=Measure(LiftMix);
    const auto ChargeMix=Measure(Running), PumpMix=Measure(Return), Cut=Measure(Stroke);
    CHECK(Spill.Rms<Hoist.Rms && Cut.Rises>PumpMix.Rises);
    std::printf("Normalized mono RMS stall %.4f lift %.4f charge %.4f pump %.4f saw %.4f\n",
                Spill.Rms,Hoist.Rms,ChargeMix.Rms,PumpMix.Rms,Cut.Rms);
}
}

int main()
{
    constexpr int Capacity=FMillSynth::Bytes*FMillSynth::MaxBlocks;
    CHECK(FMillSynth::BlocksDue(-1)==0 && FMillSynth::BlocksDue(0)==3);
    CHECK(FMillSynth::BlocksDue(std::numeric_limits<int>::max())==0);
    for (int B=0;B<=Capacity;++B)
    {
        const int Fill=FMillSynth::BlocksDue(B)*FMillSynth::Bytes;
        CHECK(Fill>=0 && B+Fill<=Capacity && B+Fill>Capacity-FMillSynth::Bytes);
    }
    CHECK(Measure({}).Peak==0);
    CHECK(Measure({0,1}).Rises>Measure({0,.25f}).Rises);
    Route();
    const FMillMix Full{1,1,1,1,1}; // synthetic headroom stress across all layers
    const auto Stress=Measure(Full);
    FMillSynth Synth;
    FMillSynth::Block Block;
    constexpr int Iterations=2000;
    int Sum=0;
    const auto Start=std::chrono::steady_clock::now();
    for (int K=0;K<Iterations;++K)
    {
        Synth.Fill(Full,Block);
        Sum+=Block[K%Block.size()];
    }
    const auto Stop=std::chrono::steady_clock::now();
    const double Us=std::chrono::duration<double,std::micro>(Stop-Start).count()/Iterations;
    std::printf("Mill PCM PASS queue %d bytes peak %d/32767, %.2f us/block (%d blocks, checksum %d)\n",
                Capacity,Stress.Peak,Us,Iterations,Sum);
}
