#pragma once
#include "ArtisanRecords.h"
#include "DugoutRecord.h"
namespace Artisan
{
// Read-only presentation status, deliberately no writable ledger image or
// output grant. Core supplies the verified receipt and current live identities.
enum class HistoricalCraftStatus:std::uint8_t{OutputsPresent,OutputsChanged,Denied,Conflict,Invalid};
struct HistoricalCraftAccess{bool ReceiptDurable=false,Authorized=false;};
namespace Detail{
inline HistoricalCraftStatus ReadCraft(const Quartermaster::MaterialClaims& AtCraft,
    const Quartermaster::MaterialClaims& Current,std::uint64_t Source,
    std::span<const std::uint64_t> Outputs,std::span<const std::uint64_t> Live,HistoricalCraftAccess Access)
{
    using namespace Quartermaster;
    if(!Access.ReceiptDurable||!Access.Authorized)return HistoricalCraftStatus::Denied;
    if(!ValidClaims(Current)||Live.size()>256)return HistoricalCraftStatus::Invalid;
    if(Current.World!=AtCraft.World||Current.Revision<AtCraft.Revision||
       Current.Last.Sequence<AtCraft.Last.Sequence||
       (Current.Revision==AtCraft.Revision&&Current!=AtCraft))return HistoricalCraftStatus::Conflict;
    for(std::size_t I=0;I<Live.size();++I)
        if(!Live[I]||std::find(Live.begin(),Live.begin()+I,Live[I])!=Live.begin()+I)return HistoricalCraftStatus::Invalid;
    const auto Has=[&](auto Id){return std::find(Live.begin(),Live.end(),Id)!=Live.end();};
    if(Has(Source))return HistoricalCraftStatus::Conflict;
    for(const auto Id:Outputs)if(Id&&!Has(Id))return HistoricalCraftStatus::OutputsChanged;
    return HistoricalCraftStatus::OutputsPresent;
}
}
inline HistoricalCraftStatus ReadHistoricalCraft(const PaddlePlan& P,const Quartermaster::MaterialClaims& Current,
    std::span<const std::uint64_t> Live,HistoricalCraftAccess Access)
{
    if(!Access.ReceiptDurable||!Access.Authorized)return HistoricalCraftStatus::Denied;
    if(!ValidPaddleRecord(P))return HistoricalCraftStatus::Invalid;
    const std::array Ids{P.Request.PaddleId,P.Request.OffcutId};
    return Detail::ReadCraft(P.Claims,Current,P.Source.Id,Ids,Live,Access);
}
inline HistoricalCraftStatus ReadHistoricalCraft(const DugoutPlan& P,const Quartermaster::MaterialClaims& Current,
    std::span<const std::uint64_t> Live,HistoricalCraftAccess Access)
{
    if(!Access.ReceiptDurable||!Access.Authorized)return HistoricalCraftStatus::Denied;
    if(!ValidDugoutRecord(P))return HistoricalCraftStatus::Invalid;
    const std::array Ids{P.Request.HullId,P.Request.PaddleBlankId,P.Request.RemnantId};
    return Detail::ReadCraft(P.Claims,Current,P.Source.Id,Ids,Live,Access);
}
}
