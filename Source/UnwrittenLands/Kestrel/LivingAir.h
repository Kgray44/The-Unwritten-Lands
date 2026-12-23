#pragma once
#include "Aero.h"
#include <span>
#include <limits>
namespace Kestrel
{
// Existing world/environment supplies these observations for the same
// timestamp and location. No renderer detail, new weather clock or terrain.
struct AirFacts
{
    std::uint64_t World=0,Revision=0;
    double Seconds=0;
    Vec Horizontal{};
    double Exposure=0,GradientX=0,GradientY=0,GroundM=0,Heating=0;
};
struct Thermal
{
    std::uint64_t Id=0;Vec OriginM{},DriftMs{};
    double Start=0,LifetimeS=0,RadiusM=0,HeightM=0,PeakMs=0;
};
struct AirResult{bool Valid=false;Vec Wind{};double RidgeMs=0,ThermalMs=0;std::uint64_t PrimaryThermalId=0;Vec PrimaryCenterM{};double PrimaryRadiusM=0,PrimaryAgeS=0,PrimaryContributionMs=0;};
inline AirResult SampleAir(const AirFacts& A,Vec P,bool Current,std::span<const Thermal> Thermals)
{
    const auto In=[](double V,double L,double H){return std::isfinite(V)&&V>=L&&V<=H;};
    if(!Current||!A.World||!A.Revision||!P.Finite(1e6)||!A.Horizontal.Finite(50)||A.Horizontal.z!=0||
        !In(A.Seconds,0,1e9)||!In(A.Exposure,0,1)||!In(A.GradientX,-2,2)||!In(A.GradientY,-2,2)||
        !In(A.GroundM,-10000,10000)||!In(A.Heating,0,1)||Thermals.size()>16)return {};
    AirResult R;R.Valid=true;R.Wind=A.Horizontal*A.Exposure;
    const auto H=std::max(0.,P.z-A.GroundM);
    R.RidgeMs=std::clamp(R.Wind.x*A.GradientX+R.Wind.y*A.GradientY,-4.,4.)*std::exp(-H/100.);
    for(std::size_t I=0;I<Thermals.size();++I){
        const auto& T=Thermals[I];
        if(!T.Id||!T.OriginM.Finite(1e6)||!T.DriftMs.Finite(30)||T.DriftMs.z!=0||!In(T.Start,0,1e9)||
            !In(T.LifetimeS,10,3600)||!In(T.RadiusM,5,300)||!In(T.HeightM,20,1500)||!In(T.PeakMs,0,10))return {};
        for(std::size_t J=0;J<I;++J)if(Thermals[J].Id==T.Id)return {};
        const auto Age=A.Seconds-T.Start;
        if(Age<=0||Age>=T.LifetimeS)continue;
        const auto Center=T.OriginM+T.DriftMs*Age;
        const auto Z=(P.z-Center.z)/T.HeightM,Dist=std::hypot(P.x-Center.x,P.y-Center.y)/T.RadiusM;
        if(Z<=0||Z>=1||Dist>=3)continue;
        const auto Life=std::sin(Pi*Age/T.LifetimeS),Vertical=std::sin(Pi*Z);
        const auto Core=std::exp(-Dist*Dist);
        const auto Ring=.15*std::exp(-std::pow((Dist-1.7)/.55,2));
        const auto Edge=1-Smooth01((Dist-2.5)/.5);
        const double contribution=T.PeakMs*A.Heating*Life*Vertical*Edge*(Core-Ring);
        R.ThermalMs+=contribution;
        if(contribution>R.PrimaryContributionMs){R.PrimaryThermalId=T.Id;R.PrimaryCenterM=Center;R.PrimaryRadiusM=T.RadiusM;R.PrimaryAgeS=Age;R.PrimaryContributionMs=contribution;}
    }
    R.ThermalMs=std::clamp(R.ThermalMs,-4.,8.);
    R.Wind.z=std::clamp(R.RidgeMs+R.ThermalMs,-8.,10.);return R;
}
struct Readiness{bool Valid=false;double ForwardM=0,OmnidirectionalM=0,TimeToGroundS=0,VerticalM=0;};
// Lower-bound physical request only, Living Lens retains admission and
// streaming budget. Not a terrain clearance result.
inline Readiness Coverage(Vec V,double Span,double LatencyS,double Margin,double HeightM,double GroundClearanceM)
{
    const auto In=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
    if(!V.Finite(200)||!In(Span,2,20)||!In(LatencyS,.01,10)||!In(Margin,0,100)||!In(HeightM,0,2000)||!In(GroundClearanceM,0,100))return {};
    const auto Speed=std::hypot(V.x,V.y);
    const auto Descent=std::max(0.,-V.z);
    return {true,Speed*LatencyS+Span+Margin,std::max(Span+Margin,Speed*LatencyS+Span),
        Descent>0?HeightM/Descent:std::numeric_limits<double>::infinity(),Descent*LatencyS+.5*Gravity*LatencyS*LatencyS+GroundClearanceM};
}
}
