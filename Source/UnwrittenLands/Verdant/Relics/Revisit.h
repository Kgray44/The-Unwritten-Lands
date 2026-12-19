#pragma once
#include "Windthrow.h"

namespace Verdant::Relics
{
// A read-only address for inspecting one candidate on a frozen forest.
// Scope externally to the same Core world and recipe. This is neither a
// saved transform nor a rights grant. Always survey current holds again.
struct Address
{
    std::uint64_t Id,Snapshot;
    unsigned Producer,Rule;
};

inline std::optional<std::size_t> ParentIndex(const Canopy& trees,std::uint64_t parentId)
{
    std::size_t first=0,last=trees.Count();
    while (first<last)
    {
        const auto middle=first+(last-first)/2;
        const auto p=trees.Parent(middle);
        if (!p) return {};
        if (p->Id<parentId) first=middle+1;
        else last=middle;
    }
    const auto parent=trees.Parent(first);
    if (!parent || parent->Id!=parentId) return {};
    return first;
}

template<class Clear,class Volume>
std::optional<Event> Revisit(const World& w,const Canopy& trees,std::uint64_t token,
                             Address key,const Clear& external,const Volume& volume)
{
    if (!token || !trees.Current(w) || key.Snapshot!=trees.Snapshot() ||
        key.Producer!=w.Producer || key.Rule!=Revision || (key.Id>>32)!=w.Digest) return {};
    const unsigned stage=unsigned(key.Id>>24)&255u;
    const unsigned slot=unsigned(key.Id>>20)&15u;
    if ((stage!=0x60 && stage!=0x63) || slot>=Bearings) return {};
    const auto parentId=(std::uint64_t(w.Field.Seed)<<32) |
                        (((key.Id>>10)&1023u)<<16) | (key.Id&1023u);
    const auto index=ParentIndex(trees,parentId);
    if (!index) return {};
    const auto sector=stage==0x63 ? Sector::Edge : Sector::Interior;
    const auto log=Windthrow(w,trees,token,*index,external,slot,sector);
    if (!log || log->Id!=key.Id || !log->Bed.Sweep(volume)) return {};
    return log;
}
}
