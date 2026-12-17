// Portable 073 solver comparison. No engine content or world data.
#include <array>
#include <bit>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#ifdef UL_ROOT_COUNT
namespace Stock { inline std::uint64_t Calls{}; }
namespace Sweep { inline std::uint64_t Calls{}, Bounds{}; }
#endif
#include "Stock.h"
#include "Sweep.h"

struct Point
{
    double X,Y,Z;
    Point operator+(Point B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Point operator*(double S) const { return {S*X,S*Y,S*Z}; }
};
struct Patch
{
    Point Centre, Across, Along;
    double Pitch;
};

#ifdef UL_ROOT_COUNT
static std::uint64_t bits(double X) { return std::bit_cast<std::uint64_t>(X); }
static void demand(bool OK, unsigned I, const char* Tag)
{
    if (!OK)
    {
        std::fprintf(stderr,"failed %s case %u\n",Tag,I);
        std::exit(1);
    }
}

#endif

// Continuous piecewise affine height, including negative lattice coordinates.
// A repeatable arithmetic load, independent of the UE vertex-buffer cache.
static double floorAt(double X,double Y,double Pitch)
{
    const auto level=[](int I,int J)
    {
        auto V=std::uint32_t(I)*0x1234567u+std::uint32_t(J)*0x73ca9e37u;
        V^=V>>14;
        return (double(V&511)-255.)*.125;
    };
    X/=Pitch;
    Y/=Pitch;
    int I=int(std::floor(X)),J=int(std::floor(Y)),Step=1;
    double U=X-I,V=Y-J;
    if (U+V>1.) { ++I; ++J; Step=-1; U=1.-U; V=1.-V; }
    const double H=level(I,J);
    return H+U*(level(I+Step,J)-H)+V*(level(I,J+Step)-H);
}

static std::vector<Patch> cases(int Set)
{
    std::uint32_t Seed=78231;
    auto unit=[&] {
        Seed=1664525u*Seed+1013904223u;
        return double(Seed>>8)/16777216.;
    };
    std::vector<Patch> P;
    P.reserve(12000);
    for (int I=0;I<12000;++I)
    {
        const double Scale=I%3 ? 1. : .24;
        const double Angle=unit()*6.283185307179586;
        const double C=std::cos(Angle), S=std::sin(Angle);
        const double Pitch=Set==0 ? 400. : Set==1 ? (I%2 ? 200. : 800.) :
                           Set==2 ? (I%2 ? 25. : 50.) : 200.+600.*unit();
        Point Centre{200000.*unit()-100000.,200000.*unit()-100000.,25.*unit()-12.};
        Point A{C,S,unit()-.5},B{-S,C,unit()-.5};
        A=A*(Scale*(.1+unit()*1.5));
        B=B*(Scale*(.1+unit()*1.9));
        if (Set==3)
        {
            // Tangency, tiny signed offsets, a corner on a diagonal, exact
            // degeneracy, and outside-domain fallback. Do not assume yaw 0.
            constexpr double E[]={0.,1.e-9,-1.e-9,.049,-.049,.051,-.051};
            const double L=Pitch*((I%19)-9)+E[I%7];
            if (I%4==0) Centre.X=L-74.*A.X-30.*B.X;
            if (I%4==1) Centre.Y=L+10.*A.Y+75.*B.Y;
            if (I%4==2) Centre.X=L-Centre.Y-46.*(A.X+A.Y)-58.*(B.X+B.Y);
            if (I%4==3) A=B;
            if (I%29==0) Centre.X=-130000.;
            if (I%71==0) A.X=9.;
        }
        P.push_back({Centre,A,B,Pitch});
    }
    return P;
}

template<bool Candidate, class F> static double run(const Patch& P,const F& Floor)
{
    if constexpr (Candidate)
        return Sweep::MarramSeat(P.Centre,P.Across,P.Along,P.Pitch,Floor);
    else return Stock::MarramSeat(P.Centre,P.Across,P.Along,P.Pitch,Floor);
}

#ifdef UL_ROOT_COUNT
static void verify(int Set,const std::vector<Patch>& Work)
{
    Stock::Calls=Sweep::Calls=Sweep::Bounds=0;
    std::uint64_t Samples=0, Corrected=0;
    std::array<std::array<std::uint64_t,2>,8192> Trace;
    unsigned I=0;
    for (const auto& P:Work)
    {
        unsigned N=0,Cursor=0;
        auto Record=[&](double X,double Y)
        {
            demand(N<Trace.size(),I,"trace limit");
            Trace[N++]={bits(X),bits(Y)};
            return floorAt(X,Y,P.Pitch);
        };
        auto Replay=[&](double X,double Y)
        {
            demand(Cursor<N,I,"extra sample");
            if (bits(X)!=Trace[Cursor][0] || bits(Y)!=Trace[Cursor][1])
            {
                std::fprintf(stderr,"set=%d index=%u/%u pitch=%.17g stock=(%.17g,%.17g) trial=(%.17g,%.17g)\n",
                    Set,Cursor,N,P.Pitch,std::bit_cast<double>(Trace[Cursor][0]),std::bit_cast<double>(Trace[Cursor][1]),X,Y);
                demand(false,I,"sample order");
            }
            ++Cursor;
            return floorAt(X,Y,P.Pitch);
        };
        const double Reference=run<false>(P,Record);
        const double Proposal=run<true>(P,Replay);
        demand(std::isfinite(Reference) && bits(Reference)==bits(Proposal) && N==Cursor,I,"height and count");
        Samples+=N;
        if (Reference>0.) ++Corrected;
        ++I;
    }
    demand(Stock::Calls==24*Work.size() && Sweep::Calls<=Stock::Calls,I,"work");
#ifdef UL_ROOT_SWEEP
    if (Set!=2) demand(Sweep::Bounds && Sweep::Calls+Sweep::Bounds<Stock::Calls,I,"inactive filter");
    else
#endif
        demand(!Sweep::Bounds && Stock::Calls==Sweep::Calls,I,"fallback");
    std::printf("set=%d patches=%u samples=%llu corrections=%llu stock_cross=%llu trial_cross=%llu bounds=%llu\n",
                Set,I,Samples,Corrected,Stock::Calls,Sweep::Calls,Sweep::Bounds);
}
#else
static volatile double Sink;
template<bool Candidate> static double measure(const std::vector<Patch>& Work)
{
    double Sum=0.;
    using Clock=std::chrono::steady_clock;
    const auto Begin=Clock::now();
    for (const auto& P:Work)
        Sum+=run<Candidate>(P,[&](double X,double Y){return floorAt(X,Y,P.Pitch);});
    const auto End=Clock::now();
    Sink=Sum;
    return std::chrono::duration<double,std::milli>(End-Begin).count();
}
#endif

int main()
{
    for (int Set=0;Set<4;++Set)
    {
        const auto Work=cases(Set);
#ifdef UL_ROOT_COUNT
        verify(Set,Work);
#else
        measure<false>(Work); measure<true>(Work);
        for (int Round=0;Round<12;++Round)
        {
            double A,B;
            if (Round%2) { B=measure<true>(Work); A=measure<false>(Work); }
            else { A=measure<false>(Work); B=measure<true>(Work); }
            std::printf("pair %d %d %.6f %.6f\n",Set,Round,A,B);
        }
#endif
    }
}
