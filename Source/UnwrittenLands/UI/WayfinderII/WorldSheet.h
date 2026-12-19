#pragma once
#include <cstdint>

namespace WayfinderII
{
// Single-owner state for one sheet. Only the explicit final action can take
// a ticket. A replacement callback cannot attach to an earlier request.
struct WorldSheet
{
    enum class Stage { Empty, Loading, Preview, Failed, Closed };
    Stage State=Stage::Empty;
    std::uint64_t Generation=0,Ticket=0;

    constexpr std::uint64_t Begin()
    {
        if (State==Stage::Loading || State==Stage::Closed || Ticket) return 0;
        State=Stage::Loading;
        return ++Generation;
    }
    constexpr bool Awaiting(std::uint64_t Id) const
    { return Id==Generation && State==Stage::Loading; }
    static constexpr bool Shape(int Width,int Pixels,bool Spawn,double U,double V)
    {
        return Width==2048 && Pixels==128*128 &&
            (!Spawn || (U>=0. && U<=1. && V>=0. && V<=1.));
    }
    constexpr bool Finish(std::uint64_t Id,std::uint64_t Key)
    {
        if (!Awaiting(Id)) return false;
        Ticket=Key;
        State=Ticket ? Stage::Preview : Stage::Failed;
        return true;
    }
    constexpr std::uint64_t Release(bool Close)
    {
        if (State==Stage::Closed) return 0;
        const auto Key=Ticket;
        Ticket=0;
        State=Close ? Stage::Closed : Stage::Empty;
        ++Generation;
        return Key;
    }
    constexpr std::uint64_t Take(std::uint64_t Id)
    {
        return State==Stage::Preview && Generation==Id ? Release(true) : 0;
    }
};
}
