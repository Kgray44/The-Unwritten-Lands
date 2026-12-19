#pragma once

#include "Forge.h"
#include <utility>

namespace Ingenuity::Forge::Jacket
{
// RQ03. Observe committed edits only. Original slots must survive the entire
// permutation for logging, including an Undo inserting wires before a survivor.
struct BenchContinuity
{
    struct Transfer
    {
        int From=-1;
        bool Retained=false;
    };
    Transfer Items[MaxWires]{};
    std::uint64_t Binding=0;

    bool Bind(std::uint64_t Current)
    {
        return std::exchange(Binding,Current)!=Current;
    }

    // Both arms measure the same continuity conditions. The control can
    // keep only an unchanged cord which already occupies its destination.
    template<class Cord,class Matches,class Forget>
    void Prepare(Cord (&Bank)[MaxWires],const Layout& L,bool Trial,
                 std::uint32_t Previous,std::uint32_t Current,bool Gap,
                 Matches SameMounts,Forget Removed)
    {
        const bool Adjacent=Binding && !Gap && Previous && Current && Current-Previous==1;
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            auto& Move=Items[I];
            Move={};
            if (!W.Id) continue;
            for (int J=0;J<MaxWires;++J)
            {
                if (Bank[J].Id!=W.Id) continue;
                if (Move.From>=0) {Move.From=-1;break;}
                Move.From=J;
            }
            if (!Adjacent || Move.From<0 || (!Trial && Move.From!=I)) continue;
            const auto& Old=Bank[Move.From];
            Move.Retained=Old.Installed==W && SameMounts(Old,I);
        }
        // Retire vanished tags before any mesh can be destroyed or reused.
        for (const auto& Old:Bank) if (Old.Id)
        {
            int MatchesNow=0;
            for (int I=0;I<L.Wires;++I) if (L.Cables[I].Id==Old.Id) ++MatchesNow;
            if (MatchesNow==0) Removed(Old.Id);
            if (MatchesNow>1)
                for (int I=0;I<L.Wires;++I) if (L.Cables[I].Id==Old.Id) Items[I].Retained=false;
        }
        if (!Trial) return;
        // Locate by current ID again. An earlier swap may have moved the
        // source of this transfer. Never clear an intermediate owner.
        for (int I=0;I<L.Wires;++I)
        {
            const auto Id=L.Cables[I].Id;
            if (!Items[I].Retained || Bank[I].Id==Id) continue;
            for (auto& Source:Bank) if (Source.Id==Id)
            {
                std::swap(Source,Bank[I]);
                break;
            }
        }
    }
};
}
