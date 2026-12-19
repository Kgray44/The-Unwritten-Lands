#pragma once
#include "GapSaplings.h"
#include "../Arbor/Midstory.h"
#include "../Ecoregions/Community.h"

namespace Verdant::Biosphere::Woodland
{
// Optional fresh mixed variant after all earlier holds and V6 event
// reservations. Use with GapSaplings::Begin(rights,Renewal). No substitute
// mesh on a signed row. Native approval and publication belong to Core.
inline std::optional<GapSaplings::Choice> Renewal(const World& w,const Site& s,const Stem& tree,
    const Floor& floor,unsigned adults,double x,double y,double establish,double choose)
{
    using Coast::Ramp;
    using F=Ecoregions::Family;
    using Choice=GapSaplings::Choice;
    static_assert(Ecoregions::Revision==1);
    // Floor::Shade estimates incoming light, never measured optical closure.
    const auto c=Ecoregions::Sample(w,x,y,s);
    if (!c) return {};
    const auto weight=[&](F f){return double(c->Weight(f));};
    const double open=Unit(weight(F::Meadow)+weight(F::Clearing)+weight(F::Marsh)+weight(F::Alpine)+
                             weight(F::Dune)+weight(F::RockyCoast));
    const double release=Unit(c->Disturbance+.62*weight(F::Storm)+.94*weight(F::Young));
    const double mature=Unit(weight(F::OldGrowth)+.5*weight(F::Hardwood)+.18*c->Age);
    const double shelter=Unit(.54*c->Shelter+.26*Ramp(2.,8.,adults)+.34*(1.-s.Exposure)+.22*floor.Duff);
    const double damp=Unit(.49*c->Moisture+.51*s.Moisture);
    const double wind=Unit(.58*c->Exposure+.42*s.Exposure);
    const auto seed=Coast::Scramble(w.Producer^0x74756c73u);
    const double thicket=w.Field.Noise(x,y,23.,seed);
    const double pocket=w.Field.Noise(x+4.*thicket,y,8.,seed+1);
    // Old stands carry occasional release pockets and broad, open floors.
    // Shared patches bridge parents. Avoid seeding the exposed crest and
    // strand, dark mineral scars and flood-prone ground.
    const double pulse=Ramp(-.47,.16,.66*thicket+.41*pocket+.45*release-.26*mature);
    const double soil=Ramp(.18,.50,s.Soil)*(1.-Ramp(.61,.84,s.Bedrock));
    const double season=Ramp(2.,9.,c->TemperatureC)*(1.-Ramp(.55,.92,wind))*
        (1.-Ramp(.10,.39,c->Salt))*(1.-Ramp(.32,.79,c->Flood));
    const double grove=Unit(.24+.66*c->Density+.46*shelter+.37*c->Shrub+.43*release);
    const double chance=grove*soil*season*(1.-open)*(.06+.94*pulse);
    if (establish>=chance) return Choice{};

    // A cool evergreen seed source biases new fir shoots. The lee below
    // humid mature stands favours hemlock. Birch occupies sunny openings
    // on recently disturbed soil. These cues are spatially correlated.
    const double conifer=Unit(.29*(tree.Form/100==1)+.76*c->Conifer+.14*floor.Needles);
    const double birch=Unit(.22*(tree.Form/100==3)+.71*c->Pioneer+.47*c->Hardwood+.25*release);
    const double light=Unit(.58*floor.Sun+.42*c->Solar);
    const double cool=1.-Ramp(8.,16.,c->TemperatureC);
    const double fir=(.12+conifer+.21*cool)*(.36+.64*light)*(.62+.38*release);
    const double hemlock=(.11+.67*conifer+.62*mature)*(.16+.84*damp)*(.25+.75*shelter)*(1.-.53*wind);
    const double yellow=(.13+birch+.42*c->Wetwood)*(.32+.68*damp)*(.19+.81*light);
    const double pick=Unit(.61*choose+.39*(.5+.5*w.Field.Noise(x,y,16.,seed+2)))*(fir+hemlock+yellow);
    const auto* art=Arbor::Midstory::Find(pick<fir ? 111u : pick<fir+hemlock ? 112u : 311u);
    if (!art || !art->Decorative || art->StemRadiusM>.028 || art->BranchM<=0.) return {};
    return Choice{art->Code,art->MinScale,art->MaxScale,art->RootM,art->RadiusM,
                  art->MaxGrade,art->ReliefM,art->BranchM};
}
}
