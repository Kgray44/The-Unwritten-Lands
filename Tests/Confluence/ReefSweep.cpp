#include "Expedition/ReefSweep.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>
#include <random>

namespace R=Expedition::Reef;
struct Shape { double MinX,MaxX,MinY,MaxY,MinSum,MaxSum,MinDiff,MaxDiff,Bottom,Top; };

int main()
{
    const Shape Shapes[]={
        {-50,50,-110,-22,-160,28,-28,160,-120,90},
        {-50,50,26,110,-24,160,-160,24,-120,90},
        {-41,41,-100,100,-109,109,-116,95,64,142}};
    const auto Go=[&](R::Sweep S){return R::First<Shape>(Shapes,S);};
    const auto Clear=R::State::Clear, Block=R::State::Blocked;
    R::Sweep Route{{-220,0,0},{220,0,0},{24,12,24}};
    assert(Go(Route).Result==Clear);
    Route.Half.Y=22;
    auto H=Go(Route);
    assert(H.Result==Block && H.Index==0 && std::abs(H.Time-146./440.)<1.e-9 && H.Outward.X==-1.);
    std::swap(Route.Start,Route.End);
    assert(Go(Route).Outward.X==1.);
    Route.Half={24,12,64};
    assert(Go(Route).Index==2);
    Route.Start=Route.End={0,0,0};
    assert(Go(Route).Result==Block && Go(Route).Time==0.);
    assert(Go(Route).Outward.Z==-1. && Go(Route).InitialOverlap==0.);
    Route.Half.Z=67;
    assert(Go(Route).Outward.Z==-1. && Go(Route).InitialOverlap==3.);
    Route.Half.Y=std::numeric_limits<double>::quiet_NaN();
    assert(Go(Route).Result==R::State::Invalid);
    assert(R::First<Shape>({},{{},{},{}}).Result==R::State::Invalid);
    std::mt19937 Gen(281);
    auto Coord=[&](){return double(int(Gen()%401)-200);};
    int Hits=0;
    for (int i=0;i<12000;++i)
    {
        R::Sweep S{{Coord(),Coord(),Coord()},{Coord(),Coord(),Coord()},{0,0,0}};
        H=Go(S);
        assert(H.Result!=R::State::Invalid);
        for (int j=0;j<=128;++j)
        {
            const double t=j/128.;
            const double x=std::lerp(S.Start.X,S.End.X,t);
            const double y=std::lerp(S.Start.Y,S.End.Y,t);
            const double z=std::lerp(S.Start.Z,S.End.Z,t);
            for (auto P:Shapes)
            {
                if (x<P.MinX || x>P.MaxX || y<P.MinY || y>P.MaxY || z<P.Bottom || z>P.Top ||
                    x+y<P.MinSum || x+y>P.MaxSum || x-y<P.MinDiff || x-y>P.MaxDiff) continue;
                ++Hits;
                assert(H.Result==Block && H.Time<=t+1.e-9);
            }
        }
    }
    assert(Hits>1000);
    std::printf("PASS 12000 sweeps, %d independent occupied samples\n",Hits);
}
