#pragma once
#include "IndividualHistory.h"
#include <iterator>

namespace Quartermaster
{
// Read-only bounded projection over a host-authorized history window. Historical
// is deliberately not 'consumed': being absent from the supplied stock view
// cannot establish destruction, movement, or present custody elsewhere.
enum class CatalogState : std::uint8_t { Any,Available,Protected,Reserved,Historical };
struct CatalogQuery{
    std::uint64_t Item=0,Material=0,Source=0,Place=0;
    CatalogState State=CatalogState::Any;
    std::size_t Page=0;
    ItemRef DescendantOf{}; // exact immutable event, not a similar material or source
};
struct CatalogRow{
    ItemHistory Event{};
    CatalogState State=CatalogState::Historical;
    std::vector<ItemHistory> Origins{};
    bool operator==(const CatalogRow&)const=default;
};
struct CatalogPage{
    HistoryStatus Status=HistoryStatus::Invalid;
    std::size_t Total=0,Page=0,Pages=0;
    std::vector<CatalogRow> Rows{};
    bool operator==(const CatalogPage&)const=default;
};
inline CatalogPage QueryHistoryCatalog(std::uint64_t World,std::span<const ItemHistory> Archive,
    std::span<const MemberStack* const> Stock,CatalogQuery Query,bool Authorized)
{
    const auto Refuse=[](HistoryStatus S){CatalogPage R;R.Status=S;return R;};
    if(!Authorized)return Refuse(HistoryStatus::Denied);
    if(!World||static_cast<unsigned>(Query.State)>static_cast<unsigned>(CatalogState::Historical))return Refuse(HistoryStatus::Invalid);
    if(
       Stock.size()>32||Archive.size()>512)return Refuse(HistoryStatus::Limit);
    std::vector<const ItemHistory*> Index;
    for(const auto& H:Archive){
        if(H.World!=World)continue;
        if(!ValidItemHistory(H))return Refuse(HistoryStatus::Invalid);
        Index.push_back(&H);
    }
    std::sort(Index.begin(),Index.end(),[](const auto* A,const auto* B){return A->History<B->History;});
    for(std::size_t I=1;I<Index.size();++I)
        if(Index[I-1]->History==Index[I]->History)return Refuse(HistoryStatus::Invalid);
    struct Live {ItemRef Ref{};CatalogState State=CatalogState::Any;};
    std::vector<Live> Items;std::vector<std::uint64_t> StackIds;
    for(const auto* Stack:Stock){
        if(!Stack||Stack->World!=World||!ValidMemberStack(*Stack)||
            std::find(StackIds.begin(),StackIds.end(),Stack->Id)!=StackIds.end())return Refuse(HistoryStatus::Invalid);
        StackIds.push_back(Stack->Id);
        for(std::size_t I=0;I<Stack->Count;++I){
            const auto& M=Stack->Members[I];
            const auto H=std::lower_bound(Index.begin(),Index.end(),M.Ref.History,
                [](const auto* A,std::uint64_t Id){return A->History<Id;});
            if(H==Index.end()||(*H)->History!=M.Ref.History)return Refuse(HistoryStatus::Missing);
            if((*H)->Item!=M.Ref.Item||(*H)->Material!=Stack->Material)return Refuse(HistoryStatus::Invalid);
            if(std::any_of(Items.begin(),Items.end(),[&](const auto& L){return L.Ref.Item==M.Ref.Item;}))
                return Refuse(HistoryStatus::Invalid);
            Items.push_back({M.Ref,M.Reserved?CatalogState::Reserved:M.Protected?CatalogState::Protected:CatalogState::Available});
        }
    }
    const bool Exact=Query.DescendantOf.Item!=0||Query.DescendantOf.History!=0;
    HistoryTrace Descendants;
    if(Exact){
        if(!ValidRef(Query.DescendantOf))return Refuse(HistoryStatus::Invalid);
        Descendants=TraceDescendants(World,Query.DescendantOf,Archive,true);
        if(Descendants.Status!=HistoryStatus::Complete)return Refuse(Descendants.Status);
    }
    std::vector<CatalogRow> All;
    for(const auto* H:Index){
        if((Query.Item&&H->Item!=Query.Item)||(Query.Material&&H->Material!=Query.Material)||
            (Query.Place&&H->Place!=Query.Place))continue;
        if(Exact&&!std::any_of(Descendants.Events.begin(),Descendants.Events.end(),[&](const auto& E){return E.History==H->History&&E.Item==H->Item;}))continue;
        const auto LiveIt=std::find_if(Items.begin(),Items.end(),[&](const auto& L){return L.Ref==ItemRef{H->Item,H->History};});
        const auto State=LiveIt==Items.end()?CatalogState::Historical:LiveIt->State;
        if(Query.State!=CatalogState::Any&&Query.State!=State)continue;
        auto Trace=TraceOrigins(*H,Archive,true);
        if(Trace.Status!=HistoryStatus::Complete)return Refuse(Trace.Status);
        if(Query.Source&&!std::any_of(Trace.Origins.begin(),Trace.Origins.end(),[&](const auto& O){return O.NaturalSource==Query.Source;}))continue;
        std::sort(Trace.Origins.begin(),Trace.Origins.end(),[](const auto& A,const auto& B){return A.Item==B.Item?A.History<B.History:A.Item<B.Item;});
        All.push_back({*H,State,std::move(Trace.Origins)});
    }
    std::sort(All.begin(),All.end(),[](const auto& A,const auto& B){
        if(A.Event.Item!=B.Event.Item)return A.Event.Item<B.Event.Item;
        if(A.Event.Sequence!=B.Event.Sequence)return A.Event.Sequence<B.Event.Sequence;
        return A.Event.History<B.Event.History;
    });
    constexpr std::size_t PageSize=8;
    CatalogPage Result;Result.Status=HistoryStatus::Complete;Result.Total=All.size();
    Result.Pages=(Result.Total+PageSize-1)/PageSize;
    if(!Result.Pages)return Result;
    Result.Page=std::min(Query.Page,Result.Pages-1);
    const auto B=Result.Page*PageSize,E=std::min(B+PageSize,All.size());
    Result.Rows.assign(std::make_move_iterator(All.begin()+B),std::make_move_iterator(All.begin()+E));
    return Result;
}
}
