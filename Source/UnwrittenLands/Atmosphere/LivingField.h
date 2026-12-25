#pragma once
// Shared, renderer-independent local air query. SI metres, seconds, m/s, Pa.
// World weather supplies mean and gust once; terrain reader supplies accepted
// coarse physical elevations. No new clock, persistent weather writer or RNG.
#include "../Kestrel/LivingAir.h"
#include <array>
#include <optional>
#include <limits>
namespace Atmosphere {
using Kestrel::Vec;
struct Identity {std::uint64_t World{},TerrainRevision{},WeatherRevision{},CanopyRevision{};};
struct Query {
    Identity Id{};std::uint64_t Seed{};double Seconds{};
    Vec Horizontal{},Prevailing{},Position{};
    double Heat{},Gust{},CanopyShade{},CanopyHeightM{};
    double TemperatureC{},PressurePa{},RelativeHumidity{};
    bool CanopyKnown=false,TemperatureKnown=false,PressureKnown=false,HumidityKnown=false;
    // Ordinary weather preserves its historical 12% gust fraction. Explicit
    // owner-supplied diagnostic weather may prescribe a different bounded value.
    double GustFractionMax=.12;
};
struct Result {
    bool Valid=false,TerrainAvailable=false,CanopyAvailable=false,ThermalAvailable=false,DensityMeasured=false;
    bool TemperatureAvailable=false,PressureAvailable=false,HumidityAvailable=false;
    double TemperatureC=0,PressurePa=0,RelativeHumidity=0;
    Identity Id{};std::uint32_t ModelVersion=2;double Seconds{};Vec Position{},ReferenceWind{},Wind{};
    double Exposure=1,TerrainExposure=1,CanopyExposure=1,ChannelFactor=1,GustEnvelope=0,GustMs=0,RidgeMs=0,ThermalMs=0,WakeMs=0,TurbulenceMs=0,Density=1.2;
    double GroundM=0,GradientX=0,GradientY=0;
    std::uint64_t PrimaryThermalId=0;Vec PrimaryThermalCenterM{};double PrimaryThermalRadiusM=0,PrimaryThermalAgeS=0,PrimaryThermalContributionMs=0;
};
inline bool Between(double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;}
inline std::uint64_t Mix(std::uint64_t v){v+=0x9e3779b97f4a7c15ull;v=(v^(v>>30))*0xbf58476d1ce4e5b9ull;v=(v^(v>>27))*0x94d049bb133111ebull;return v^(v>>31);}
inline double Unit(std::uint64_t v){return double(Mix(v)>>11)*0x1p-53;}
struct Gradient {bool Valid=false;double Ground{},X{},Y{};};
template<class Height> Gradient GroundGradient(Vec p,const Height& h){
    constexpr double r=24.; // coarse physical terrain, not a triangle normal
    const auto c=h(p.x,p.y),l=h(p.x-r,p.y),rgt=h(p.x+r,p.y),d=h(p.x,p.y-r),u=h(p.x,p.y+r);
    const auto valid=[](const auto& x){return x&&Between(*x,-10000,10000);};
    if(!valid(c)||!valid(l)||!valid(rgt)||!valid(d)||!valid(u))return {};
    return {true,*c,std::clamp((*rgt-*l)/(2*r),-1.25,1.25),std::clamp((*u-*d)/(2*r),-1.25,1.25)};
}
inline double HeatFactor(double elevationDeg,double cloudFraction,double wetness,double rain,double shade){
    if(!Between(elevationDeg,-90,90)||!Between(cloudFraction,0,1)||!Between(wetness,0,1)||!Between(rain,0,1)||!Between(shade,0,1))return 0;
    const double sun=Kestrel::Smooth01(std::max(0.,std::sin(elevationDeg*Kestrel::Pi/180.))/.65);
    return sun*(1-.85*cloudFraction)*(1-.75*wetness)*(1-rain)*(1-.8*shade);
}
// Direct incidence on a broad terrain facet. A modest diffuse fraction
// remains even on a shaded aspect, while regional night/cloud suppression
// is handled separately. Sunward must be a unit vector toward the sun.
inline double SourceInsolation(Vec sunward,double gradientX,double gradientY){
    if(!sunward.Finite(1.001)||!Between(gradientX,-1.25,1.25)||!Between(gradientY,-1.25,1.25))return 1.;
    const double n=std::sqrt(1.+gradientX*gradientX+gradientY*gradientY);
    const double direct=std::clamp((-gradientX*sunward.x-gradientY*sunward.y+sunward.z)/n,0.,1.);
    return .25+.75*direct;
}
struct ThermalSet {std::array<Kestrel::Thermal,16> Values{};std::size_t Count=0;};
// Each cell owns one staggered generation and an inactive interval. Bounds
// cover all possible moving cores, so crossing cell boundaries cannot pop lift.
// Prevailing wind is the stable authored direction, not instantaneous gust.
template<class Height,class SourceHeat> ThermalSet ThermalSources(const Query& q,const Height& h,const SourceHeat& localHeat){
    ThermalSet out;
    if(q.Heat<=0)return out;
    constexpr double cell=112.,period=240.;
    const auto ix=std::int64_t(std::floor(q.Position.x/cell)),iy=std::int64_t(std::floor(q.Position.y/cell));
    for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
        const auto x=ix+dx,y=iy+dy;
        const auto id=Mix(q.Seed^Mix(std::uint64_t(x))^Mix(std::uint64_t(y)+0xa0761d6478bd642full));
        const double offset=Unit(id+1)*period;
        const double t=q.Seconds+offset,cycle=std::floor(t/period),start=cycle*period-offset;
        if(start<0)continue; // don't fabricate past weather before time zero
        const auto gen=Mix(id^Mix(std::uint64_t(cycle)));
        if(Unit(gen+2)>.38)continue;
        const double life=100+60*Unit(gen+3),age=q.Seconds-start;
        if(age<=0||age>=life)continue;
        const double radius=24+10*Unit(gen+4);
        const double ox=(double(x)+.2+.6*Unit(gen+5))*cell,oy=(double(y)+.2+.6*Unit(gen+6))*cell;
        Vec drift=q.Prevailing*.035;const double speed=std::hypot(drift.x,drift.y);
        if(speed>.18)drift=drift*(.18/speed);
        const double distance=std::hypot(q.Position.x-ox-drift.x*age,q.Position.y-oy-drift.y*age);
        if(distance>=3*radius)continue;
        const auto z=h(ox,oy);if(!z||!Between(*z,1,10000))continue;
        const double factor=localHeat(ox,oy);
        if(!Between(factor,0.,1.)||factor==0.)continue;
        if(out.Count>=out.Values.size())return out;
        out.Values[out.Count++]={gen?gen:1,{ox,oy,*z},drift,start,life,radius,85+75*Unit(gen+7),(2.1+2.2*Unit(gen+8))*factor};
    }
    return out;
}
template<class Height,class SourceHeat> Result Sample(const Query& q,const Height& h,const SourceHeat& localHeat){
    Result r;r.Id=q.Id;r.Seconds=q.Seconds;r.Position=q.Position;r.ReferenceWind=q.Horizontal;r.GustEnvelope=q.Gust;
    if(!q.Id.World||!q.Id.TerrainRevision||!q.Id.WeatherRevision||!Between(q.Seconds,0,1e9)||
       !q.Position.Finite(1e6)||!q.Horizontal.Finite(40)||q.Horizontal.z!=0||!q.Prevailing.Finite(40)||q.Prevailing.z!=0||
       !Between(q.Heat,0,1)||!Between(q.Gust,0,1)||!Between(q.GustFractionMax,0.,1.)||
       (q.CanopyKnown&&(!Between(q.CanopyShade,0,1)||!Between(q.CanopyHeightM,1,100))))return r;
    const auto g=GroundGradient(q.Position,h);r.Valid=true;r.TerrainAvailable=g.Valid;r.GroundM=g.Ground;r.GradientX=g.X;r.GradientY=g.Y;
    r.CanopyAvailable=q.CanopyKnown&&g.Valid;
    const double height=g.Valid?std::max(0.,q.Position.z-g.Ground):0.;
    if(r.CanopyAvailable)r.CanopyExposure=1-.82*q.CanopyShade*(1-Kestrel::Smooth01(height/(q.CanopyHeightM*1.25)));
    const double referenceSpeed=q.Horizontal.Length();
    // Physical directional shelter from broad upwind terrain, not cosmetic
    // occlusion. Ridge sink later uses this reduced velocity once.
    if(g.Valid&&referenceSpeed>.05){
        const auto upwind=q.Position-q.Horizontal*(32./referenceSpeed);
        const auto obstruction=h(upwind.x,upwind.y);
        if(obstruction&&Between(*obstruction,-10000,10000))r.TerrainExposure=1-.55*Kestrel::Smooth01(std::max(0.,*obstruction-g.Ground)/18.)*std::exp(-height/38.);
        // A small quasi-steady channel heuristic, not CFD: only two broad
        // opposing shoulders with a more open flow axis can accelerate flow.
        // Single slopes, missing terrain and calm do not manufacture wind.
        const Vec across{-q.Horizontal.y/referenceSpeed,q.Horizontal.x/referenceSpeed,0.};
        const auto left=h(q.Position.x+32.*across.x,q.Position.y+32.*across.y),right=h(q.Position.x-32.*across.x,q.Position.y-32.*across.y);
        const auto downwind=h(q.Position.x+32.*q.Horizontal.x/referenceSpeed,q.Position.y+32.*q.Horizontal.y/referenceSpeed);
        const auto known=[](const auto& v){return v&&Between(*v,-10000,10000);};
        if(known(left)&&known(right)&&known(obstruction)&&known(downwind)){
            const double confinement=std::min(*left,*right)-std::max({g.Ground,*obstruction,*downwind});
            r.ChannelFactor=1.+.10*Kestrel::Smooth01(std::max(0.,confinement)/25.)*std::exp(-height/20.);
        }
    }
    r.Exposure=r.CanopyExposure*r.TerrainExposure;
    r.TemperatureAvailable=q.TemperatureKnown&&Between(q.TemperatureC,-80,60);
    r.PressureAvailable=q.PressureKnown&&Between(q.PressurePa,30000,120000);
    r.HumidityAvailable=q.HumidityKnown&&Between(q.RelativeHumidity,0,1);
    if(r.TemperatureAvailable)r.TemperatureC=q.TemperatureC;
    if(r.PressureAvailable)r.PressurePa=q.PressurePa;
    if(r.HumidityAvailable)r.RelativeHumidity=q.RelativeHumidity;
    const double speed=q.Horizontal.Length();r.GustMs=speed*q.GustFractionMax*q.Gust*r.Exposure*r.ChannelFactor;
    const Vec admitted=q.Horizontal*((1.+q.GustFractionMax*q.Gust)*r.ChannelFactor);
    r.Wind=admitted*r.Exposure; // fallback if terrain unavailable, valid zero vertical
    if(g.Valid){
        const auto sources=ThermalSources(q,h,localHeat);r.ThermalAvailable=true;
        Kestrel::AirFacts facts{q.Id.World,q.Id.WeatherRevision,q.Seconds,admitted,r.Exposure,g.X,g.Y,g.Ground,q.Heat};
        const auto air=Kestrel::SampleAir(facts,q.Position,true,{sources.Values.data(),sources.Count});
        if(!air.Valid){r.Valid=false;return r;}
        r.Wind=air.Wind;r.RidgeMs=air.RidgeMs;r.ThermalMs=air.ThermalMs;
        r.PrimaryThermalId=air.PrimaryThermalId;r.PrimaryThermalCenterM=air.PrimaryCenterM;r.PrimaryThermalRadiusM=air.PrimaryRadiusM;r.PrimaryThermalAgeS=air.PrimaryAgeS;r.PrimaryThermalContributionMs=air.PrimaryContributionMs;
        // Continuous bounded lee/edge disturbance: no independent per-frame
        // random draw, no wind at calm, no artificial acceleration of aircraft.
        const double lee=std::max(0.,-r.RidgeMs);
        const double canopy=r.CanopyAvailable?q.CanopyShade*std::exp(-std::abs(height-q.CanopyHeightM)/12.):0.;
        r.TurbulenceMs=std::min(.65,.10*lee+.065*speed*canopy)*std::min(1.,speed/2.);
        const double phase=.035*q.Position.x+.043*q.Position.y+.08*q.Position.z-.71*q.Seconds;
        r.WakeMs=r.TurbulenceMs*(.65*std::sin(phase)+.35*std::sin(.61*phase+.3));
        r.Wind.z=std::clamp(r.Wind.z+r.WakeMs,-8.,10.);
    }
    // Only report measurement-derived density when temperature and pressure
    // really exist; a humidity gap uses an explicit dry-air approximation.
    if(q.TemperatureKnown&&q.PressureKnown&&Between(q.TemperatureC,-80,60)&&Between(q.PressurePa,30000,120000)){
        double vapor=0;
        if(q.HumidityKnown&&Between(q.RelativeHumidity,0,1))vapor=q.RelativeHumidity*610.94*std::exp(17.625*q.TemperatureC/(q.TemperatureC+243.04));
        const double kelvin=q.TemperatureC+273.15;
        const double density=(q.PressurePa-vapor)/(287.05*kelvin)+vapor/(461.5*kelvin);
        if(Between(density,.3,1.6)){r.Density=density;r.DensityMeasured=true;}
    }
    return r;
}
// Uniform terrain fixtures and older callers retain a neutral source factor.
template<class Height> Result Sample(const Query& q,const Height& h){return Sample(q,h,[](double,double){return 1.;});}
}