#pragma once
#include "ProvinceLower.h"

// Fresh Province only. No placement or publication. The host supplies
// completed, validated manifests and both observations from the SAME
// hidden components. No missing frame is reconstructed from a proposal.
// Epoch retires with any changed manifest, component, upload or mask.
namespace Verdant::Biosphere::ForestTiles::PlantFrames
{
namespace U=Thickets;
namespace L=Lower;
template<class Key>
struct Window
{
    Key Stamp;
    std::uint64_t Epoch;
    bool operator==(const Window&) const=default;
};
template<class Key,class Measurement>
struct Pair
{
    Window<Key> Owner;
    Measurement Native,Uploaded;
};
using Bush=Pair<U::Key,U::Measurement>;
using Herb=Pair<L::Key,L::Measurement>;

namespace Detail
{
inline const U::Shoot& Stem(const U::Shoot& row){return row;}
inline const U::Shoot& Stem(const L::Plant& row){return row.Stem;}

// The ID addresses an 8 m family cell, not any one stem's 64 m
// owner. Read every possible owner, including empty or hidden ones.
// Centres have at least 1 m inset. Each companion is within Reach.
template<class Observation,class Read,class Observe,class Validate,class Active>
bool Family(const auto& window,std::uint64_t member,const Ticket& forest,unsigned tag,
            unsigned limit,double reach,unsigned maxRows,bool centreRequired,const Read& read,
            const Observe& observe,const Validate& validate,const Active& active)
{
    const auto& k=window.Stamp;
    if (!window.Epoch || !k.Valid() || (member>>32)!=forest.Seed ||
        ((member>>24)&255)!=tag || (member&7u)>=limit || (member&0xffffffu)>=256u*256u*8u ||
        active(window)!=true) return false;
    const auto cell=unsigned(member&0xffffffu)>>3;
    const double x=8.*(int(cell%256)-128),y=8.*(int(cell/256)-128);
    const auto owner=[](double a){return int(std::floor(a/TileM));};
    unsigned seen=0,mask=0,expected=0;
    std::array<std::array<Registered::Vector,2>,L::Attempts> pivots{};
    std::array<double,L::Attempts> holds{};
    static_assert(U::Attempts<=L::Attempts && L::Attempts<=8);
    static_assert(U::Pocket::Side==8 && L::Colony::Side==8 && TileM==64.);
    for (int j=owner(y+1.-reach);j<=owner(y+7.+reach);++j)
    for (int i=owner(x+1.-reach);i<=owner(x+7.+reach);++i)
    {
        if (!Inside(i,j)) continue;
        const auto rows=read(k,i,j);
        if (!rows || rows->size()>maxRows) return false;
        for (const auto& row:*rows)
        {
            const auto& a=Stem(row);
            const auto& t=a.Tree;
            if ((t.Id>>3)!=(member>>3)) continue;
            if (a.Count<2 || a.Count>limit || (seen && a.Count!=expected) ||
                a.Ordinal>=limit || (t.Id&7u)!=a.Ordinal || (mask&(1u<<a.Ordinal)) ||
                !(std::abs(t.X-x-4.)<=3.+reach && std::abs(t.Y-y-4.)<=3.+reach &&
                  a.HoldM()>GuardM) || owner(t.X)!=i || owner(t.Y)!=j) return false;
            const std::optional<Observation> p=observe(window,row);
            if (!p || !(p->Owner==window) || active(window)!=true ||
                !validate(row,p->Native) || !validate(row,p->Uploaded)) return false;
            pivots[seen]={p->Native.Visual.Pivot,p->Uploaded.Visual.Pivot};
            holds[seen]=a.HoldM();
            // Both orders, even if adjacent pieces switch in different
            // frames. Equality is still contact. Never shrink the guard.
            for (unsigned n=0;n<seen;++n)
            for (const auto& u:pivots[seen])
            for (const auto& v:pivots[n])
                if (!(std::hypot(u.X-v.X,u.Y-v.Y)>holds[seen]+holds[n])) return false;
            expected=a.Count;
            ++seen;
            mask|=1u<<a.Ordinal;
        }
    }
    // Thickets always retain their centre. Lower colonies may lack
    // ordinal zero, and their surviving members need not be consecutive.
    return seen==expected && (mask&(1u<<(member&7u))) &&
        (!centreRequired || (mask&1u)) && active(window)==true;
}
}

template<class Source,class Adults,class Rights,class Read,class Observe,class Active>
bool Upright(const Window<U::Key>& w,std::uint64_t member,const Source& src,const Adults& adults,
             const Rights& rights,const Read& read,const Observe& observe,const Active& active)
{
    const auto& k=w.Stamp;
    if (k.Flank)
    {
        if constexpr (requires {rights.Paired(k,adults);})
        {
            if (rights.Paired(k,adults)!=true) return false;
        }
        else return false;
    }
    return Detail::Family<Bush>(w,member,k.Forest,0x52,U::Attempts,U::Pocket::Reach,U::MaxRows,true,read,observe,
        [&](const U::Shoot& q,const U::Measurement& m)
        {
            return U::Validate(k,src,adults,rights,q,m);
        },active);
}

template<class Source,class Adults,class Shrubs,class Rights,class Read,class Observe,class Active>
bool Tangent(const Window<L::Key>& w,std::uint64_t member,const Source& src,const Adults& adults,
             const Shrubs& shrubs,const Rights& rights,const Read& read,const Observe& observe,
             const Active& active)
{
    const auto& k=w.Stamp;
    return Detail::Family<Herb>(w,member,k.Upper.Forest,k.Tag,L::Attempts,L::Colony::Reach,L::MaxRows,false,read,observe,
        [&](const L::Plant& q,const L::Measurement& m)
        {
            return L::Validate(k,src,adults,shrubs,rights,q,m);
        },active);
}
}
