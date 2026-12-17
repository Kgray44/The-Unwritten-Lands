#pragma once
#include "TileLedger.h"
#include "TileClock.h"
#include <bit>

namespace Unwritten::Perception
{
// Editor diagnostic. Hold off-stack for one uninterrupted island generation
// and one view. No engine objects, transform padding, lookup hashes or export.
struct FPlantMatches
{
    std::uint32_t Exact{}, Changed{}, Missing{}, Oversize{};
    unsigned Compared() const { return Exact+Changed+Missing+Oversize; }
};

class FPlantJournal final
{
public:
    // The 077–079 ford returns include a 153-plant fringe tile.
    static constexpr unsigned Limit=160;
    using FValues=std::array<double,10>; // local XYZ, quaternion XYZW, scale XYZ
    FKeyChanges Changes;

private:
    static constexpr unsigned History=24;
    static constexpr unsigned None=Meadow::MaxResident+History+Meadow::MaxAdds;
    using FBits=std::array<std::uint64_t,10>;
    struct FPayload
    {
        std::int32_t Seed{};
        bool Used{};
        std::array<FBits,Limit> Plants{};
    };
    struct FEntry { FTileSample Tile{}; unsigned Slot{None}; };
    std::array<FPayload,None> Pool{};
    std::array<FEntry,Meadow::MaxResident> Live{};
    std::array<FEntry,History> Retired{};
    std::array<FEntry,Meadow::MaxAdds> Pending{};
    std::array<FPlantMatches,Observatory::FViewJournal::Capacity> Rows{};
    std::uint64_t Base{};
    unsigned Active{}, Used{}, Waiting{}, Length{};
    bool Failed{};

    void Drop(unsigned Index)
    {
        if (Retired[Index].Slot!=None) Pool[Retired[Index].Slot].Used=false;
        for (unsigned I=Index+1;I<Used;++I) Retired[I-1]=Retired[I];
        --Used;
    }

    void Compare(const FEntry& Old,const FEntry& New,FPlantMatches& Out) const
    {
        const auto N=New.Tile.Plants;
        if (!N || Old.Tile.Plants!=N) return; // separate key census categories
        if (N>Limit) { ++Out.Oversize; return; }
        if (Old.Slot==None || New.Slot==None) { ++Out.Missing; return; }
        const auto& A=Pool[Old.Slot];
        const auto& B=Pool[New.Slot];
        if (A.Seed!=B.Seed || !std::equal(A.Plants.begin(),A.Plants.begin()+N,B.Plants.begin()))
            ++Out.Changed;
        else ++Out.Exact;
    }

public:
    // Called after the baseline observation. Copy each field once, in
    // submission order, while the producer's final local array is alive.
    template<class TRead>
    void Record(std::uint64_t Tick,FTileSample Tile,std::int32_t Seed,TRead Read)
    {
        if (Failed) return;
        Failed=true;
        if (!Length || Tick<Base || Tick-Base!=Length || Length>=Rows.size() ||
            Waiting>=Pending.size() || Tile.Plants>1440 || (Tile.Plants ? Seed<=0 : Seed!=0)) return;
        for (unsigned I=0;I<Waiting;++I) if (Pending[I].Tile.SameKey(Tile)) return;
        auto& Entry=Pending[Waiting++];
        Entry={Tile,None};
        if (Tile.Plants && Tile.Plants<=Limit)
        {
            unsigned Index=0;
            while (Index<None && Pool[Index].Used) ++Index;
            if (Index==None) return;
            auto& Data=Pool[Index];
            Data.Used=true;
            Data.Seed=Seed;
            Entry.Slot=Index;
            for (unsigned I=0;I<Tile.Plants;++I)
            {
                const FValues V=Read(I);
                for (unsigned K=0;K<V.size();++K)
                {
                    const auto Bits=std::bit_cast<std::uint64_t>(V[K]);
                    if (((Bits>>52)&2047u)==2047u) return;
                    Data.Plants[I][K]=Bits;
                }
            }
        }
        Failed=false;
    }

