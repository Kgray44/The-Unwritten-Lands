#pragma once

#include "CreatorDraft.h"

namespace Identity::Cards
{
// Count is reserved for preset portraits. Standard comparison views never
// incorporate a player's profile, weather, name or other preview choices.
inline constexpr int Limit=32;
inline constexpr int Pixels=256;
constexpr int Key(int Slot,int Item)
{
    if (Slot==Count) return Item>=0 && Item<Creator::PresetCount ? 256+Item : -1;
    if (!Creator::ValidOption(Slot,Item)) return -1;
    const bool Show=Slot==Face || Slot==Cut || Slot==Brows ||
        ((Slot==Hat || Slot==TrailPack) && Item>0) ||
        (Slot==Footwear && (Item==0 || Item==2)) || (Slot==Coat && Item==0);
    return Show ? Slot*16+Item : -1;
}

template<class Visitor>
constexpr int Visit(Visitor Each)
{
    int N=0;
    for (int Slot=0; Slot<=Count; ++Slot)
    {
        const int Total=Slot==Count ? Creator::PresetCount : Available[Slot];
        for (int Item=0; Item<Total; ++Item)
        {
            const int Id=Key(Slot,Item);
            if (Id<0) continue;
            Each(Id,ESlot(Slot),Item);
            ++N;
        }
    }
    return N;
}

static_assert(Visit([](int,ESlot,int){})<=Limit);
}
