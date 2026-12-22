#pragma once

#include "MaterialClaims.h"
#include <algorithm>

namespace Quartermaster
{
// User-facing query over a host-filtered local stock snapshot. Free total
// describes usable length and Longest describes one continuous run; a query
// never creates a reservation or exposes inaccessible stock.
struct LedgerRun
{
    LengthChoice Choice{};
    std::int64_t FreeMm=0,LongestMm=0;
};
inline LedgerRun FindClaimableRun(const MaterialClaims& C,std::uint64_t World,std::uint64_t Revision,
    std::span<const StockPiece> Stock,std::int64_t Need)
{
    const auto Invalid=[](){return LedgerRun{{Selection::Invalid},0,0};};
    if(!ValidClaims(C)||C.World!=World||C.Revision!=Revision||Need<=0||Stock.size()>256)return Invalid();
    LedgerRun R;
    std::int64_t BestGap=0;
    for(std::size_t I=0;I<Stock.size();++I) {
        const auto& P=Stock[I];
        if(!P.Id||P.LengthMm<=0||P.Held.size()>128)return Invalid();
        for(std::size_t J=0;J<I;++J)if(Stock[J].Id==P.Id)return Invalid();
        if(!P.LocalAndAllowed||P.Protected)continue;
        std::array<Segment,128+MaterialClaims::Capacity> Intervals{};
        std::size_t Count=0;
        std::int64_t Previous=0;
        for(const auto& H:P.Held) {
            if(!HasLength(H)||H.Begin<Previous||H.End>P.LengthMm)return Invalid();
            Intervals[Count++]=H;Previous=H.End;
        }
        for(const auto& H:C.Entries)if(H.Id&&H.Piece==P.Id) {
            if(H.Part.End>P.LengthMm)return Invalid();
            Intervals[Count++]=H.Part; // Includes consumed ranges until source retirement.
        }
        std::sort(Intervals.begin(),Intervals.begin()+Count,[](Segment A,Segment B){
            return A.Begin<B.Begin||(A.Begin==B.Begin&&A.End<B.End);
        });
        std::int64_t Begin=0;
        const auto Gap=[&](std::int64_t End){
            const auto Length=End-Begin;
            if(Length>std::numeric_limits<std::int64_t>::max()-R.FreeMm)return false;
            R.FreeMm+=Length;R.LongestMm=std::max(R.LongestMm,Length);
            if(Length>=Need&&(R.Choice.Status!=Selection::Found||Length<BestGap||
                (Length==BestGap&&P.Id<R.Choice.Piece))) {
                R.Choice={Selection::Found,P.Id,{Begin,Begin+Need}};
                BestGap=Length;
            }
            return true;
        };
        for(std::size_t J=0;J<Count;++J) {
            const auto H=Intervals[J];
            if(H.Begin>Begin&&!Gap(H.Begin))return Invalid();
            Begin=std::max(Begin,H.End);
        }
        if(!Gap(P.LengthMm))return Invalid();
    }
    return R;
}
}
