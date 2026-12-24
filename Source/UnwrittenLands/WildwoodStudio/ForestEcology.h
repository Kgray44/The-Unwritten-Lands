#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <initializer_list>
namespace WildwoodStudio::Ecology
{
inline double UnitInterval(double x){return std::clamp(x,0.,1.);}
inline double Curve(double x){x=UnitInterval(x);return x*x*(3.-2.*x);}
struct CanopyContext
{
    double NearestM=std::numeric_limits<double>::infinity(),Closure=0.,Broadleaf=0.;
    // Approximate projected crown influence from actual same planned trunks;
    // not a claim of measured sunlight or optical coverage.
    void Add(double distance,double nativeWidth,bool broadleaf)
    {
        NearestM=std::min(NearestM,distance);
        const double spread=std::max(.5,nativeWidth*.50);
        const double shade=std::exp(-.5*distance*distance/(spread*spread));
        Broadleaf+=broadleaf?shade:0.;Closure+=shade;
    }
    double Light()const{return std::exp(-.95*Closure);}
    double BroadleafShare()const{return Closure>1.e-7?Broadleaf/Closure:.5;}
};
template<class H> double SuccessionWeight(const H& h,const CanopyContext& c)
{
    // Moderate true crown gaps and well-drained soil permit a younger cohort.
    // Dense mature canopy, dry rock, exposed shore and the trunk collar do not.
    const double light=c.Light();
    const double gap=Curve((c.NearestM-1.8)/2.)*Curve((11.-c.NearestM)/5.);
    return UnitInterval(gap*(.25+.75*light)*(.28+.72*h.Moisture)*(1.-.65*h.RockPotential)*(.70+.30*h.Exposure));
}
template<class H> double DeadfallWeight(const H& h,const CanopyContext& c)
{
    const double shelter=1.-c.Light();
    return UnitInterval((.16+.84*shelter)*(.35+.65*h.Moisture)*(.72+.28*h.Slope)*(1.-.72*h.RockPotential));
}
template<class H> double TrunkBedWeight(const H& h,bool broadleaf)
{
    return UnitInterval((.25+.65*h.Moisture+.15*h.FernPotential)*(1.-.43*h.Exposure)*(broadleaf?1.:.88));
}
template<class H> double RiverShelfWeight(const H& h)
{
    const double shore=Curve((h.DrainageDistanceM-1.6)/1.5)*Curve((9.-h.DrainageDistanceM)/4.);
    return UnitInterval(shore*(.22+.70*h.Moisture)*(1.-.40*h.Exposure)*(1.-.5*h.RockPotential));
}
// Planar fit of a real long piece of deadwood/ledge. Its visible boundary
// must stay on dry physical land, not float above a concavity or cross water.
// The center normal describes the same triangle tangent as native placement.
template<class Sampler,class H> bool FitsAxis(const Sampler& sample,const H& center,double x,double y,double yaw,double halfLength,double halfWidth,double tolerance)
{
    if(!(halfLength>0.&&halfWidth>0.&&tolerance>0.&&center.NormalZ>.8))return false;
    const double co=std::cos(yaw),si=std::sin(yaw);
    for(double along:{-1.,-.5,0.,.5,1.})for(double across:{-1.,0.,1.}){
        const double dx=along*halfLength*co-across*halfWidth*si,dy=along*halfLength*si+across*halfWidth*co;
        const H h=sample(x+dx,y+dy);
        if(!h.Valid||h.Wet||h.Channel||h.WaterDepthM>.001||h.DrainageDistanceM<1.6||h.NormalZ<.78)return false;
        const double expected=center.HeightM-(center.NormalX*dx+center.NormalY*dy)/center.NormalZ;
        if(std::abs(h.HeightM-expected)>tolerance)return false;
    }
    return true;
}
}
