#pragma once
#include "LivingCanopy.h"
#include <array>
#include <cstdint>

// Development editor comparison of all six original 101 lists. Nothing
// here is a new placement, a save version, or permission to enlarge a
// model. The grant and display dictionaries have different orderings.
namespace Verdant::Biosphere::Woodland::MantleStand
{
namespace LC=LivingCanopy;
inline constexpr std::uint64_t Snapshot=0x7a44f0a524e30890ull;
struct Group
{
    unsigned Display,Count;
    std::uint64_t Members;
    std::uint32_t Matrix; // registered local matrix CRC, never a GPU receipt
};
inline constexpr std::array<Group,6> Signed={{
    {404,399,0xfdf5955a3a5936ecull,0x55897878u},
    {405,396,0x3be608039ffe7390ull,0x4405efcau},
    {406,388,0x045d6784b666af99ull,0xf1825401u},
    {407,1327,0x279270d7059ce00eull,0x24e3d433u},
    {10001,1524,0x7c951ba3326a8320ull,0x972c2c0bu},
    {10002,1468,0x4cabd65648c273c0ull,0x0817353bu}
}};

// Match reads the original ID and group from DisplayOrder. Exact checks
// both original transform lists and the presence of the registered body.
// The callbacks are observers. Do not stage any alternative in them.
template<class Match,class Exact>
bool Verify(const World& w,const Canopy& c,const BeltMix& plan,unsigned version,
            std::uint64_t display,unsigned total,unsigned bodies,
            const Match& match,const Exact& exact)
{
    if (c.Snapshot()!=Snapshot || bodies!=8594 || total!=LC::Count) return false;
    const auto key=LC::Bind(w,c,version,display);
    if (!key) return false;
    const auto rows=plan.Rows();
    std::array<std::uint64_t,6> stamp;
    stamp.fill(14695981039346656037ull);
    unsigned bodyCount=0;
    const auto check=[&](unsigned i,std::uint64_t id,unsigned group)
    {
        if (i>=rows.size() || !match(i,id,group)) return false;
        const auto* profile=TreeArt::Find(rows[i].Tree.Form);
        if (!profile) return false;
        bodyCount+=profile->Intent==TreeArt::Collision::ExistingProxy;
        return bodyCount<=bodies;
    };
    const auto see=[&](const LC::Entry& e)
    {
        const unsigned g=e.Slot+3u*unsigned(e.Slope);
        if (!bodyCount || g>=Signed.size() || e.Display!=Signed[g].Display ||
            e.Ordinal>=Signed[g].Count || e.Tree.Id!=e.Site.Id || e.Site.Snapshot!=Snapshot ||
            !exact(e,bodyCount-1)) return false;
        const auto fold=[&](std::uint64_t x){stamp[g]=(stamp[g]^x)*1099511628211ull;};
        fold(e.Tree.Id);fold(e.Index);fold(bodyCount-1);fold(e.Display);fold(e.Ordinal);
        return true;
    };
    if (!LC::ForEach101(w,c,*key,plan,total,check,see) || bodyCount!=bodies) return false;
    for (unsigned i=0;i<Signed.size();++i)
        if (stamp[i]!=Signed[i].Members) return false;
    return key->Current(w,c);
}

// Consume the existing O11 read once per group. One wrong, repeated or
// missing list invalidates the entire experimental visit.
class Confirmation
{
    unsigned Mask=0;
    bool Invalid=false;
public:
    bool Accept(unsigned display,unsigned count,unsigned read,std::uint32_t crc,
                unsigned slot,bool same)
    {
        for (unsigned i=0;i<Signed.size();++i)
        {
            const auto& s=Signed[i];
            if (display!=s.Display) continue;
            if (Invalid || !same || slot!=i%3 || (Mask&(1u<<i)) ||
                count!=s.Count || read!=count || crc!=s.Matrix) break;
            Mask|=1u<<i;
            return true;
        }
        Invalid=true;
        return false;
    }
    bool Complete() const {return !Invalid && Mask==63u;}
};
}
