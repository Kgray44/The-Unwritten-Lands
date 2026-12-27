#include "Keepsake/ObjectHistory.h"
#include "Artisan/IndividualRecipe.h"
#include "Quartermaster/HistoryCatalog.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Keepsake;
    using namespace Quartermaster;
    // Fixture recipe and host identities. Use the real exact-member craft,
    // protection, repair journal, codecs, catalog and consumption path.
    const ItemHistory Wood{91, 1100, 201, 70, 1, 14, 4100, 7, HistoryKind::Gathered};
    const MemberStack Driftwood{91, 20, 1, 70, 1, {{{{201,1100}}}}};
    const Artisan::RecipeSpec Carve{91, 51, 80, 1, {{{70,1}}}};
    const Artisan::CraftStackInput Pick{&Driftwood, PickMembers(Driftwood, std::array<Id,1>{201}, true), true};
    const auto Made = Artisan::PlanIndividualRecipe(Carve, {91,1101,202,2,500,7},
        {&Pick,1}, {&Wood,1}, {true,true,true,true,true});
    assert(Made.Status == PackResult::Ready && Made.Remaining[0].Count == 0);
    const ItemHistory Other{91,1103,203,80,4,14,4101,8,HistoryKind::Gathered};
    const MemberStack Stock{91, 30, 1, 80, 2, {{{{202,1101}}, {{203,1103}}}}};
    MemberStack Marked, Repaired;
    const Mark Keep{91,30,1,{202,1101},true};
    assert(!ProposeMark(Stock, Keep, false, Marked));
    assert(ProposeMark(Stock, Keep, true, Marked));
    assert(!ProposeMark(Marked, Keep, true, Repaired));
    auto Story = Artisan::Remember({91,202}, {91,202,2,Artisan::HistoryEvent::Made,201}, true);
    assert(Story.Valid);
    Story.State.Protected = Marked.Members[0].Protected;
    const auto Repair = Artisan::Remember(Story.State, {91,202,3,Artisan::HistoryEvent::Repaired,0}, true);
    ItemHistory Fixed{91,1102,202,80,3,500,0,7,HistoryKind::Repaired,1,{{{202,1101}}}};
    Fixed.Context = 630;
    Fixed.Facts = {KnownCondition,0,0,0,940000};
    assert(!BindRepair(Marked, 1, Made.History, Repair, Fixed, true, Repaired));
    assert(BindRepair(Marked, 2, Made.History, Repair, Fixed, true, Repaired));
    assert(!Artisan::Remember(Repair.State, {91,202,4,Artisan::HistoryEvent::Consumed,0}, true).Valid);

    MemberStack Loaded;
    assert(DecodeMemberStack(EncodeMemberStack(Repaired), 91, Loaded));
    std::array<ItemHistory,4> Archive{Wood,Made.History,Fixed,Other};
    for (auto& Event : Archive)
    {
        const auto Data = EncodeItemHistory(Event);
        Event = {};
        assert(DecodeItemHistory(Data, 91, Event));
    }
    const std::array<const MemberStack*,1> Stocks{&Loaded};
    CatalogQuery Query;
    Query.State = CatalogState::Protected;
    Query.DescendantOf = {201,1100};
    const auto Page = QueryHistoryCatalog(91, Archive, Stocks, Query, true);
    assert(Page.Total == 1 && Page.Rows[0].Event == Fixed && Page.Rows[0].Origins[0] == Wood);
    const auto Trace = TraceHistory(Page.Rows[0].Event, Archive, true);
    assert(Trace.Events.size() == 3 && Trace.Events[1] == Made.History);
    const MemberSelection Bulk{91,30,3,80,0,2,{{{202,1102},{203,1103}}}};
    const auto Denied = ConsumeMembers(Loaded, Bulk, true);
    assert(Denied.Status == PackResult::Denied && Denied.Remaining == Repaired && !Denied.Used.Count);
    assert(RandomMembers(Loaded, 1, 2, true).Items[0].Item == 203);
    MemberStack Released;
    assert(ProposeMark(Loaded, {91,30,3,{202,1102},false}, true, Released));
    assert(Released.Members[0].Ref == Loaded.Members[0].Ref);
    assert(PickMembers(Released,std::array<Id,2>{202,203},true).Count == 2);
    std::puts("KP01 PASS | driftwood 201/1100 -> carved 202/1101 -> repaired 202/1102 | reload protected=1 bulk denied=2/2");
}
