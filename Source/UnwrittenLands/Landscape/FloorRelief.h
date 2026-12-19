#pragma once
#include "../Verdant/Biosphere/Vale.h"
#include "../Verdant/Ecoregions/Community.h"

namespace Living::FloorRelief
{
// A presentation bias for one existing Vale colony. No new plant, grant,
// stem class or clearance radius. An empty reading is the original stand.
struct Reading
{
    double Fronds=0.,Short=0.,Bank=0.;
};
constexpr bool Eligible(unsigned Code)
{
    return (Code>=501 && Code<=506) || Code==509 || Code==511 || Code==512 ||
           Code==515 || Code==516;
}

inline Reading Read(const Verdant::Ecoregions::Community& C,double OpticalShade,
                    double Duff,double Moss)
{
    using F=Verdant::Ecoregions::Family;
    using Coast::Ramp;
    for (double V:{OpticalShade,Duff,Moss})
        if (!(V>=0. && V<=1.)) return {};
    // Open ground is a positive choice. Preserve the long view across it
    // even at a woodland edge where a nearby crown shades an isolated clump.
    const double Open=C.Weight(F::Meadow)+C.Weight(F::Clearing);
    const double Coastline=C.Weight(F::RockyCoast)+C.Weight(F::Dune);
    const double Room=(1.-Ramp(.06,.48,Open))*(1.-Ramp(.04,.52,Coastline));
    if (!(Room>0.)) return {};
    const double Timber=C.Weight(F::OldGrowth)+C.Weight(F::Mixed)+C.Weight(F::Young)+
                        C.Weight(F::Mossy)+C.Weight(F::Hardwood)+C.Weight(F::CoastalWood);
    const double Creek=C.Weight(F::Marsh)+C.Weight(F::Riparian);
    const double Ridge=C.Weight(F::Mountain)+C.Weight(F::Subalpine)+C.Weight(F::Alpine);
    // Optical shadow and deposited litter describe the accepted trees.
    // Neither is projected crown coverage or evidence of water contact.
    const double Wood=Room*Ramp(.10,.67,Timber+.48*Creek)*
        Ramp(.035,.52,.63*OpticalShade+.55*Duff+.26*Moss);
    const double Shelter=Ramp(.15,.64,C.Shelter+.20*Moss);
    const double Bank=Room*Ramp(.15,.75,Creek)*Ramp(.26,.70,C.Moisture);
    const double Fell=Room*Ramp(.18,.78,Ridge)*Ramp(.22,.75,C.Exposure);
    return {std::max(Wood*(.55+.45*Shelter),.76*Bank),
            std::max(Wood,Fell),Bank};
}

// Remain inside the author's joint scale and grade envelope. The caller
// checks any shorter root against the same eight support samples. Taller
// roots only add burial. Neither the seat nor its horizontal claims move.
template<class Fits>
inline double Height(const Reading& R,unsigned Code,double Size,double Tall,double Shade,
                     const Fits& Supported)
{
    if (!Eligible(Code) || !(Size>=.54 && Size<=1.4384 && Tall>=.84*Size &&
        Tall<=1.19*Size && Shade>=0. && Shade<=1.)) return Tall;
    double Bias;
    if (Code<=504) Bias=R.Fronds*(.55+.45*Coast::Ramp(.04,.48,Shade));
    else if (Code==515 || Code==516) Bias=.78*R.Bank;
    else Bias=-R.Short;
    if (!(Bias>=-1. && Bias<=1.) || Bias==0.) return Tall;
    // Keep a little of the original variation even in a sheltered hollow.
    const double Target=(Bias>0. ? 1.19 : .84)*Size;
    const double Next=Tall+.91*std::abs(Bias)*(Target-Tall);
    if (!(Next>=.84*Size && Next<=1.19*Size)) return Tall;
    if (Next<Tall && !Supported(.056*Next)) return Tall;
    return Next;
}
}
