#pragma once
#include "FirstGrowth.h"
#include <limits>

namespace Verdant::Relics::Survivor
{
// Fresh Wildwood 3 only. The parent used to survey the storm remains
// standing. Its identity is never the identity of the dead tree.
inline constexpr std::uint64_t StormLog=9537249463940356182ull;
inline constexpr std::uint64_t MapleLog=9537249463935028319ull;
inline constexpr std::uint64_t SoftMaple=9537249463937199296ull;
inline constexpr std::uint64_t SpruceLog=9537249463941399647ull;
inline constexpr std::uint64_t Receipt=0x935b84b7db428fe9ull;
struct Pair
{
    Woods::Stem Standing;
    Event Fallen;
    std::uint64_t Generation; // post-plant, Fallen.Token is the earlier source
    bool operator==(const Pair& other) const
    {
        const auto& a=Standing;
        const auto& b=other.Standing;
        return Generation==other.Generation && Fallen==other.Fallen &&
            a.Id==b.Id && a.Form==b.Form && a.X==b.X && a.Y==b.Y && a.Z==b.Z &&
            a.Yaw==b.Yaw && a.Scale==b.Scale;
    }
};

namespace Detail
{
inline bool Exact(const FirstGrowth::Candidates& sites)
{
    const auto& f=sites.Frame;
    if (!sites.Token || f.Version!=3 || f.Seed!=204 || f.Producer!=0x54530107 ||
        f.Digest!=0x845b1ddb || f.Snapshot!=0x7a44f0a524e30890ull || f.Expected!=Receipt ||
        f.Groups!=9 || f.Parts!=477 || sites.Parts.size()!=477 ||
        sites.Logs.size()!=6 || sites.Arches.size()!=3) return false;
    for (std::size_t i=0;i<6;++i)
        if (sites.Logs[i].Id!=FirstGrowth::Detail::Wildwood[i+3].Id) return false;
    return FirstGrowth::Detail::Stamp(sites)==Receipt;
}
}

// Read once when staging the dependent treatment. Core supplies current
// complete dry/stone/root coverage and checks both actual instances,
// unchanged plate/terrain, current material/geometry, post-plant rights,
// owner, world and recipe together in live. An unknown answer is a veto.
// No generation, mesh selection, proxy assignment or visibility query.
template<class Ground,class Live>
std::optional<Pair> Resolve(const World& w,const Canopy& trees,const FirstGrowth::Candidates& sites,
    std::uint64_t id,std::uint64_t generation,const Ground& ground,const Live& live)
{
    if (!Detail::Exact(sites) || generation<=sites.Token || w.Field.Seed!=sites.Frame.Seed ||
        w.Digest!=sites.Frame.Digest || w.Producer!=sites.Frame.Producer ||
        trees.Snapshot()!=sites.Frame.Snapshot || !trees.Current(w)) return {};
    const auto it=std::find_if(sites.Logs.begin(),sites.Logs.end(),[&](const Event& e){return e.Id==id;});
    if (it==sites.Logs.end() || !Relics::Current(w,trees,sites.Token,*it)) return {};
    const auto index=ParentIndex(trees,it->Neighbour);
    if (!index) return {};
    const auto tree=trees.Parent(*index);
    if (!tree || tree->Id==id || tree->Id!=it->Neighbour ||
        (id==StormLog && (tree->Id!=876186304598ull || tree->Form!=102 || it->Code!=Uprooted))) return {};
    const auto first=std::find_if(sites.Parts.begin(),sites.Parts.end(),[&](const auto& p){return p.Event==id;});
    if (first==sites.Parts.end() || !first->Count || (id==StormLog && first->Count!=73)) return {};
    const auto start=std::size_t(first-sites.Parts.begin());
    unsigned n=0;
    const auto held=[&](double x,double y,double radius,double low,double high){
        if (n>=first->Count || start+n>=sites.Parts.size()) return false;
        const auto& p=sites.Parts[start+n];
        if (p.Event!=id || p.Form!=it->Code || p.Count!=first->Count || p.Ordinal!=n ||
            p.X!=x || p.Y!=y || p.RadiusM!=radius || p.LowM!=low || p.HighM!=high) return false;
        ++n;
        return true;
    };
    const auto dry=[&](double x,double y,double r){return ground(x,y,r)==true;};
    const auto replay=Revisit(w,trees,sites.Token,{id,sites.Frame.Snapshot,w.Producer,Revision},dry,held);
    if (!replay || *replay!=*it || n!=first->Count) return {};
    const Pair result{*tree,*replay,generation};
    if (live(result,sites)!=true || !Relics::Current(w,trees,sites.Token,result.Fallen) ||
        !Detail::Exact(sites)) return {};
    return result;
}

template<class Ground,class Live>
bool Current(const World& w,const Canopy& trees,const FirstGrowth::Candidates& sites,
             const Pair& pair,const Ground& ground,const Live& live)
{
    const auto found=Resolve(w,trees,sites,pair.Fallen.Id,pair.Generation,ground,live);
    return found && *found==pair;
}

// Signed horizontal margin to ALL early discs, including other events
// and the entire 454 lane. Pure geometric read on the same immutable
// packet between current checks. It cannot grant a root, route or edit.
inline std::optional<double> Margin(const FirstGrowth::Candidates& sites,const Pair& pair,
                                    double x,double y,double radiusM)
{
    if (!Detail::Exact(sites) || !(radiusM>=0.) || !std::isfinite(x+y+radiusM) ||
        pair.Generation<=sites.Token || pair.Fallen.Token!=sites.Token ||
        pair.Standing.Id!=pair.Fallen.Neighbour ||
        std::count(sites.Logs.begin(),sites.Logs.end(),pair.Fallen)!=1) return {};
    double result=std::numeric_limits<double>::infinity();
    for (const auto& p:sites.Parts)
        result=std::min(result,std::hypot(x-p.X,y-p.Y)-p.RadiusM-radiusM);
    if (!std::isfinite(result)) return {};
    return result;
}
}
