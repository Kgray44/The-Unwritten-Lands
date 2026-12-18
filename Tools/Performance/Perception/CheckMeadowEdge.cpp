// Synthetic near-threshold movement. No engine, component or timing evidence.
#include "../../../Source/UnwrittenLands/Performance/Perception/MeadowEdge.h"
#include <algorithm>
#include <cstdio>
#include <limits>
#include <random>

namespace
{
using Unwritten::Perception::FMeadowEdge;
struct Pose
{
    double X,Y,LX,LY;
    bool Due(int I,int J,double R,double& D,double& A) const
    {
        const double DX=(I+.5)*1200.-X,DY=(J+.5)*1200.-Y;
        D=std::sqrt(DX*DX+DY*DY);
        A=DX*LX+DY*LY;
        return D<=R+900. && (D<=2750. || A>=-.15*D);
    }
    bool Due(int I,int J,double R) const
    {
        double D,A;
        return Due(I,J,R,D,A);
    }
};
}

int main()
{
    FMeadowEdge Edge;
    auto Never=[](int,int){return false;};
    if (!Edge.Wake(4800.,Never)) return 1;
    Edge.Begin(4800.);
    if (Edge.Wake(4800.,Never) || !Edge.Wake(4801.,Never)) return 2;
    Edge.Reject(-71,-4,5800.,1.);
    Edge.Reject(14,1,2850.,-2800.);
    if (Edge.Count()!=2 || !Edge.Wake(4800.,[](int X,int Y){return X==-71 && Y==-4;})) return 3;
    Edge.Reject(0,0,5801.,1.);
    if (Edge.Count()!=2 || Edge.Wake(4800.,Never)) return 4;
    for (int K=0;K<15;++K) Edge.Reject(K,20,5720.,0.);
    if (!Edge.Wake(4800.,Never) || Edge.Count()!=16) return 5;
    Edge.Begin(4800.);
    Edge.Reject(0,0,100.,std::numeric_limits<double>::quiet_NaN());
    if (!Edge.Wake(4800.,Never)) return 6;
    Edge.Begin(1999.);
    if (!Edge.Wake(1999.,Never)) return 7;
    std::mt19937 Random(1166);
    auto Unit=[&](){return double(Random())/4294967296.;};
    unsigned Peak=0,Wakes=0,Queries=0,New=0;
    constexpr int Trials=16000;
    for (int K=0;K<Trials;++K)
    {
        const double R=K%4==0 ? 2000. : K%4==1 ? 4800. : K%4==2 ? 6200. : 2000.+4200.*Unit();
        const double H=6.284*Unit(),Turn=(K%2 ? 1. : -1.)*.08944;
        const double Walk=6.284*Unit(),Travel=K%3 ? 99.99999 : 99.*Unit();
        const Pose Before{(Unit()-.5)*120000.,(Unit()-.5)*120000.,std::cos(H),std::sin(H)};
        const Pose After{Before.X+Travel*std::cos(Walk),Before.Y+Travel*std::sin(Walk),
                         std::cos(H+Turn),std::sin(H+Turn)};
        const int CX=int(std::floor(Before.X/1200.)),CY=int(std::floor(Before.Y/1200.));
        const int N=int(std::ceil((R+900.)/1200.));
        Edge.Begin(R);
        unsigned Due=0;
        // Exhaust a larger square than either native enumeration, with a
        // settled resident disk plus a random subset of retained old keys.
        for (int J=CY-N-2;J<=CY+N+2;++J)
        for (int I=CX-N-2;I<=CX+N+2;++I)
        {
            double D,A;
            ++Queries;
            if (Before.Due(I,J,R,D,A) || (D<R+1900. && Unit()<.2)) continue;
            if (std::abs(I-CX)<=N && std::abs(J-CY)<=N) Edge.Reject(I,J,D,A);
            if (After.Due(I,J,R))
            {
                if (!Edge.Wake(R,[=](int X,int Y){return X==I && Y==J;})) return 10;
                ++Due;
            }
        }
        const bool Wake=Edge.Wake(R,[&](int I,int J){return After.Due(I,J,R);});
        if (Wake!=(Due>0)) return 8;
        Peak=std::max(Peak,Edge.Count());
        Wakes+=Wake;
        New+=Due;
    }
    std::printf("trials=%d keys=%u eligible=%u wakes=%u peak=%u bytes=%zu\n",
                Trials,Queries,New,Wakes,Peak,sizeof(Edge));
    return Wakes && Wakes<Trials && New>=Wakes ? 0 : 9;
}
