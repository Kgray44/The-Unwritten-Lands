#pragma once
#include "GroundCanopyResponse.h"
#include <cstdint>
#include <string_view>

namespace WildwoodStudio::HanamiSpringFloor
{
// Private named Rosewater spring composition only. No renderer tint,
// geometry owner, weather clock or additional population writer.
inline bool Named(std::string_view name)
{
    return name=="rosewater-hollow"||name=="rosewater-first-walk-study"||
        name=="rosewater-hollow-v2"||name=="rosewater-hollow-v3"||name=="rosewater-hollow-v4"||
        name=="rosewater-hollow-v5"||name=="rosewater-hollow-v6"||name=="rosewater-hollow-v7"||name=="rosewater-hollow-v9-natural-landforms";
}
inline double RegionStrength(std::uint32_t id)
{
    switch(id){
    case 0x48410112u:return .95; // flowering benches
    case 0x48410113u:return .82; // stream shelter
    case 0x48410114u:return 1.;  // sunlit meadow
    case 0x48410115u:return .92; // island crown
    case 0x48410116u:return .30; // distant mixed ridge
    case 0x48410117u:return .70; // southern riparian groves / outlet mosaic
    case 0x48410208u:return .95; // eastern flowering groves
    case 0x48410309u:return .88; // northern flowering groves
    default:return 0.;           // dark mixed background remains itself
    }
}
struct PaletteWeights
{
    double Grass=0.,Fern=0.,Flowers=0.,Shrub=0.,Moss=0.,Litter=0.;
};
inline double Mix(double a,double b,double weight){return a+(b-a)*std::clamp(weight,0.,1.);}
inline PaletteWeights Weights(double moisture,double exposure,double light,double rock,double patch,double local)
{
    using Ecology::GroundCurve;using Ecology::GroundUnit;
    if(!std::isfinite(moisture+exposure+light+rock+patch+local))return {};
    const double Open=GroundCurve(.12,.84,light),Shade=1.-Open,Margin=4.*Open*Shade;
    const double Soil=1.-.82*GroundCurve(.38,.85,rock);
    const double Damp=GroundCurve(.20,.78,moisture),MeadowDamp=(.36+.64*Damp)*(1.-.38*GroundCurve(.85,1.,moisture));
    // Coherent flowering pockets, not uniform per-trunk rings or grass with a
    // color override. Low existing woodland flowering stock only; other
    // native flowering shrubs require separate source admission.
    const double FlowerColony=GroundCurve(.38,.75,patch)*(.45+.55*GroundUnit(local));
    return {
        Soil*(.06+.94*Open)*MeadowDamp,
        Soil*(.05+.95*Shade)*(.35+.65*Damp),
        Soil*(.015+.96*Margin+.52*Open)*MeadowDamp*FlowerColony*(.55+.45*GroundUnit(exposure)),
        Soil*(.14+.86*Margin)*(.40+.60*Damp)*(.45+.55*GroundUnit(patch)),
        Soil*(.12+.88*Shade)*GroundCurve(.50,.92,moisture)*(1.-.46*GroundUnit(exposure)),
        Soil*(.22+.78*Shade)*(.60+.40*Damp)
    };
}
template<class Site>
Ecology::GroundResponse Compose(const Site& h,double light,double patch,double local,double strength,
    const Ecology::GroundResponse& base,bool ActualFlowerSource)
{
    using Ecology::GroundCurve;using Ecology::GroundUnit;
    if(strength<=0.||!std::isfinite(strength+light+patch+local)||!h.Valid||h.Wet||h.Channel||h.WaterDepthM>.001||h.Slope>.57)return base;
    const auto P=Weights(h.Moisture,h.Exposure,light,h.RockPotential,patch,local);
    const double soil=(1.-.85*GroundCurve(.42,.85,h.RockPotential))*(1.-.72*GroundCurve(.30,.57,h.Slope));
    // One bounded existing ground-mass opportunity. Grow coherent occupancy
    // only on fitted soil; the existing per-tile budget and collision/seat
    // ranking remain authority. Retain unplanted litter patches.
    const double old=GroundUnit(base.RootedAdmission());
    const double rich=soil*(.58+.42*GroundCurve(.15,.75,h.Moisture))*(.52+.48*GroundCurve(.1,.85,patch));
    const double total=Mix(old,std::max(old,std::min(.94,old+.24*rich)),strength);
    const double grass=P.Grass*.95,fern=P.Fern*.92,flower=ActualFlowerSource?std::min(.42,P.Flowers*.55):0.;
    const double sum=grass+fern+flower;if(sum<=0.)return base;
    Ecology::GroundResponse out=base;
    out.Grass=Mix(base.Grass,total*grass/sum,strength);
    out.Fern=Mix(base.Fern,total*fern/sum,strength);
    out.Flower=Mix(base.Flower,total*flower/sum,strength);
    const double actual=out.RootedAdmission();
    if(actual>.98){const double f=.98/actual;out.Grass*=f;out.Fern*=f;out.Flower*=f;}
    out.Shrub=Mix(base.Shrub,P.Shrub,strength);out.Moss=Mix(base.Moss,P.Moss,strength);
    out.OpenLitter=1.-out.RootedAdmission();
    return out;
}
}
