#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Atmosphere {
// The water owner supplies the bed, free surface and body membership.
// No inference of current or wetness from elevation alone.
struct LakeColumn {
    bool Known{},Wet{},Connected{};
    double BedM{},StageM{},DepthM{};
    double AirBoundaryM() const {return Wet?StageM:BedM;}
};
inline LakeColumn CheckedColumn(double bed,double stage,double depth,bool wet,bool member){
    if(!std::isfinite(bed)||!std::isfinite(stage)||!std::isfinite(depth)||
       std::abs(bed)>10000.||std::abs(stage)>10000.||depth<0.||depth>10000.||
       std::abs(std::max(0.,stage-bed)-depth)>1.e-6||wet!=(depth>.025))return {};
    return {true,wet,wet&&member,bed,stage,depth};
}
inline bool ValidColumn(const LakeColumn& c){
    return c.Known && (!c.Connected||c.Wet) &&
        CheckedColumn(c.BedM,c.StageM,c.DepthM,c.Wet,c.Connected).Known;
}
template<class Surface>
LakeColumn LakeContact(const Surface& p,std::uint64_t basin,double stageM){
    if(!p.Valid||!std::isfinite(stageM)||std::abs(stageM)>10000.||(p.Pond&&p.Channel))return {};
    const bool member=p.Pond&&!p.Channel&&p.MeshWaterSourceBasin==basin&&p.WaterSurfaceM==stageM;
    return CheckedColumn(p.HeightM,p.WaterSurfaceM,p.WaterDepthM,p.Wet,member);
}

// The emitted triangle controls wetness, depth and air height. Require
// independent basin agreement for a wave or fetch observation.
template<class Plane>
LakeColumn SeatedLake(const LakeColumn& source,const Plane& p){
    if(!ValidColumn(source)||!p.Valid)return {};
    const bool member=source.Connected&&!p.Channel&&std::abs(p.WaterM-source.StageM)<=.015;
    return CheckedColumn(p.HeightM,p.WaterM,p.DepthM,p.Wet,member);
}

// StudioGround reports local bed cm, world surface cm and depth cm.
// Its IsCreek bit covers all inland water. It cannot establish a lake ID.
template<class Contact>
LakeColumn StudioBoundary(double bedCm,double originZCm,const Contact& water){
    if(!std::isfinite(originZCm))return {};
    if(!water.Valid)return CheckedColumn(.01*bedCm,.01*bedCm,0.,false,false);
    if(!water.IsCreek||water.HasSwell)return {};
    return CheckedColumn(.01*bedCm,.01*(water.SurfaceZ-originZCm),.01*water.MeanDepth,true,false);
}

// Keep the wave owner's spatial stepping and cutoff. Missing support is
// distinct from a known bank and invalidates the entire fetch observation.
template<class Read,class Fetch>
double LakeFetch(const LakeColumn& c,double x,double y,double u,double v,const Read& read,const Fetch& fetch){
    if(!ValidColumn(c)||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(u)||!std::isfinite(v))return -1.;
    if(!c.Connected)return 0.;
    bool known=true,observed=false;
    const double length=fetch(x,y,u,v,c.StageM,[&](double px,double py){
        if(!std::isfinite(px)||!std::isfinite(py)){known=false;return LakeColumn{};}
        const auto h=read(px,py);
        observed=true;
        known=known&&ValidColumn(h);
        return ValidColumn(h)?h:LakeColumn{};
    });
    return known&&length>=0.&&length<=24.&&(observed||length==0.)?length:-1.;
}
}
