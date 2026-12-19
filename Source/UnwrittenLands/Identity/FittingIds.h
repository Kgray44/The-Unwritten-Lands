#pragma once

#include <cstdint>
#include <initializer_list>

namespace Identity
{
// Persist the item number within a slot, never an array index from a menu.
// V1 reserves bits 27..31 for the version. Never reuse retired item numbers.
enum ESlot : std::uint8_t { Skin=0, Eyes=1, Hair=2, Cut=3, Face=4, Coat=5, Footwear=6, Mantle=7, Hat=8, Brows=9, TrailPack=10, Count=11 };
inline constexpr std::uint8_t Available[Count]={8,8,8,4,5,2,3,7,5,4,2};

namespace V1
{
using FIds=std::uint8_t[Count];
// Every valid trim uses at most 15 bits. Zero explicitly selects the
// standard dyes and removes both hat and pack, even on a late proxy.
inline constexpr std::uint16_t Unselected=0x8000u;
// Coat needs only one bit. Its formerly zero high bits now select brows.
// Footwear needs two. Its formerly zero high bit selects a pack.
// All previous profiles retain the same IDs, default brows and no pack.
inline constexpr std::uint8_t Shift[Count]={0,3,6,9,12,15,18,21,24,16,20};
inline constexpr std::uint8_t Mask[Count] ={7,7,7,7,7,1,3,7,7,3,1};
constexpr bool Fits()
{
    std::uint32_t Used=0;
    for (int I=0; I<Count; ++I)
    {
        const auto Field=std::uint32_t(Mask[I])<<Shift[I];
        if (Available[I]>Mask[I]+1 || (Used&Field)) return false;
        Used|=Field;
    }
    return Used==((1u<<27)-1);
}
static_assert(Fits());

constexpr std::uint32_t Pack(const FIds& Id)
{
    std::uint32_t Code=1u<<27;
    for (int I=0; I<Count; ++I)
    {
        if (Id[I]>=Available[I]) return 0;
        Code|=std::uint32_t(Id[I])<<Shift[I];
    }
    return Code;
}

constexpr bool Unpack(std::uint32_t Code,FIds& Id)
{
    if (Code>>27!=1) return false;
    FIds Next{};
    for (int I=0; I<Count; ++I)
    {
        Next[I]=(Code>>Shift[I])&Mask[I];
        if (Next[I]>=Available[I]) return false;
    }
    for (int I=0; I<Count; ++I) Id[I]=Next[I];
    return true;
}

constexpr std::uint8_t Coverage(const FIds& Id)
{
    return (Id[Coat]==0 ? 1 : 0) | (Id[Footwear]!=1 ? 2 : 0) | (Id[Mantle]!=1 ? 4 : 0);
}

constexpr std::uint16_t Detail(const FIds& Id)
{
    // Bit 5 was permanently zero. Shoes have a two-bit ID. Only the new
    // mesh cut needs a trim bit, as tip length still travels via Attire.
    static_assert(Available[Footwear]<=4 && Available[Cut]==4);
    return Id[Face] | (Id[Footwear]<<3) | ((Id[Cut]==3u)<<5) | (Id[Mantle]<<6) | (Id[Hat]<<9) | (Id[Brows]<<12) | (Id[TrailPack]<<14);
}

constexpr bool ReadDetail(std::uint16_t Value,FIds& Id)
{
    if (Value>>15) return false;
    FIds Next{};
    Next[Face]=Value&7;
    Next[Footwear]=(Value>>3)&3;
    Next[Cut]=(Value&32u) ? 3 : 0;
    Next[Mantle]=(Value>>6)&7;
    Next[Hat]=(Value>>9)&7;
    Next[Brows]=(Value>>12)&3;
    Next[TrailPack]=(Value>>14)&1;
    if (!Pack(Next)) return false;
    for (auto Slot:{Face,Footwear,Mantle,Hat,Brows,TrailPack,Cut}) Id[Slot]=Next[Slot];
    return true;
}
}
}
