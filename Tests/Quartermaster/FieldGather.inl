// Compile in the combined source tree with Gibbs' WorldGatherInventory.
// All contact, tree and authority inputs below are fixture observations.
#include "../../Source/UnwrittenLands/Quartermaster/FieldStack.h"
#include "../../Source/UnwrittenLands/Quartermaster/WorldGatherInventory.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace Quartermaster;

static void GatherFieldStack()
{
    MemberStack Stock{91,20,1,70};
    std::vector<ItemHistory> Archive;
    auto Journal=std::make_unique<WorldGatherInventory>();
    assert(BeginWorldGatherInventory(91,90,Stock,{},*Journal));
    const GatherTwigAccess Access{true,true,true};
    FieldCursor Cursor;
    for (std::uint64_t N=0; N<100; ++N)
    {
        GroundTwigObservation Source{91,90+N,7001+N,4000+N,3000+N,70,
                                     1000+N,250,190+N,900000-N,true,true,true,true};
        GatherTwigIntent I{91,90+N,20,1+N,7001+N,200+N,2000+N,1+N,7,800+N};
        const auto Next=PlanGroundTwigGather(Stock,Archive,Source,I,Access);
        assert(Next.Status==PackResult::Ready && !Next.SourceAfter.Present);
        // Compare only within the private journal's actual capacity.
        if (N<MaxGatherTransactions)
        {
            assert(CommitWorldGather(*Journal,Source,I,Access)==WorldGatherResult::Applied);
            assert(CommitWorldGather(*Journal,Source,I,Access)==WorldGatherResult::Replay);
            assert(ReadWorldGatherSource(*Journal,I.Source)==WorldGatherSourceDisposition::Retired);
            const auto View=ReadWorldGather(*Journal);
            assert(View.Valid && View.Stack==Next.Inventory && View.Archive[N]==Next.History);
        }
        else if (N==MaxGatherTransactions)
        {
            const auto Prior=EncodeWorldGatherInventory(*Journal);
            assert(CommitWorldGather(*Journal,Source,I,Access)==WorldGatherResult::Capacity);
            assert(Prior==EncodeWorldGatherInventory(*Journal));
        }
        // Trial projection only. No extra journal, no grant or tombstone reset.
        Stock=Next.Inventory;
        Archive.push_back(Next.History);
        const auto Card=InspectFieldStack(Stock,Archive,true);
        assert(Card.Summary.Valid && Card.Summary.Total==N+1);
        Cursor.Refresh(Card,2);
        if (N==2) { Cursor.Expanded=true; Cursor.Step(Card,1,2); }
    }
    assert(Cursor.Expanded && Cursor.Focus.Item==201);
    const auto Card=InspectFieldStack(Stock,Archive,true);
    const auto Pick=ChooseFieldMember(Card,Stock,true,FieldChoice::Exact,Cursor.Focus);
    assert(Pick.Selection.Items[0].History==2001 && Card.Rows[1].Tree==4001);
    assert(Card.Summary.Total==100 && Card.Summary.Available==100);
    std::printf("PASS 100 distinct proposal observations, %zu committed receipts, next refused without mutation\n",
                MaxGatherTransactions);
}
