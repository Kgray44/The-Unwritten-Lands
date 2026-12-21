#pragma once
#include "Canopy.h"
#include <array>
#include <bit>
#include <optional>
#include <string_view>

// A97. Geometry control compares all three original groups as a set.
// Selective growth is a separate experiment inside V3 ForEach101 only.
// Keep the original display key, parent assignment, supports and yaw.
namespace Verdant::Arbor::Stand
{
inline constexpr SpireCrown Living101[] = {
    {0,"SM_Living_Pennon",{24128,6685,2371,436}},
    {1,"SM_Living_Drape",{25566,7197,2527,452}},
    {2,"SM_Living_Saddle",{25176,7086,2544,464}}
};
static_assert([](){
    for(unsigned i=0;i<3;++i)
        for(unsigned l=0;l<4;++l)
            if(Living101[i].Triangles[l]!=Canopy101[i].Triangles[l]) return false;
    return true;
}());

// Only after full art validation. Unknown mesh must retain the old failure.
constexpr const char* LivingParent(std::string_view actual)
{
    for(const auto& shape:Living101)
        if(actual==shape.Mesh) return Canopy101[shape.Slot].Mesh;
    return nullptr;
}

namespace Release
{
inline constexpr unsigned Revision=9701;
constexpr bool Unit(double v)
{
    return ((std::bit_cast<std::uint64_t>(v)>>52)&2047ull)!=2047ull && v>=0. && v<=1.;
}

struct Decision
{
    unsigned Sector;
    double Facing,Rear,Response;
    bool Use;
};

// Entry from V3 LivingCanopy.h. Validate against this visit, not a copied
// measurement. Empty refuses the entire selective attempt, false retains
// an original adult. No wider permissions inferred from open ground.
template<class Entry>
std::optional<Decision> Choose(const Entry& e,std::uint64_t snapshot,double regional=1.)
{
    const auto& s=e.Site;
    const auto& p=e.Tree;
    if(s.Snapshot!=snapshot || !snapshot || (p.Id>>32)!=204 || s.Id!=p.Id ||
        p.Form!=101 || e.Slot>=3 || !Unit(e.Exposure) || !Unit(e.Maturity) ||
        !Unit(regional) || !Unit((p.Yaw+360.)/720.)) return {};
    const auto* shape=SpireFor(101,p.Id,e.Exposure,e.Maturity);
    if((shape ? shape->Slot : 0u)!=e.Slot) return {};
    // The released face is +X / +Y / -Y in Living.py. Never aim or
    // rotate the actor. Half-step ties go towards positive island yaw.
    constexpr unsigned side[]={0,2,6};
    const unsigned centre=(unsigned((p.Yaw+360.+22.5)/45.)+side[e.Slot])%8;
    std::array<double,8> light{};
    for(unsigned i=0;i<8;++i)
    {
        if(!Unit(s.Light[i]) || !Unit(s.Free[i])) return {};
        light[i]=s.Light[i]*(.40+.60*s.Free[i]);
    }
    const auto half=[&](unsigned i){
        return .50*light[i]+.25*(light[(i+7)%8]+light[(i+1)%8]);
    };
    const double facing=half(centre),rear=half((centre+4)%8);
    const double value=facing*(.69+.31*e.Maturity)*(1.-.27*e.Exposure)*regional;
    // An open-backed tree must not grow further into the denser flank.
    // The regional term can veto release, never enable a failed direction.
    return Decision{centre,facing,rear,value,
        value>=.32 && facing+.14>=rear && s.Free[centre]>=.16};
}
}
}
