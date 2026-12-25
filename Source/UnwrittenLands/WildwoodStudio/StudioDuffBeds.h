#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::DuffBeds {
inline double Sat(double x){return std::clamp(x,0.,1.);}
inline double Smooth(double a,double b,double x){const double v=Sat((x-a)/(b-a));return v*v*(3.-2.*v);}
inline double Hash(std::int32_t x,std::int32_t y){
    std::uint32_t h=std::uint32_t(x)*0x9e3779b9u+std::uint32_t(y)*0x85ebca6bu+0x61c88647u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
    return double(h&0xffffffu)/16777215.;
}
inline double Noise(double x,double y,double scale){
    x/=scale;y/=scale;const auto i=std::int32_t(std::floor(x)),j=std::int32_t(std::floor(y));
    const double a=Smooth(0.,1.,x-i),b=Smooth(0.,1.,y-j);
    return std::lerp(std::lerp(Hash(i,j),Hash(i+1,j),a),std::lerp(Hash(i,j+1),Hash(i+1,j+1),a),b);
}
inline double Coverage(double x,double y,double m,double c,double r,double e){
    if(!std::isfinite(x+y+m+c+r+e)||std::abs(x)>10000.||std::abs(y)>10000.)return 0.;
    const double habitat=Smooth(.18,.48,c)*Smooth(.16,.48,m)*(1.-Smooth(.18,.58,r))*(1.-.65*Sat(e));
    const double n=.77*Noise(x,y,2.4)+.23*Noise(x,y,.65);
    const double threshold=1.-.68*habitat;
    return Smooth(threshold-.055,threshold+.055,n)*Smooth(.07,.20,habitat);
}
}