    // Consume the very same sorted transition and expiry decisions as
    // FTileLedger. Keep payloads stationary even on a full retirement burst.
    bool Push(std::uint64_t Tick,const FTurnover& D,std::span<const FTileSample> Sorted)
    {
        if (Failed) return false;
        Failed=true;
        if (!Length) Base=Tick;
        if (Length>=Rows.size() || Tick<Base || Tick-Base!=Length ||
            D.Keys!=Sorted.size() || D.Keys>Live.size() || D.Resized || D.Added!=Waiting ||
            D.Removed>Active || D.Expired>Used || D.SameBare>D.SamePopulation) return false;
        auto& Row=Rows[Length];
        if (!Length)
        {
            if (D.Added || D.Removed || D.Returned || D.Evicted) return false;
            for (unsigned I=0;I<D.Keys;++I) Live[I]={Sorted[I],None};
        }
        else
        {
            if (Active+D.Added!=D.Keys+D.Removed) return false;
            for (unsigned I=0;I<D.Expired;++I) Drop(0);
            std::array<FEntry,Meadow::MaxAdds> Added;
            unsigned Returns=0,Evictions=0;
            for (unsigned I=0;I<D.Added;++I)
            {
                const auto& A=Changes.Incoming[I];
                unsigned J=0;
                while (J<Waiting && !Pending[J].Tile.SameKey(A.Tile)) ++J;
                if (J==Waiting || Pending[J].Tile.Plants!=A.Tile.Plants || A.Position>=D.Keys ||
                    (I && A.Position<=Changes.Incoming[I-1].Position)) return false;
                Added[I]=Pending[J];
                if (A.History<0) continue;
                const unsigned H=unsigned(A.History);
                if (H>=Used || !Retired[H].Tile.SameKey(A.Tile)) return false;
                Compare(Retired[H],Added[I],Row);
                Drop(H);
                ++Returns;
            }
            // Stable compaction followed by a backward merge into vacant slots.
            unsigned Left=0,Kept=0;
            for (unsigned I=0;I<Active;++I)
            {
                if (Left<D.Removed && Changes.Departing[Left]==I)
                {
                    if (Used==History) { Drop(0); ++Evictions; }
                    Retired[Used++]=Live[I];
                    ++Left;
                }
                else Live[Kept++]=Live[I];
            }
            if (Left!=D.Removed || Returns!=D.Returned || Evictions!=D.Evicted) return false;
            for (unsigned I=D.Keys;I>0;--I)
            {
                if (Waiting && Changes.Incoming[Waiting-1].Position==I-1)
                    Live[I-1]=Added[--Waiting];
                else
                {
                    if (!Kept) return false;
                    Live[I-1]=Live[--Kept];
                }
                const auto& T=Live[I-1].Tile;
                if (!T.SameKey(Sorted[I-1]) || T.Plants!=Sorted[I-1].Plants) return false;
            }
            if (Waiting || Kept) return false;
        }
        if (Row.Compared()!=D.SamePopulation-D.SameBare) return false;
        Active=D.Keys;
        ++Length;
        Failed=false;
        return true;
    }

    std::optional<FPlantMatches> Collect(std::uint64_t Start,std::uint32_t Raw,const FKeyTotals& Keys) const
    {
        constexpr auto Trim=Observatory::FViewInterval::Trim;
        if (Failed || Waiting || Raw<=2*Trim || Raw>Observatory::FViewInterval::MaxRows ||
            Start>(std::numeric_limits<std::uint64_t>::max)()-Raw ||
            Start+Trim<=Base || Start+Raw-Trim-Base>=Length) return {};
        FPlantMatches Out;
        for (auto I=Start+Trim-Base;I<Start+Raw-Trim-Base;++I)
        {
            Out.Exact+=Rows[I].Exact;
            Out.Changed+=Rows[I].Changed;
            Out.Oversize+=Rows[I].Oversize;
            Out.Missing+=Rows[I].Missing;
        }
        if (Out.Compared()+Keys.Sum.SameBare!=Keys.Sum.SamePopulation) return {};
        return Out;
    }
};
}
