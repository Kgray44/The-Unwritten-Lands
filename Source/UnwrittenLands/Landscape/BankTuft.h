#pragma once
#include "../Verdant/WoodlandGrass.h"

namespace Living::BankTuft
{
namespace W=Verdant::Biosphere::Woodland;
inline constexpr double RadiusLimit=1.65, Reach=19.;

// Gap in m from the actual matching Meadow bank capsule, measured on the
// restrictive plane. The projection understates the distance, even on bends.
// IndexBank >= local half width - .78. Reserve the greater of
//   .78 + .083 edge + 3.69 blend + sqrt(2)*.25 triangle,
//   .78 + hypot(4.20,.86) + .001 snap + 1.40 moving crown + .075 separation.
// The latter covers every A36 row and each later RiparianStand station,
// including the outboard slot before either has finished publishing.
inline constexpr double Keep=6.56;
inline bool Supported(unsigned digest)
{
    return digest==0x845b1ddbu || digest==0x996ef6ceu || digest==0xcdc194a5u;
}

inline bool Lane(double x,double y,double r)
{
    return std::hypot(x,y)<7.+r || (x>=-r && x<=68.+r && std::abs(y)<=3.55+r) ||
        (x>=43.-r && x<=61.+r && y>=-r && y<=7.+r) ||
        std::hypot(x+5.84,y+16.98)<=4.5+r;
}

// Each frozen parent came from its original signed 3.08 m cell. Query
// the three relevant ID intervals, never an unsorted instance index.
// Meadow runs before the mixed woodland Rights job can be retained.
inline bool RootFree(const W::Canopy& trees,const W::World& world,double x,double y,double r)
{
    if (!(r>0. && r<=RadiusLimit && std::abs(x)<500. && std::abs(y)<500.) ||
        !trees.Current(world) || !trees.Count()) return false;
    using Verdant::Wildwood::Limit;
    constexpr double cell=3.08;
    static_assert([]{
        for (const auto& a:W::TreeArt::Forms)
            if (a.Intent!=W::TreeArt::Collision::RequiresAuthority &&
                std::max(1.15,a.RootM)*a.MaxScale+RadiusLimit+.024>=3.08) return false;
        return true;
    }());
    const int u=int(std::floor(x/cell)),v=int(std::floor(y/cell));
    const int first=std::max(-Limit,u-1),last=std::min(Limit-1,u+1);
    if (first>last) return true;
    for (int j=std::max(-Limit,v-1);j<=std::min(Limit-1,v+1);++j)
    {
        const auto row=(std::uint64_t(world.Field.Seed)<<32)|(std::uint64_t(j+Limit+1)<<16);
        const auto begin=row+unsigned(first+Limit+1),end=row+unsigned(last+Limit+1);
        std::size_t lo=0,hi=trees.Count();
        while (lo<hi)
        {
            const auto mid=lo+(hi-lo)/2;
            const auto p=trees.Parent(mid);
            if (!p) return false;
            if (p->Id<begin) lo=mid+1;
            else hi=mid;
        }
        for (;lo<trees.Count();++lo)
        {
            const auto p=trees.Parent(lo);
            if (!p) return false;
            if (p->Id>end) break;
            const auto* art=W::TreeArt::Find(p->Form);
            if (!art) return false;
            const bool solid=art->Intent==W::TreeArt::Collision::ExistingProxy;
            const double held=(solid ? std::max(1.15,art->RootM) : art->RootM)*p->Scale;
            if (std::hypot(x-p->X,y-p->Y)<=held+r+.024) return false;
        }
    }
    return true;
}

struct Patch
{
    double Width{},Height{};
    bool Bank{};
};

// Conditional share of the existing rejected metre sites. No new random
// draw, meadow cell, grant, visibility test or ecological field. Gap uses
// the local carved bank. ChannelM on the original grid can differ.
inline Patch Try(const Coast::Field& field,unsigned digest,double x,double y,
                 double z,double grade,double gap,double residual,double cover,
                 const W::Site& site,const W::Floor& floor)
{
    using Coast::Ramp;
    using W::Unit;
    if (!Supported(digest) || !(cover>0. && residual>=0. && residual<1. &&
        z>1.55 && z<83. && grade>=0. && grade<.76 && gap>Keep &&
        site.CoastM>10. && site.Soil>.18 && site.Bedrock<.68 && site.ScourM<.15) ||
        site.Substrate==Terra::Cover::Strand || site.Substrate==Terra::Cover::Scree ||
        site.Substrate==Terra::Cover::Bedrock || !W::Usable(site)) return {};
    const double reach=Ramp(Keep,Keep+2.8,gap)*(1.-Ramp(11.,Reach,gap));
    const double slope=Ramp(.25,.47,grade)*(1.-Ramp(.58,.76,grade))*Ramp(3.,10.,z);
    const double support=Ramp(.18,.54,site.Soil)*(1.-Ramp(.33,.68,site.Bedrock))*
        (1.-Ramp(.018,.15,site.ScourM))*(1.-Ramp(.04,.31,site.TalusM))*
        Ramp(1.55,3.,z)*Ramp(10.,17.,site.CoastM)*(1.-Ramp(60.,83.,z));
    const double water=Ramp(.12,.54,site.Moisture);
    const double shade=1.-.54*floor.Shade-.28*floor.Needles;
    const double response=Unit(shade)*Unit(1.-.72*floor.Disturbance-.19*site.Exposure);
    const double lower=reach*(.61+.39*water)*(1.-Ramp(.35,.69,grade));
    const double upper=slope*(.69+.31*water);
    const double peak=std::max(lower,upper)*support*response*std::min(.62,.32*cover);
    if (!(residual<peak)) return {};
    const bool corrie=digest==0x996ef6ceu,ridge=digest==0xcdc194a5u;
    // Broader damp hollows in Corrie, shorter broken clumps on the ridge.
    // First select sheltered folds, then break their borders at blade scale.
    const double fold=field.Noise(x,y,corrie ? 10.2 : ridge ? 5.7 : 7.9,digest^27603u);
    const double rim=field.Noise(x+fold*1.8,y-fold,1.85,digest^27604u);
    const double pool=Ramp(-.055,.054,site.CurvaturePerM);
    const double tuft=Ramp(-.27,.36,fold+.38*rim+.27*pool+.21*floor.Regrowth-.15);
    if (!(residual<peak*tuft)) return {};
    return {.45+.13*tuft+.075*water,
            .28+.16*tuft+.14*water+.07*pool-(ridge ? .07 : 0.),lower>=upper};
}
}
