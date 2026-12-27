#include "../../Source/UnwrittenLands/Quartermaster/WorldGatherInventory.h"
#include <cassert>
using namespace Quartermaster;
int main()
{
    MemberStack Base{1,20,4,70,1}; Base.Members[0]={{100,1000}};
    const ItemHistory Old{1,1000,100,70,1,3000,4000,9,HistoryKind::Gathered};
    std::array<ItemHistory,1> Archive{Old};
    WorldGatherInventory State;
    assert(BeginWorldGatherInventory(1,90,Base,Archive,State));
    GroundTwigObservation Source{1,90,7001,4003,3003,70,1000,250,190,900000,true,true,true,true};
    GatherTwigIntent Intent{1,90,20,4,7001,103,1003,2,9,73};
    GatherTwigAccess Access{true,true,true};
    const auto Empty=State;
    auto A=CommitWorldGather(State,Source,Intent,Access);
    assert(A==WorldGatherResult::Applied&&State!=Empty);
    const auto First=State;
    const auto V=ReadWorldGather(State);
    assert(V.Valid&&V.Revision==91&&V.Stack.Count==2&&V.Count==2);
    assert(V.Stack.Members[0]==Base.Members[0]&&V.Stack.Members[1].Ref==(ItemRef{103,1003}));
    assert(V.Archive[1].Context==7001&&V.Archive[1].NaturalSource==4003&&ReadWorldGatherSource(State,7001)==WorldGatherSourceDisposition::Retired);
    assert(CommitWorldGather(State,Source,Intent,Access)==WorldGatherResult::Replay&&State==First);
    auto Gone=Source;Gone.Present=false;++Gone.Revision;
    assert(CommitWorldGather(State,Gone,Intent,Access)==WorldGatherResult::Replay&&State==First);
    auto Bad=Intent;Bad.Item=104;
    assert(CommitWorldGather(State,Source,Bad,Access)==WorldGatherResult::Conflict&&State==First);
    auto Denied=Access;Denied.InReach=false;
    assert(CommitWorldGather(State,Source,Intent,Denied)==WorldGatherResult::Denied&&State==First);
    auto Next=Source;Next.Object=7002;Next.Revision=91;Next.WaterMilligrams=500;
    auto Order=GatherTwigIntent{1,91,20,5,7002,105,1005,3,9,74};
    assert(CommitWorldGather(State,Next,Order,Access)==WorldGatherResult::Applied);
    const auto Second=State;
    auto Stolen=Next;Stolen.Revision=92;auto Again=Order;Again.WorldRevision=92;Again.StackRevision=6;Again.Transaction=75;Again.Item=106;Again.History=1006;Again.Sequence=4;
    assert(CommitWorldGather(State,Stolen,Again,Access)!=WorldGatherResult::Applied&&State==Second);
    const auto Bytes=EncodeWorldGatherInventory(State);
    WorldGatherInventory Loaded;assert(DecodeWorldGatherInventory(Bytes,1,Loaded)&&Loaded==State);
    assert(CommitWorldGather(Loaded,Source,Intent,Access)==WorldGatherResult::Replay&&Loaded==State);
    auto Corrupt=Bytes;Corrupt.back()=1;
    assert(!DecodeWorldGatherInventory(Corrupt,1,Loaded)&&Loaded==State);
    assert(!DecodeWorldGatherInventory(Bytes,2,Loaded)&&Loaded==State);
    assert(!DecodeWorldGatherInventory(std::span<const std::uint8_t>(Bytes).first(Bytes.size()-1),1,Loaded)&&Loaded==State);
    assert(!BeginWorldGatherInventory(0,90,Base,Archive,Loaded)&&Loaded==State);
    assert(ReadWorldGatherSource(State,0)==WorldGatherSourceDisposition::Invalid);
    auto Changed=State;Changed.Receipts[1].Intent.History=1003;
    // Public invalid read stays wholly canonical; internal partially rebuilt
    // scratch must not escape after a late corrupted receipt.
    const auto Invalid=ReadWorldGather(Changed);
    assert(!Invalid.Valid&&Invalid.Revision==0&&Invalid.Count==0&&Invalid.Stack==MemberStack{});
    assert(std::all_of(Invalid.Archive.begin(),Invalid.Archive.end(),[](const ItemHistory& H){return H==ItemHistory{};}));
    assert(ReadWorldGatherSource(Changed,7001)==WorldGatherSourceDisposition::Invalid);
    return 0;
}
