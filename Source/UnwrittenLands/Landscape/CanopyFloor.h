#pragma once
#include "FloorRelief.h"
#include "../Verdant/Ecoregions/LivingCanopyResponse.h"

namespace Living::CanopyFloor
{
namespace LC=Verdant::Ecoregions::LivingCanopy;
using Bias=FloorRelief::Reading;
inline constexpr std::uint64_t Parents=0x7a44f0a524e30890ull;

struct Study
{
    bool Requested=false,Apply=false;
    unsigned Tried=0,Read=0,Changed=0,Invalid=0;
    double FernShift=0.,ShortShift=0.;

    // Once per accepted Vale colony. The original caller owns every
    // rooted transform, including its existing shorter-height veto.
    Bias At(const LC::Index* Local,const LC::W::World& World,const LC::W::Canopy& Trees,
        double X,double Y,
        const LC::W::Floor& Mat,const Verdant::Ecoregions::Community& C,
        const LC::W::Site& Site,Bias Prior)
    {
        using F=Verdant::Ecoregions::Family;
        if (!Requested || (!Prior.Fronds && !Prior.Short) || Site.ChannelM<13. ||
            Site.CoastM<12. || std::abs(X)>496. || std::abs(Y)>496. ||
            C.Weight(F::Meadow)+C.Weight(F::Clearing)>=.48 ||
            World.Digest!=0x845b1ddbu) return Prior;
        ++Tried;
        if (!Local || !Local->Ready() || Trees.Snapshot()!=Parents || !Trees.Current(World))
        {
            ++Invalid;
            return Prior;
        }
        const auto Stand=Local->FromSite(World,Trees,X,Y,Site,C);
        if (!Stand || Stand->Dated)
        {
            ++Invalid;
            return Prior;
        }
        ++Read;
        const auto Candidate=Compose(*Stand,Mat,Prior);
        if (Candidate.Fronds!=Prior.Fronds || Candidate.Short!=Prior.Short)
        {
            ++Changed;
            FernShift+=Candidate.Fronds-Prior.Fronds;
            ShortShift+=Candidate.Short-Prior.Short;
        }
        return Apply ? Candidate : Prior;
    }

    static Bias Compose(const LC::Stand& Stand,const LC::W::Floor& Mat,Bias Prior)
    {
        // V5 models structural shelter only. Keep the existing V3
        // sources separate from measured radiometry and deposit colours.
        for (double V:{Stand.Density,Stand.Understory,Stand.Opening,Stand.Mature,Stand.Young,
            Stand.Soil,Stand.Evergreen,Mat.Shade,Mat.Moss,Mat.Regrowth,Mat.Needles,Mat.Leaves,Prior.Fronds,Prior.Short})
            if (!(V>=0. && V<=1.)) return Prior;
        if (Stand.Dated) return Prior;
        const double Influence=Coast::Ramp(.10,.54,Stand.Density)*
            (1.-Coast::Ramp(.12,.52,Stand.Opening));
        if (Influence<=0.) return Prior;
        const auto Next=LC::Floor(Stand,Mat,Prior);
        // Leave more breathing room over an established needle bed.
        // Moss favours retaining a broken fringe of already rooted ferns.
        const double Needles=Mat.Needles*(1.-Mat.Leaves)*Stand.Mature*Mat.Shade;
        const double Fringe=Mat.Moss*(1.-Mat.Shade)*Stand.Understory;
        const double Fronds=LC::W::Unit(Next.Fronds*(1.-.22*Needles+.18*Fringe));
        // Recruitment in a sunlit gap can lift blades. A dense, shaded
        // evergreen needle bed should retain at least the old shortening.
        const double Bed=Coast::Ramp(.25,.60,Stand.Evergreen)*Coast::Ramp(.28,.60,Stand.Mature)*
            Coast::Ramp(.35,.68,Stand.Density)*Coast::Ramp(.32,.65,Mat.Shade)*
            Coast::Ramp(.04,.30,Mat.Needles*(1.-Mat.Leaves));
        const double Short=std::max(Prior.Short*Bed,LC::W::Unit(Next.Short*(1.+.20*Needles)));
        return {std::lerp(Prior.Fronds,Fronds,Influence),std::lerp(Prior.Short,Short,Influence),Prior.Bank};
    }
};
}
