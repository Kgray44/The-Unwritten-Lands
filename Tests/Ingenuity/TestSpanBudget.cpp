// CPU-only solver timings. Deliberately exclude procedural mesh upload,
// UObject work, collisions against a world, and all engine rendering.
#include "Strand.h"
#include <cassert>
#include <chrono>
#include <cstdio>

int main()
{
    using namespace Ingenuity::Flex;
    using Clock=std::chrono::steady_clock;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    constexpr double Dt=1./60.;
    std::array<Span<12>,24> Lines;
    for (int Count:{1,8,24})
    {
        double Sum=0.;
        auto Tick=[&](bool Pull)
        {
            for (int I=0;I<Count;++I)
            {
                auto& S=Lines[I];
                const double Z=120.+2.*I;
                if (Pull) S.Kick({-160.,0.,120.});
                S.Advance(Dt,{-60.,-45.,Z},{-60.,45.,Z},92.);
                Sum+=S.Nodes[6].Z;
            }
        };
        for (int I=0;I<45;++I) Tick(I==1);
        std::array<double,600> Times;
        for (int I=0;I<int(Times.size());++I)
        {
            const auto Start=Clock::now();
            Tick(I%18==0);
            Times[I]=std::chrono::duration<double,std::micro>(Clock::now()-Start).count();
        }
        std::sort(Times.begin(),Times.end());
        for (int I=0;I<480;++I) Tick(false);
        for (int I=0;I<Count;++I) assert(Lines[I].Sleeping);
        const auto Start=Clock::now();
        for (int I=0;I<600;++I) Tick(false);
        const auto Idle=std::chrono::duration<double,std::micro>(Clock::now()-Start).count()/600.;
        std::printf("%d spans, active median %.3f us, p95 %.3f us, idle mean %.3f us, checksum %.1f\n",
            Count,Times[300],Times[570],Idle,Sum);
    }
    int Result=0;
    for (int I=0;I<3;++I)
    {
        Span<12> S; S.Bend=.08; S.Stiffness=HoistStiffness;
        const Point A=I==0 ? Point{-10.,35.,225.} : Point{-10.,125.,215.};
        const Point B=I==0 ? Point{-10.,115.,225.} : Point{-10.,125.,I==1 ? 54. : 204.};
        const double L=I==0 ? 80.12 : (B-A).Size();
        S.Advance(0.,A,B,L);
        S.Kick({-30.,0.,0.});
        double Peak=0.;
        for (int K=0;K<720;++K)
        {
            const auto Before=S.Nodes;
            S.Advance(Dt,A,B,L);
            if (K>=650) for(int J=1;J<12;++J)
                Peak=std::max(Peak,(Before[J]-S.Nodes[J]).Size());
        }
        std::printf("mill #%d awake=%d length %.6f of %.6f cm, drift %.6f cm\n",
            I,!S.Sleeping,S.ArcCm(),L,Peak);
        if (!S.Sleeping || std::abs(S.ArcCm()-L)>=.5) Result=1;
    }
    return Result;
}
