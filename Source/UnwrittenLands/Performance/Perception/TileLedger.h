#pragma once

#include "MeadowTrace.h"
#include "../Meadow/TileBudget.h"
#include <algorithm>
#include <array>
#include <span>

namespace Unwritten::Perception
{
// Snapshot on the GT. A zero population records a legitimate bare key.
// These numbers cannot identify transforms, seam quality or a ready payload.
struct FTileSample
{
    std::int32_t X{}, Y{};
    std::uint32_t Plants{};
    bool operator<(const FTileSample& B) const
    {
        return X<B.X || (X==B.X && Y<B.Y);
    }
    bool SameKey(const FTileSample& B) const { return X==B.X && Y==B.Y; }
};

struct FTurnover
{
    std::uint32_t Keys{}, Bare{}, Added{}, Removed{}, NewPlants{}, Returned{},
                  SamePopulation{}, SameBare{}, ReturnedPlants{}, Resized{}, Expired{}, Evicted{};
};

// Optional source indices for a separate payload audit. The ordinary key
// census has no allocation or four-add constraint. Present arrivals in the
// same order in which they consume history, after expiry and before removals.
struct FKeyChanges
{
    struct FArrival { FTileSample Tile; unsigned Position; int History; };
    std::array<FArrival,Meadow::MaxAdds> Incoming{};
    std::array<unsigned,Meadow::MaxResident> Departing{};
};

// No tile storage. Remember at most the 24 most recent retired coordinates
// and counts for 6.5 real seconds, as in the O11 offline shadow ledger.
class FRetiredKeys
{
    struct FEntry { FTileSample Tile; double Until; };
    std::array<FEntry,24> Entries{};
    unsigned Used{};

    void Erase(unsigned K)
    {
        for (unsigned I=K+1; I<Used; ++I) Entries[I-1]=Entries[I];
        --Used;
    }

public:
    void Expire(double Now, FTurnover& Out)
    {
        while (Used && Now>Entries[0].Until)
        {
            ++Out.Expired;
            Erase(0);
        }
    }
    void Leave(FTileSample Tile, double Now, FTurnover& Out)
    {
        if (Used==Entries.size())
        {
            Erase(0);
            ++Out.Evicted;
        }
        Entries[Used++]={Tile,Now+6.5};
        ++Out.Removed;
    }
    int Arrive(FTileSample Tile, FTurnover& Out)
    {
        ++Out.Added;
        Out.NewPlants+=Tile.Plants;
        for (unsigned I=0; I<Used; ++I)
        {
            if (!Entries[I].Tile.SameKey(Tile)) continue;
            ++Out.Returned;
            if (Entries[I].Tile.Plants==Tile.Plants)
            {
                ++Out.SamePopulation;
                if (!Tile.Plants) ++Out.SameBare;
                Out.ReturnedPlants+=Tile.Plants;
            }
            Erase(I);
            return int(I);
        }
        return -1;
    }
};

class FTileLedger
{
    std::array<FTileSample,Meadow::MaxResident> Prior{};
    std::size_t Size{};
    FRetiredKeys Retired;
    double LastTime{};
    bool Started{}, Invalid{};

public:
    // The caller owns the scratch array. A new ledger is mandatory per
    // island incarnation. Sorted retirement order resolves same-frame ties.
    std::optional<FTurnover> Observe(std::span<FTileSample> Tiles, double Now,
                                     unsigned Components, std::uint64_t Instances,
                                     FKeyChanges* Changes=nullptr)
    {
        if (Invalid) return {};
        Invalid=true;
        if (!std::isfinite(Now) || Now<LastTime || Tiles.size()>Prior.size()) return {};
        FTurnover Out{};
        Out.Keys=static_cast<unsigned>(Tiles.size());
        std::sort(Tiles.begin(),Tiles.end());
        std::uint64_t Plants=0;
        for (std::size_t I=0;I<Tiles.size();++I)
        {
            if ((I && Tiles[I-1].SameKey(Tiles[I])) || Tiles[I].Plants>1440) return {};
            Plants+=Tiles[I].Plants;
            if (!Tiles[I].Plants) ++Out.Bare;
        }
        if (Out.Keys-Out.Bare!=Components || Instances!=Plants) return {};
        if (Started)
        {
            Retired.Expire(Now,Out);
            std::size_t A=0,B=0;
            // Consume re-entries before same-frame evictions. Do not report
            // initial settlement as additions, or a resident resize as reuse.
            for (unsigned I=0;I<Tiles.size();++I)
            {
                const auto& Tile=Tiles[I];
                while (A<Size && Prior[A]<Tile) ++A;
                if (A==Size || !Prior[A].SameKey(Tile))
                {
                    if (Changes && Out.Added>=Changes->Incoming.size()) return {};
                    const int Index=Retired.Arrive(Tile,Out);
                    if (Changes) Changes->Incoming[Out.Added-1]={Tile,I,Index};
                }
                else if (Prior[A].Plants!=Tile.Plants) ++Out.Resized;
            }
            for (std::size_t I=0;I<Size;++I)
            {
                while (B<Tiles.size() && Tiles[B]<Prior[I]) ++B;
                if (B==Tiles.size() || !Prior[I].SameKey(Tiles[B]))
                {
                    if (Changes) Changes->Departing[Out.Removed]=unsigned(I);
                    Retired.Leave(Prior[I],Now,Out);
                }
            }
            if (Size+Out.Added!=Tiles.size()+Out.Removed) return {};
        }
        Size=Tiles.size();
        std::copy(Tiles.begin(),Tiles.end(),Prior.begin());
        LastTime=Now;
        Started=true;
        Invalid=false;
        return Out;
    }
};

struct FKeyTotals
{
    FTurnover Sum{};
    std::uint32_t StartKeys{}, EndKeys{}, PeakKeys{}, MaxRemoved{};
    double TotalUs{}, PeakUs{};
};

class FKeyJournal
{
    struct FRecord { FTurnover Values; double Cost; };
    std::array<FRecord,Observatory::FViewJournal::Capacity> Rows{};
    std::uint64_t Base{};
    std::size_t Length{};
    bool Failed{};

public:
    // Paired one-for-one with the validated MeadowTrace rows. Refuse gaps
    // in pre-roll as the first retained delta needs a real predecessor.
    bool Push(std::uint64_t Frame, const FTurnover& Row, double Cost)
    {
        if (!Length) Base=Frame;
        if (Failed || Length>=Rows.size() || Frame<Base || Frame-Base!=Length ||
            !std::isfinite(Cost) || Cost<0.) { Failed=true; return false; }
        Rows[Length++]={Row,Cost};
        return true;
    }

