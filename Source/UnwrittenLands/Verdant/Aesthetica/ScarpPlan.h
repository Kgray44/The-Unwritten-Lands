#pragma once
#include "ScarpFaces.h"
#include <optional>
#include <span>

namespace Verdant::Aesthetica::Scarps
{
// Slots refer to the original accepted transforms, which remain intact for
// placement, diagnostics and rollback. Build only after the stand survey.
class Plan
{
    static constexpr int Capacity=1200;
    static constexpr int Groups=int(Face::Splinters)+1;
    std::array<std::uint16_t,Capacity> Slots{};
    std::array<int,Groups+1> Begin{};
    Plan()=default;
public:
    [[nodiscard]] static std::optional<Plan> Build(const Display<Capacity>& Sites,
                                                  int Accepted,bool AllMeshesReady)
    {
        if (Accepted<=0 || Accepted>Capacity) return {};
        Plan Result;
        std::array<Face,Capacity> Choices;
        int Count=0;
        if (!Sites.Partition(Accepted,AllMeshesReady,[&](int Slot,Face Choice)
        {
            if (Slot!=Count || Slot>=Accepted || Choice>Face::Splinters) return false;
            Choices[Count++]=Choice;
            ++Result.Begin[int(Choice)+1];
            return true;
        }) || Count!=Accepted) return {};
        for (int I=1;I<=Groups;++I) Result.Begin[I]+=Result.Begin[I-1];
        auto Cursor=Result.Begin;
        for (int K=0;K<Accepted;++K)
            Result.Slots[Cursor[int(Choices[K])]++]=std::uint16_t(K);
        return Result;
    }

    [[nodiscard]] std::span<const std::uint16_t> Group(Face Choice) const &
    {
        const int I=int(Choice);
        if (I>=Groups) return {};
        return {Slots.data()+Begin[I],std::size_t(Begin[I+1]-Begin[I])};
    }
    std::span<const std::uint16_t> Group(Face) const && =delete;
};
}
