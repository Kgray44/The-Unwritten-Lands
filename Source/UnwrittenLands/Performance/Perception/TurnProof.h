#pragma once

#include "PlantBits.h"

namespace Unwritten::Perception
{
// One diagnostic process, one immutable Windward world. Keep the first
// submission per key through the whole walk, even across repeated returns.
// Never use these records to populate a tile. Allocate off the stack.
class FTurnProof final
{
public:
    static constexpr unsigned MaxPlants=65536;
    enum class EResult : unsigned { Invalid, First, Exact, Changed, Full };

    template<class TRead>
    EResult Observe(unsigned Key, unsigned Count, std::int32_t Seed, TRead Read)
    {
        if (Failed) return EResult::Invalid;
        Failed=true;
        if (!Key || Key>Keys.size() || Count>1440 || (Count ? Seed<=0 : Seed!=0))
            return EResult::Invalid;
        auto& Record=Keys[Key-1];
        const bool First=Record.Seed<0;
        if (!First && (Record.Seed!=Seed || Record.Count!=Count))
            return EResult::Changed;
        if (First && Count>MaxPlants-Used) return EResult::Full;
        for (unsigned I=0; I<Count; ++I)
        {
            FPlantBits Value;
            if (!ReadPlantBits(Read(I),Value)) return EResult::Invalid;
            if (First) Data[Used+I]=Value;
            else if (Value!=Data[Record.Offset+I]) return EResult::Changed;
        }
        if (First)
        {
            Record={Seed,Count,Used};
            Used+=Count;
        }
        Failed=false;
        return First ? EResult::First : EResult::Exact;
    }

private:
    struct FKey
    {
        std::int32_t Seed{-1};
        unsigned Count{}, Offset{};
    };
    std::array<FKey,10201> Keys{};
    std::array<FPlantBits,MaxPlants> Data;
    unsigned Used{};
    bool Failed{};
};
}
