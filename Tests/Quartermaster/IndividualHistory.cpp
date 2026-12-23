#include "../../Source/UnwrittenLands/Quartermaster/IndividualHistory.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    MemberStack stack{1,200,1,71,100};
    std::array<ItemHistory,103> archive{};
    for(std::size_t i=0;i<100;++i){
        stack.Members[i]={{1000+i,2000+i},false,false};
        archive[i]={1,2000+i,1000+i,71,1+i,3000+i,4000+i,9,HistoryKind::Gathered};
        archive[i].Facts={KnownMass|KnownLength|KnownMoisture,10+i,200+i,150000+i,0};
    }
    stack.Members[0].Protected=true;stack.Members[1].Reserved=true;
    Check(ValidMemberStack(stack),"100 unique items in one virtual stack");
    auto summary=SummarizeMembers(stack,true);
    Check(summary.Valid&&summary.Total==100&&summary.Available==98&&summary.Protected==1&&summary.Reserved==1,"virtual stack count disjoint and exact");
    Check(!SummarizeMembers(stack,false).Valid,"unavailable inventory remains private");
    const std::array<std::uint64_t,1> wanted{{1042}};
    auto chosen=PickMembers(stack,wanted,true);
    Check(chosen.Count==1&&chosen.Items[0]==ItemRef{1042,2042},"handpick a particular twig");
    auto random=RandomMembers(stack,4,123456,true);
    Check(random.Count==4&&RandomMembers(stack,4,123456,true)==random,"seeded deterministic random draw");
    for(std::size_t i=0;i<random.Count;++i)Check(random.Items[i].Item>1001,"protected and reserved not selected");
    MemberStack dest{1,201,4,71};
    auto moved=MoveMembers(stack,dest,random,4,true,true,true);
    Check(moved.Status==PackResult::Ready&&moved.Source.Count==96&&moved.Destination.Count==4,"split virtual stacks without collapsing identities");
    for(std::size_t I=0;I<random.Count;++I)Check(moved.Destination.Members[I].Ref==random.Items[I],"member history travels with item");
    std::array<std::uint64_t,4> returnIds{};
    for(std::size_t I=0;I<random.Count;++I)returnIds[I]=random.Items[I].Item;
    auto back=MoveMembers(moved.Destination,moved.Source,PickMembers(moved.Destination,returnIds,true),2,true,true,true);
    Check(back.Status==PackResult::Ready&&back.Destination.Members==stack.Members,"recombine exact full membership, not anonymous count");
    auto saved=EncodeMemberStack(stack);MemberStack restored;
    Check(DecodeMemberStack(saved,1,restored)&&restored==stack,"stack membership survives reload");
    auto selection=EncodeMemberSelection(chosen);MemberSelection restoredChoice;
    Check(DecodeMemberSelection(selection,1,restoredChoice)&&restoredChoice==chosen,"selected exact input survives reload");
    auto craft=ConsumeMembers(restored,restoredChoice,true);
    Check(craft.Status==PackResult::Ready&&craft.Remaining.Count==99&&craft.Used==chosen,"one historical twig consumed");
    Check(ConsumeMembers(craft.Remaining,chosen,true).Status==PackResult::Stale,"stale saved selection cannot consume another twig");
    Check(ConsumeMembers(restored,chosen,false).Status==PackResult::Denied,"no unauthorized selection mutation");
    auto artifact=MakeCraftHistory(1,9000,8000,88,101,500,9,craft.Used,true);
    Check(artifact.Count==1&&artifact.Parents[0]==ItemRef{1042,2042},"finished object refers to exact used twig");
    archive[100]=artifact;
    ItemHistory reloaded;
    Check(DecodeItemHistory(EncodeItemHistory(artifact),1,reloaded)&&reloaded==artifact,"artifact provenance durable");
    auto ancestry=TraceOrigins(reloaded,std::span<const ItemHistory>{archive.data(),101},true);
    Check(ancestry.Status==HistoryStatus::Complete&&ancestry.Count==1&&ancestry.Origins[0].Place==3042&&ancestry.Origins[0].NaturalSource==4042,"original location and source preserved despite stack");
    Check(ancestry.Origins[0].Facts.MassGrams==52&&ancestry.Origins[0].Facts.LengthMm==242&&ancestry.Origins[0].Facts.MoisturePpm==150042,"individual measured properties survive lineage");
    ItemHistory twig;
    Check(DecodeItemHistory(EncodeItemHistory(archive[42]),1,twig)&&twig==archive[42],"saved distinct origin properties");
    auto invalidFacts=archive[42];invalidFacts.Facts.Known=0;
    Check(!ValidItemHistory(invalidFacts),"unknown cannot silently carry fabricated facts");
    auto next=RandomMembers(craft.Remaining,3,123,true);
    auto further=ConsumeMembers(craft.Remaining,next,true);
    auto second=MakeCraftHistory(1,9001,8001,88,102,500,9,further.Used,true);
    archive[101]=second;
    Check(further.Remaining.Count==96&&second.Count==3,"random recipe binds exact three other twigs");
    auto a=TraceOrigins(second,std::span<const ItemHistory>{archive.data(),102},true);
    Check(a.Status==HistoryStatus::Complete&&a.Count==3,"randomly selected materials preserve origins");
    ItemHistory transported{1,9002,8000,88,103,999,0,9,HistoryKind::Transferred,1,{{{8000,9000}}}};
    archive[102]=transported;
    auto indirect=TraceOrigins(transported,archive,true);
    Check(indirect.Status==HistoryStatus::Complete&&indirect.Origins[0].NaturalSource==4042,"source persists after finished object changes custody");
    auto timeline=TraceHistory(transported,archive,true);
    Check(timeline.Status==HistoryStatus::Complete&&timeline.Events.size()==3&&timeline.Events[0].Item==1042&&timeline.Events[1].Item==8000&&timeline.Events[2].Place==999,"complete chronological gathered-crafted-transferred history");
    const auto downstream=TraceDescendants(1,{1042,2042},archive,true);
    Check(downstream.Status==HistoryStatus::Complete&&downstream.Events.size()==3&&downstream.Events[0].Item==1042&&downstream.Events[1]==artifact&&downstream.Events[2]==transported,"specific twig follows crafted object and later custody");
    const auto unused=TraceDescendants(1,{1000,2000},archive,true);
    Check(unused.Status==HistoryStatus::Complete&&unused.Events.size()==1,"protected unused sibling has no fabricated output");
    Check(TraceDescendants(1,{1042,2042},archive,false).Status==HistoryStatus::Denied,"reverse history remains authorized");
    Check(TraceDescendants(1,{99999,2042},archive,true).Status==HistoryStatus::Invalid,"exact item and event must match");
    auto missingParent=archive;missingParent[101].Parents[0].History=99001;
    Check(TraceDescendants(1,{1042,2042},missingParent,true).Status==HistoryStatus::Missing,"incomplete archive cannot claim absent downstream history");
    auto forged=archive;forged[102].Parents[0].Item=8001;
    Check(TraceDescendants(1,{1042,2042},forged,true).Status==HistoryStatus::Invalid,"mismatched event identity cannot misattribute custody");
    auto reversed=archive;std::reverse(reversed.begin(),reversed.end());
    Check(TraceDescendants(1,{1042,2042},reversed,true).Events==downstream.Events,"archive storage order does not alter history");
    transported.Sequence=100;
    Check(TraceOrigins(transported,archive,true).Status==HistoryStatus::Invalid,"history cannot point forward in time");
    auto duplicated=archive;duplicated[99]=duplicated[42];
    Check(TraceOrigins(artifact,duplicated,true).Status==HistoryStatus::Invalid,"duplicate canonical history rejected");
    auto missing=TraceOrigins(second,std::span<const ItemHistory>{archive.data(),20},true);
    Check(missing.Status==HistoryStatus::Missing,"missing data is not invented");
    auto corrupt=selection;corrupt[0]^=1;
    Check(!DecodeMemberSelection(corrupt,1,restoredChoice)&&restoredChoice==chosen,"corrupt selection rejected without overwrite");
    auto bad=stack;bad.Members[2]=bad.Members[3];
    Check(!ValidMemberStack(bad),"duplicate identity rejected");
    std::puts("PASS Quartermaster 100 individual twigs: handpicked and random lineage, persistence, protected members and stale replay");
}
