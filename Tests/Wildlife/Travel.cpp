#include "../../Source/UnwrittenLands/Wildlife/WildTravel.h"
#include <cassert>
#include <cstdio>
using namespace Wilds;

int main()
{
    double fastest=0.,slowest=1.e6,maxRadius=0.,leastChange=1.e6;
    int runs=0;
    for (unsigned k:{8u,916u,618u,44u,17u,951u,1166u})
    for (int i=0;i<6;i++)
    {
        auto a=Seabird(k,i,0.);
        double diff=0.;
        for (int j=1;j<=7200;++j)
        {
            double t=j/60.;
            const auto b=Seabird(k,i,t);
            const auto c=Seabird(k,i,t+6.283185307179586/.283);
            diff+=std::hypot(b.Along-c.Along,b.Across-c.Across)/7200.;
            const double v=60.*std::hypot(b.Along-a.Along,b.Across-a.Across);
            assert(v>90. && v<1600.);
            slowest=std::min(v,slowest);
            fastest=std::max(v,fastest);
            maxRadius=std::max(maxRadius,std::hypot(b.Along,b.Across,b.Height));
            a=b;
        }
        leastChange=std::min(leastChange,diff);
        ++runs;
    }
    assert(leastChange>3000. && maxRadius<9750.);
    std::printf("Gulls %d paths, horizontal speed %.1f..%.1f cm/s, radius %.1f cm, min mean displacement at old repeat %.1f cm\n",runs,slowest,fastest,maxRadius,leastChange);
    assert(SwimReach(-1,[](int x,int y){return x>-120 || y!=-36;})==73);
    assert(SwimReach(1,[](int,int){return false;})==25);
    assert(SwimReach(-1,[](int,int){return true;})==625);
    for (double reach:{265.,625.})
    {
        double top=0.,minRun=9999.;
        for (unsigned k=0;k<64;k++)
        for (int i=0;i<3;i++)
        {
            double lo=0.,hi=0.,last=Swim(k,i,0.,reach,reach).Along;
            bool forward=false,back=false;
            for (int j=1;j<=10800;++j)
            {
                const auto p=Swim(k,i,j/60.,reach,reach);
                const double v=60.*(p.Along-last);
                assert(std::abs(p.Across)<=17.5 && std::abs(p.Along)<=reach+2.);
                assert(p.Downstream>=0. && p.Downstream<=1.);
                forward|=v>18.;
                back|=v<-18.;
                top=std::max(top,std::abs(v));
                lo=std::min(lo,p.Along);hi=std::max(hi,p.Along);last=p.Along;
            }
            assert(forward && back);
            minRun=std::min(minRun,hi-lo);
        }
        std::printf("Trout 192 paths, peak speed %.1f cm/s, shortest range %.1f cm at full reach\n",top,minRun);
        assert(top<184. && minRun>std::max(180.,.67*reach));
    }
}
