// Standalone C++20. Define EXPLORER_SPOOL_TEST outside the Unreal target.
#if defined(EXPLORER_SPOOL_TEST)
#include "../ExplorerSpoolTurns.h"
#include "../../Engineering/CableStock.h"
#include <cstdio>
#include <limits>
#include <set>

namespace
{
using ExplorerSpool::FWinding;
using namespace Ingenuity::Forge;
int Stations=0,Joins=0;
double MaxError=0.;

bool Verify(double R)
{
    FWinding W;
    if (!W.Build(R,2400.) || W.Count<1 || W.Count>FWinding::MaxLayers) return false;
    double Last=-1.;
    for (int I=0;I<=4800;++I)
    {
        const double Paid=I*.5;
        const auto A=W.Tip(W.Stock-Paid);
        const auto B=W.Tip(W.Stock-Paid);
        const double Travel=W.Tip(W.Stock).Turns-A.Turns;
        if (!(Travel>Last) || A.Turns!=B.Turns || A.R!=B.R || A.X!=B.X ||
            std::abs(A.X)+R+.50>W.HalfWidth || A.R+R>W.Rim || A.R<W.Core+R-1.e-8) return false;
        // Rotation about +X must put the moving wrap on the same departure side.
        const double T=FWinding::Tau*A.Turns,Y=A.R*std::cos(-T),Z=A.R*std::sin(-T);
        if (std::abs(Y*std::cos(T)-Z*std::sin(T)-A.R)>1.e-7 ||
            std::abs(Y*std::sin(T)+Z*std::cos(T))>1.e-7) return false;
        ++Stations;
        Last=Travel;
    }
    double Prior=0.;
    for (int I=0;I<=4800;++I)
    {
        const double T=W.Tip(I*.5).Turns;
        if (I && !(T>Prior)) return false;
        Prior=T;
    }
    for (int I=0;I<W.Count;++I)
    {
        const auto& Layer=W.Layers[I];
        if (I+1<W.Count)
        {
            const auto A=W.At(I,W.Passes+.5),B=W.At(I+1,0.);
            if (std::abs(A.X-B.X)+std::abs(A.R-B.R)+std::abs(A.Turns-B.Turns)>1.e-8) return false;
            ++Joins;
        }
        // Independent 512-interval chord integral over the arc only. Check
        // the length recovered by inversion, including within each interval.
        double Arc=0.;
        auto A=W.At(I,W.Passes);
        for (int J=1;J<=512;++J)
        {
            const double Phase=J/1024.;
            const auto B=W.At(I,W.Passes+Phase);
            Arc+=std::hypot(B.X-A.X,std::hypot(B.R-A.R,
                2.*std::sqrt(A.R*B.R)*std::sin(FWinding::Tau/2048.)));
            const double T=W.Stop(I,Layer.Start+Layer.Straight+Arc)-W.Passes;
            MaxError=std::max(MaxError,std::abs(Phase-T)*FWinding::Tau*B.R);
            A=B;
        }
    }
    return MaxError<.02;
}
}

int main()
{
    FWinding W;
    if (W.Build(0.,2400.) || W.Build(.39,-1.) || W.Build(.39,2401.) ||
        W.Build(std::numeric_limits<double>::quiet_NaN(),1.)) return 1;
    std::set<long long> Radii;
    auto Add=[&](double R){Radii.insert(std::llround(R*1.e10));};
    for (int G=0;G<3;++G) Add(Copper::StockFor(static_cast<Copper::Grade>(G)).RadiusCm());
    int Cases=3;
    for (int N=2,Limit=9;N<=6;++N,Limit*=3)
    {
        for (int I=0;I<Limit;++I)
        {
            Cable::Recipe Stock;
            Stock.Count=static_cast<std::uint8_t>(N);
            int Code=I;
            for (int J=0;J<N;++J,Code/=3)
                Stock.Cores[J]={static_cast<Cable::Colour>(J),static_cast<Copper::Grade>(Code%3)};
            if (!Stock.Valid()) return 2;
            Add(Stock.RadiusCm());
            ++Cases;
        }
    }
    for (const auto Key:Radii) if (!Verify(double(Key)/1.e10)) return 3;
    std::printf("SPOOL_TEST stock=%d radii=%zu samples=%d joins=%d max_arc_cm=%.6f\n",
        Cases,Radii.size(),Stations,Joins,MaxError);
    return Cases==1092 && Radii.size()==33 && Joins==134 ? 0 : 4;
}
#endif
