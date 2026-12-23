#pragma once

#include <cstdint>
#include <span>

namespace Quartermaster
{
struct Segment
{
    std::int64_t Begin=0, End=0;
    bool operator==(const Segment&) const = default;
};
struct StockPiece
{
    std::uint64_t Id;
    std::int64_t LengthMm;
    std::span<const Segment> Held; // Sorted, disjoint half-open intervals.
    bool Protected;
    bool LocalAndAllowed; // Resolved by the authoritative caller.
};
enum class Selection : std::uint8_t { Found, Unavailable, Invalid };
struct LengthChoice
{
    Selection Status = Selection::Unavailable;
    std::uint64_t Piece=0;
    Segment Hold{};
};

// Read-only deterministic proposal, not a durable claim. Recheck piece revision,
// access and the interval under the owning transaction before reserving it.
inline LengthChoice SelectContinuous(std::span<const StockPiece> Stock,std::int64_t NeedMm)
{
    if (NeedMm<=0 || Stock.size()>256) return {Selection::Invalid};
    LengthChoice Best;
    std::int64_t BestGap=0;
    for (std::size_t I=0; I<Stock.size(); ++I)
    {
        const auto& P=Stock[I];
        if (!P.Id || P.LengthMm<=0 || P.Held.size()>128) return {Selection::Invalid};
        for (std::size_t J=0; J<I; ++J)
            if (Stock[J].Id==P.Id) return {Selection::Invalid};
        std::int64_t Begin=0;
        const auto Consider=[&](std::int64_t End)
        {
            const auto Gap=End-Begin;
            if (!P.LocalAndAllowed || P.Protected || Gap<NeedMm) return;
            if (Best.Status!=Selection::Found || Gap<BestGap ||
                (Gap==BestGap && P.Id<Best.Piece))
            {
                Best={Selection::Found,P.Id,{Begin,Begin+NeedMm}};
                BestGap=Gap;
            }
        };
        for (const auto& Hold : P.Held)
        {
            if (Hold.Begin<Begin || Hold.End<=Hold.Begin || Hold.End>P.LengthMm) return {Selection::Invalid};
            Consider(Hold.Begin);
            Begin=Hold.End;
        }
        Consider(P.LengthMm);
    }
    return Best;
}

struct CutBalance
{
    bool Valid=false;
    std::int64_t Finished=0, KerfLoss=0, Offcut=0;
};
inline CutBalance PlanLinearCut(std::int64_t StockMm,std::span<const std::int64_t> Requested,std::int64_t KerfMm)
{
    if (StockMm<=0 || KerfMm<0 || Requested.empty() || Requested.size()>64) return {};
    CutBalance Sum{true,0,0,StockMm};
    for (const auto Piece : Requested)
    {
        if (Piece<=0 || Piece>Sum.Offcut) return {};
        Sum.Offcut-=Piece;
        Sum.Finished+=Piece;
        if (Sum.Offcut)
        {
            if (KerfMm>Sum.Offcut) return {};
            Sum.Offcut-=KerfMm;
            Sum.KerfLoss+=KerfMm;
        }
    }
    return Sum;
}
}
