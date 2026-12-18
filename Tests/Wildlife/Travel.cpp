#include "../../Source/UnwrittenLands/Wildlife/WildTravel.h"
#include <cassert>
#include <cstdio>
using namespace Wilds;

// Inspect actual horizontal motion, independent of the route generator.
// The former oval always turned the same way at both ends even when
// the distances and cross-shore offsets changed.
static void CheckTurns()
{
    int left=0,right=0,changed=0,continued=0;
    double peak=0.;
    for (uint32_t k=1;k<=128;++k)
    {
        int previous=0;
        auto a=Seabird(k,2,-.2),b=Seabird(k,2,0.);
        bool hasLeft=false,hasRight=false;
        for (int j=1;j<=3000;++j)
        {
            const double t=.2*j;
            const auto c=Seabird(k,2,t);
            const double dx=b.Along-a.Along,dy=b.Across-a.Across;
            const double ex=c.Along-b.Along,ey=c.Across-b.Across;
            if ((dx<0.)!=(ex<0.))
            {
                const int turn=dx*ey-dy*ex>0. ? 1 : -1;
                if (turn==1) { ++left; hasLeft=true; }
                else { ++right; hasRight=true; }
                if (previous) (previous==turn ? continued : changed)++;
                previous=turn;
            }
            const double acceleration=std::hypot(ex-dx,ey-dy)/.04;
            peak=std::max(peak,acceleration);
            assert(std::hypot(ex,ey)>18. && std::hypot(ex,ey)<320.);
            a=b;
            b=c;
        }
        assert(hasLeft && hasRight);
    }
    std::printf("Coastal banks in 128 ten-minute flights: %d left, %d right, %d changed, %d continued, peak acceleration %.1f cm/s^2\n",left,right,changed,continued,peak);
    assert(continued>500 && changed>500 && peak<500.);
}

int main()
{
    CheckTurns();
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
    for (int deg=-180;deg<=180;++deg)
    for (int j=0;j<3;++j)
    {
        const double a=deg*3.141592653589793/180.,x=std::cos(a),y=std::sin(a);
        const double rest=SwimYaw(x,y,0.,j);
        assert(x*std::cos(rest)+y*std::sin(rest)<-.99999);
        assert(std::cos(SwimYaw(x,y,1.,j))>.99999);
        assert(std::cos(SwimYaw(x,y,-1.,j))<-.99999);
        for (double sign:{-1.,1.})
        {
            double previous=rest;
            for (int i=1;i<=100;++i)
            {
                const double yaw=SwimYaw(x,y,sign*.01*i,j);
                assert(std::cos(yaw-previous)>std::cos(.039));
                previous=yaw;
            }
        }
    }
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
                assert(std::abs(p.Travel)<=1.);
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