    std::optional<FKeyTotals> Collect(std::uint64_t Start, std::uint32_t Raw,
                                      const FMeadowSummary& Reference) const
    {
        constexpr auto Trim=Observatory::FViewInterval::Trim;
        if (Failed || Raw<=2*Trim || Raw>Observatory::FViewInterval::MaxRows ||
            Start>(std::numeric_limits<std::uint64_t>::max)()-Raw ||
            Start+Trim<=Base || Start+Raw-Trim-Base>=Length || Reference.Samples!=Raw-2*Trim) return {};
        FKeyTotals T;
        const auto Begin=Start+Trim-Base, End=Start+Raw-Trim-Base;
        T.StartKeys=Rows[Begin-1].Values.Keys;
        T.EndKeys=Rows[End-1].Values.Keys;
        for (auto I=Begin;I<End;++I)
        {
            const auto& R=Rows[I];
            const auto& V=R.Values;
            if (V.Keys>Meadow::MaxResident || V.Bare>V.Keys ||
                Rows[I-1].Values.Keys+V.Added!=V.Keys+V.Removed) return {};
            T.Sum.Keys+=V.Keys;
            T.Sum.Bare+=V.Bare;
            T.Sum.Added+=V.Added;
            T.Sum.Removed+=V.Removed;
            T.Sum.NewPlants+=V.NewPlants;
            T.Sum.Returned+=V.Returned;
            T.Sum.SamePopulation+=V.SamePopulation;
            T.Sum.SameBare+=V.SameBare;
            T.Sum.ReturnedPlants+=V.ReturnedPlants;
            T.Sum.Resized+=V.Resized;
            T.Sum.Expired+=V.Expired;
            T.Sum.Evicted+=V.Evicted;
            T.PeakKeys=(std::max)(T.PeakKeys,V.Keys);
            T.MaxRemoved=(std::max)(T.MaxRemoved,V.Removed);
            T.TotalUs+=R.Cost;
            T.PeakUs=(std::max)(T.PeakUs,R.Cost);
        }
        if (T.Sum.Keys-T.Sum.Bare!=Reference.Components ||
            T.StartKeys+T.Sum.Added!=T.EndKeys+T.Sum.Removed || !std::isfinite(T.TotalUs)) return {};
        return T;
    }
};
}
