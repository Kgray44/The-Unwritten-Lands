#pragma once
#include <algorithm>
#include <cmath>
namespace Aether {
// Dry-bank geometry only. No material grant, reservation or durable right.
struct Footing {bool known=false,wet=false;double floorCm=0;};
enum class BerthFit { Unknown,Water,Grade,Blocked,Clear };
template<class Sample,class Occupied>
BerthFit surveyBerth(Sample sample,Occupied occupied){
    double high=-1.e9,low=1.e9;
    for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j){
        const auto p=sample(i*120,j*120);
        if(!p.known||!std::isfinite(p.floorCm)||std::abs(p.floorCm)>1.e9)return BerthFit::Unknown;
        if(p.wet)return BerthFit::Water;
        high=std::max(high,p.floorCm);low=std::min(low,p.floorCm);
    }
    if(high-low>23.)return BerthFit::Grade;
    return occupied(high+7.,240.,164.)?BerthFit::Blocked:BerthFit::Clear;
}
}
