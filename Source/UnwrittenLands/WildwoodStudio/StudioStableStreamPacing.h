#pragma once
#include <cmath>
#include <algorithm>
namespace WildwoodStudio::StableStreaming
{
// Same existing native radii; no reduced density, culling or hidden eviction.
inline constexpr int NearFull=4,CanopyFull=14,NearSafe=3,CanopySafe=8;
inline constexpr double MovingCmPerSecond=20.,MotionGraceSeconds=.25;
struct MotionLease
{
    double HoldUntil=0.;
    bool Update(double Now,double SpeedCmps)
    {
        if(!std::isfinite(Now+SpeedCmps)||SpeedCmps<0.)return false;
        if(SpeedCmps>MovingCmPerSecond)HoldUntil=std::max(HoldUntil,Now+MotionGraceSeconds);
        return Now<HoldUntil;
    }
};
// "Resident" is a real registered tile, not a missing/failed planned tile.
template<class Contains> bool Complete(int X,int Y,int Radius,int Bound,const Contains& Has)
{
    for(int Dy=-Radius;Dy<=Radius;++Dy)for(int Dx=-Radius;Dx<=Radius;++Dx){
        const int A=X+Dx,B=Y+Dy;
        if(A< -Bound||A>=Bound||B< -Bound||B>=Bound)continue;
        if(!Has(A,B))return false;
    }
    return true;
}
enum class Work{Ordinary,CriticalNear,CriticalCanopy,DeferOuter};
inline Work Choose(bool Enabled,bool Moving,bool NearReady,bool CanopyReady)
{
    if(!Enabled||!Moving)return Work::Ordinary;
    if(!NearReady)return Work::CriticalNear;
    if(!CanopyReady)return Work::CriticalCanopy;
    return Work::DeferOuter;
}
}
