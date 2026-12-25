#pragma once
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::Ecology
{
// A bounded ecological approximation from actual admitted authored crown
// extents, not an optical leaf area index, real lux or render-time ray query.
inline double GroundUnit(double x){return std::clamp(x,0.,1.);}
inline double GroundCurve(double a,double b,double x){const double t=GroundUnit((x-a)/(b-a));return t*t*(3.-2.*t);}
struct GroundCrownLight
{
    double Transmission=1.;
    void Add(double dx,double dy,double width,double depth,double yaw,double opacity)
    {
        if(!std::isfinite(dx+dy+width+depth+yaw+opacity)||width<=0.||depth<=0.)return;
        const double rx=.5*width,ry=.5*depth,reach=1.35*std::max(rx,ry);
        if(std::abs(dx)>=reach||std::abs(dy)>=reach)return;
        const double co=std::cos(yaw),si=std::sin(yaw);
        const double u=(dx*co+dy*si)/rx,v=(-dx*si+dy*co)/ry;
        const double radial=std::sqrt(u*u+v*v);
        const double shadow=GroundUnit(opacity)*(1.-GroundCurve(.42,1.35,radial));
        Transmission*=1.-shadow;
    }
    double Estimate(double habitatCanopy)const{return GroundUnit(Transmission*(.98-.10*GroundUnit(habitatCanopy)));}
};
struct GroundResponse
{
    double Grass=0.,Fern=0.,Flower=0.,Shrub=0.,Nettle=0.,Moss=0.,OpenLitter=1.;
    double RootedAdmission()const{return Grass+Fern+Flower;}
};
template<class H> GroundResponse GroundCommunity(const H& h,double light,double patch,double local,double baseline=0.)
{
    GroundResponse r;
    if(!h.Valid||h.Wet||h.Channel||h.WaterDepthM>.001||h.Slope>.57||
        !std::isfinite(light+patch+local+h.Moisture+h.Exposure+h.FernPotential+h.RockPotential+h.Slope))return r;
    const double open=GroundCurve(.12,.86,light),shade=1.-open;
    const double soil=(1.-.88*GroundCurve(.35,.86,h.RockPotential))*(1.-.72*GroundCurve(.30,.57,h.Slope));
    const double moisture=.28+.72*GroundCurve(.10,.55,h.Moisture);
    const double meadowMoisture=moisture*(1.-.32*GroundCurve(.86,1.,h.Moisture));
    const double bed=(.26+.74*GroundCurve(.18,.76,patch))*(.72+.28*GroundUnit(local));
    // Absolute admission probabilities, not normalized weights. Increasing
    // overhead opening raises grass directly, without a forced universal
    // undergrowth multiplier. Unused probability is exposed substrate.
    r.Grass=(.025+.765*open)*soil*meadowMoisture*bed;
    r.Fern=(.025+.65*shade)*soil*(.16+.84*GroundCurve(.24,.84,h.Moisture))*(.30+.70*GroundUnit(h.FernPotential))*bed;
    r.Flower=.065*open*soil*meadowMoisture*(.35+.65*GroundUnit(h.Exposure))*bed;
    // Shrubs prefer intermediate light/forest margins, nettles moist shade
    // and dappled light, moss cool sheltered humid niches. These are
    // distinct engineering response curves, not a universal grass rule.
    const double margin=4.*open*shade;
    r.Shrub=(.15+.85*margin)*soil*moisture*(.38+.62*GroundCurve(.18,.76,patch));
    r.Nettle=(.18+.82*GroundCurve(.12,.70,h.Moisture))*(.25+.75*(1.-.58*open))*soil*(.40+.60*GroundUnit(local));
    r.Moss=(.14+.86*shade)*soil*GroundCurve(.48,.90,h.Moisture)*(1.-.55*GroundUnit(h.Exposure));
    // Preserve the existing ecological mass budget on reasonable substrate; reinterpret its composition, not its abundance.
    const double floorAdmission=GroundUnit(baseline)*(1.-.75*GroundCurve(.52,.88,h.RockPotential))*(1.-.70*GroundCurve(.42,.57,h.Slope))*(.80+.20*moisture);
    const double raw=r.RootedAdmission();
    if(raw>0.&&raw<floorAdmission){const double densityScale=floorAdmission/raw;r.Grass*=densityScale;r.Fern*=densityScale;r.Flower*=densityScale;}
    r.OpenLitter=1.-r.RootedAdmission();
    return r;
}
}
