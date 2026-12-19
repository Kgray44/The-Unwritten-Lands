#pragma once

#include <cstdint>
#include <cstring>

namespace WayfinderII
{
// Inspect the bounded IHDR before handing any allocation to the decoder.
// Return dimensions only for supported 8-bit game RGB or RGBA captures.
struct PrintSize
{
    std::uint32_t X=0,Y=0;
    static constexpr int MaxBytes=32*1024*1024;
    static PrintSize Inspect(const std::uint8_t* Bytes,std::int64_t Count)
    {
        constexpr std::uint8_t PNG[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82};
        if (!Bytes || Count<45 || Count>MaxBytes || std::memcmp(Bytes,PNG,sizeof(PNG)) ||
            Bytes[24]!=8 || (Bytes[25]!=2 && Bytes[25]!=6) || Bytes[26] || Bytes[27] || Bytes[28]>1) return {};
        auto Dim=[&](int I){
            return std::uint32_t(Bytes[I])<<24 | std::uint32_t(Bytes[I+1])<<16 |
                std::uint32_t(Bytes[I+2])<<8 | Bytes[I+3];
        };
        const auto W=Dim(16),H=Dim(20);
        if (!W || !H || W>8192 || H>8192 || W*H>9*1024*1024) return {};
        return {W,H};
    }
};

// A change of book or island also invalidates a request when the controller
// and selected filename happen to survive the transition.
template<class Owner,class World,class Identity,class Path>
struct PrintOrigin
{
    Owner Player;
    World Level;
    Identity Island;
    Path Profile,Collection;
    bool Matches(const PrintOrigin& Current) const
    {
        return Player==Current.Player && Level==Current.Level && Island==Current.Island &&
            Profile==Current.Profile && Collection==Current.Collection;
    }
};
}
