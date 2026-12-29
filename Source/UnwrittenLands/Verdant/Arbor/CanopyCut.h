#pragma once
#include "StandingCut.h"
#include "../Biosphere/Woodland.h"

namespace Verdant::Arbor {
// A stable parent lookup on the accepted population. Snapshot and index
// are validation aids only. Never save them as a replacement tree ID.
inline const Stand::Profile* publishedForm(const Terra::Valley::World& land,
        const Biosphere::Woodland::Canopy& canopy,std::uint64_t snapshot,
        std::uint64_t member,std::uint32_t code){
    if(!member||!snapshot||!canopy.Current(land)||snapshot!=canopy.Snapshot())return nullptr;
    std::size_t first=0,last=canopy.Count();
    while(first<last){
        const auto mid=first+(last-first)/2;
        const auto stem=canopy.Parent(mid);
        if(!stem)return nullptr;
        if(stem->Id<member)first=mid+1;
        else last=mid;
    }
    const auto stem=canopy.Parent(first);
    if(!stem||stem->Id!=member||stem->Form!=code)return nullptr;
    return Stand::Find(stem->Form);
}
inline bool currentCut(const StandingCut& cut,const Terra::Valley::World& land,
        const Biosphere::Woodland::Canopy& canopy,std::uint64_t digest,std::uint64_t lease,
        const Artisan::TreeSurvey& live){
    if(!publishedForm(land,canopy,cut.snapshot,live.Member,cut.form))return false;
    return cut.admitsCherry(digest,lease,live);
}
}
