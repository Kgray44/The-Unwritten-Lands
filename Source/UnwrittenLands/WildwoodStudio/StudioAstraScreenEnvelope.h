#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <limits>
#include <cstdint>
namespace WildwoodStudio::AstraScreen
{
// Bounds are a conservative source-envelope proxy, not opaque foliage or
// actual rays through leaf alpha. Coordinates in metres, local terrain frame.
inline constexpr std::array<double,3> Heights{.65,1.,1.55};
inline constexpr double Reach=22.;
inline constexpr unsigned Bearings=8;
struct Box{double MinX,MinY,MinZ,MaxX,MaxY,MaxZ;std::uint64_t Id;unsigned Role;};
struct Hit{double Distance=Reach;std::uint64_t Id=0;unsigned Role=0;};
inline Hit Intersect(const Box& B,double X,double Y,double Z,double DX,double DY,double Max=Reach){
    if(!B.Id||!std::isfinite(B.MinX+B.MinY+B.MinZ+B.MaxX+B.MaxY+B.MaxZ+X+Y+Z+DX+DY+Max)||B.MinX>B.MaxX||B.MinY>B.MaxY||B.MinZ>B.MaxZ||Z<B.MinZ||Z>B.MaxZ||Max<=0.)return {};
    double Lo=0.,Hi=Max;
    const auto Clip=[&](double Origin,double Dir,double Min,double MaxEdge){
        if(std::abs(Dir)<1.e-12)return Origin>=Min&&Origin<=MaxEdge;
        double A=(Min-Origin)/Dir,C=(MaxEdge-Origin)/Dir;if(A>C)std::swap(A,C);
        Lo=std::max(Lo,A);Hi=std::min(Hi,C);return Lo<=Hi;
    };
    if(!Clip(X,DX,B.MinX,B.MaxX)||!Clip(Y,DY,B.MinY,B.MaxY)||Lo>Max)return {};
    return {Lo,B.Id,B.Role};
}
inline void Nearest(Hit& Out,const Hit& H){if(H.Id&&(!Out.Id||H.Distance<Out.Distance||(H.Distance==Out.Distance&&H.Id<Out.Id)))Out=H;}
}
