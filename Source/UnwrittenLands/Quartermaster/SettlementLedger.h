#pragma once
#include "PackGraph.h"
#include <span>
namespace Quartermaster
{
enum class StockUnit:std::uint8_t{Count,Gram,Millimetre,SquareMillimetre,Millilitre};
enum class StockState:std::uint8_t{Free,Reserved,InTransit,Installed};
struct StockView
{
    std::uint64_t Id=0,Material=0,Store=0,World=0;
    std::int64_t Quantity=0;
    StockUnit Unit=StockUnit::Count;StockState State=StockState::Free;
    std::uint64_t Revision=0; // authoritative projection snapshot revision
    bool Visible=false,LocalReachable=false,Protected=false;
};
struct SettlementSummary
{
    bool Valid=false;
    std::int64_t Here=0,Reserved=0,Free=0,Protected=0,InTransit=0,Installed=0,RemoteObserved=0;
};
// This aggregate is derived on demand from host-filtered rows. Unlike units
// and physically distinct custody states never combine. The remote view is
// observational only; it grants no withdrawal, access or destination.
inline SettlementSummary SummarizeStock(std::uint64_t World,std::uint64_t Revision,std::uint64_t Material,
    StockUnit Unit,std::span<const StockView> Rows)
{
    if(!World||!Revision||!Material||Rows.size()>1024||static_cast<unsigned>(Unit)>static_cast<unsigned>(StockUnit::Millilitre))return {};
    SettlementSummary S;
    for(std::size_t I=0;I<Rows.size();++I){
        const auto& E=Rows[I];
        if(!E.Visible)continue;
        if(!E.Id||!E.Material||!E.Store||E.World!=World||E.Revision!=Revision||E.Quantity<=0||
           static_cast<unsigned>(E.Unit)>static_cast<unsigned>(StockUnit::Millilitre)||
           static_cast<unsigned>(E.State)>static_cast<unsigned>(StockState::Installed))return {};
        for(std::size_t J=0;J<I;++J)if(Rows[J].Visible&&Rows[J].Id==E.Id)return {};
        if(E.Material!=Material||E.Unit!=Unit)continue;
        if(E.State==StockState::InTransit){if(!AddBounded(S.InTransit,E.Quantity))return {};continue;}
        if(E.State==StockState::Installed){if(!AddBounded(S.Installed,E.Quantity))return {};continue;}
        if(!E.LocalReachable){if(!AddBounded(S.RemoteObserved,E.Quantity))return {};continue;}
        if(!AddBounded(S.Here,E.Quantity))return {};
        if(E.State==StockState::Reserved){if(!AddBounded(S.Reserved,E.Quantity))return {};}
        else if(E.Protected){if(!AddBounded(S.Protected,E.Quantity))return {};}
        else if(!AddBounded(S.Free,E.Quantity))return {};
    }
    S.Valid=true;return S;
}
}
