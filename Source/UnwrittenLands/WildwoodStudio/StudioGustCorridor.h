#pragma once
// Isolated diagnostic geometry only; the callback must read actual water owner.
// No water/terrain writes and no weather-dependent selection.
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace WildwoodStudio::GustCorridor
{
struct Point {double X=0.,Y=0.;};
inline constexpr double UnitX=.9486832980505137996,UnitY=.3162277660168379332;
inline constexpr unsigned CandidateCount=169,PatchSamples=3*13*13,StripSamples=65*13,FullSamples=PatchSamples+StripSamples;
inline Point Start(unsigned Index)
{
    unsigned N=0;
    for(int Ring=0;Ring<=6;++Ring)
        for(int X=-Ring;X<=Ring;++X)for(int Y=-Ring;Y<=Ring;++Y)
            if(std::abs(X)==Ring||std::abs(Y)==Ring)
            {
                if(N++==Index)return {16.+2.*X,8.+2.*Y};
            }
    return {std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::quiet_NaN()};
}
inline Point Station(Point P,unsigned I){return {P.X+8.*I*UnitX,P.Y+8.*I*UnitY};}
// Sample every quarter metre in each unchanged axis-aligned 3m station
// square and a continuous 3m-wide *sampled* strip from first to last.
// No claim about unsampled sub-cell holes; rendered common-mask gate remains.
struct Fit {bool Wet=false;unsigned Probes=0;double MinDepthCm=std::numeric_limits<double>::infinity();Point Rejected{};};
template<class Depth>
inline Fit Check(Point P,Depth&& ActualDepthCm)
{
    Fit R;
    if(!std::isfinite(P.X)||!std::isfinite(P.Y))return R;
    auto Probe=[&](Point Q){
        ++R.Probes;const double D=ActualDepthCm(Q);
        if(!std::isfinite(D)||D<=2.5){R.Rejected=Q;return false;}
        R.MinDepthCm=std::fmin(R.MinDepthCm,D);return true;
    };
    for(unsigned I=0;I<3;++I){
        const auto S=Station(P,I);
        for(int X=-6;X<=6;++X)for(int Y=-6;Y<=6;++Y)
            if(!Probe({S.X+.25*X,S.Y+.25*Y}))return R;
    }
    for(unsigned I=0;I<=64;++I)for(int J=-6;J<=6;++J){
        const double Along=.25*I,Cross=.25*J;
        if(!Probe({P.X+Along*UnitX-Cross*UnitY,P.Y+Along*UnitY+Cross*UnitX}))return R;
    }
    R.Wet=R.Probes==FullSamples;return R;
}
}
