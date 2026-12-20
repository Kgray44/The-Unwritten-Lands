#pragma once
#include <cstdint>

namespace WayfinderII
{
struct FieldOffer
{
    enum class Route { Pass, Suppress, Submit };
    std::uint64_t Frame=0;
    bool Visible=false,Editing=false,UseAllowed=false;
    static constexpr bool Board(bool Idle,bool Relevant,std::uint64_t Subject,int Pin)
    {return Idle && Relevant && Subject && Pin==-3;}
    static constexpr bool BoardWire(bool Wiring,int Pin) {return Wiring && Pin==-3;}
    static constexpr bool Lost(std::uint64_t Owned,bool Active,std::uint64_t Current)
    {return Owned && (!Active || Current!=Owned);}
    static constexpr bool Wire(bool Idle,bool Relevant,std::uint64_t Subject,int Pin)
    {return Idle && Relevant && Subject && Pin==-2;}
    constexpr Route Check(std::uint64_t Now,bool Start,bool Use,bool Tool,bool SameOwner) const
    {
        if (Start && !Editing) return Route::Submit;
        if (!Visible && !Editing) return Route::Pass;
        if (Tool && !Editing) return Route::Pass;
        if (!SameOwner || !Visible || Now<Frame || Now-Frame>1 || Start ||
            (Use && !UseAllowed)) return Route::Suppress;
        return Route::Submit;
    }
};
}
