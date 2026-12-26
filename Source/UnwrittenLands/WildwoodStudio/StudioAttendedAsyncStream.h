#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
namespace WildwoodStudio::AttendedAsyncStream
{
struct Key { int X=0,Y=0; bool operator==(const Key&) const=default; };
inline constexpr int NearJobs=2,CanopyJobs=1,ColdCanopyJobs=2,NearCache=36,CanopyCache=64;
constexpr int CanopyJobLimit(bool Cold){return Cold?ColdCanopyJobs:CanopyJobs;}
constexpr bool ColdHandoff(bool FullNear,bool FullCanopy,int PendingNear,int PendingCanopy,int CachedNear,int CachedCanopy){
 return FullNear&&FullCanopy&&PendingNear==0&&PendingCanopy==0&&CachedNear==0&&CachedCanopy==0;}
inline constexpr int NearFull=4,CanopyFull=14,NearSafe=3,CanopySafe=8;
inline int Distance(Key A,Key B){return std::max(std::abs(A.X-B.X),std::abs(A.Y-B.Y));}
inline bool InWorld(Key K,int Bound){return K.X>=-Bound&&K.X<Bound&&K.Y>=-Bound&&K.Y<Bound;}
inline Key Predict(Key Focus,double XM,double YM,double VX,double VY,int Bound)
{
    // Two seconds of *actual* local velocity, at most one tile of lookahead.
    // Not a movement command; the existing physical author owns player motion.
    if(!std::isfinite(XM+YM+VX+VY)||Bound<=0)return Focus;
    const auto Axis=[&](int F,double M,double V){
        const double Forecast=std::floor((M+2.*V)/16.);
        return std::clamp(F+(Forecast>F?1:Forecast<F?-1:0),-Bound,Bound-1);
    };
    return {Axis(Focus.X,XM,VX),Axis(Focus.Y,YM,VY)};
}
inline bool Wanted(Key K,Key Focus,Key Ahead,int Radius,int Bound)
{return InWorld(K,Bound)&&(Distance(K,Focus)<=Radius||Distance(K,Ahead)<=Radius);}
template<class Eligible> std::optional<Key> Pick(Key Focus,int Radius,int Bound,const Eligible& IsEligible)
{
    for(int R=0;R<=Radius;++R)for(int Y=-R;Y<=R;++Y)for(int X=-R;X<=R;++X){
        if(std::max(std::abs(X),std::abs(Y))!=R)continue;
        const Key K{Focus.X+X,Focus.Y+Y};
        if(InWorld(K,Bound)&&IsEligible(K))return K;
    }
    return {};
}
// Live coverage before speculative next-ring work; deterministic nearest key.
template<class Eligible> std::optional<Key> Next(Key Focus,Key Ahead,int Radius,int Bound,const Eligible& IsEligible)
{
    if(auto K=Pick(Focus,Radius,Bound,IsEligible))return K;
    if(!(Ahead==Focus))return Pick(Ahead,Radius,Bound,IsEligible);
    return {};
}
}
