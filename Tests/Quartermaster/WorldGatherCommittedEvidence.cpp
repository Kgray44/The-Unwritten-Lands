#include "../../Source/UnwrittenLands/Quartermaster/WorldGatherInventory.h"
#include <cassert>
using namespace Quartermaster;
int main(){
    MemberStack Base{1,20,4,70,1};Base.Members[0]={{100,1000}};
    const ItemHistory Old{1,1000,100,70,1,3000,4000,9,HistoryKind::Gathered};
    std::array<ItemHistory,1> Archive{Old};WorldGatherInventory S;
    assert(BeginWorldGatherInventory(1,90,Base,Archive,S));
    GroundTwigObservation Source{1,90,7001,4003,3003,70,1000,250,190,900000,true,true,true,true};
    GatherTwigIntent I{1,90,20,4,7001,103,1003,2,9,73};GatherTwigAccess Access{true,true,true};
    WorldGatherEvidenceKey Key{1,20,9,73,7001};
    using E=WorldGatherEvidenceStatus;
    assert(ReadWorldGatherCommittedEvidence(S,Key,true).Status==E::Missing);
    assert(CommitWorldGather(S,Source,I,Access)==WorldGatherResult::Applied);
    const auto A=ReadWorldGatherCommittedEvidence(S,Key,true);
    assert(A.Status==E::Ready&&A.DomainSourceRetired&&A.Ref==(ItemRef{103,1003})&&A.History.NaturalSource==4003&&A.History.Context==7001);
    assert(A.WorldBefore==90&&A.WorldAfter==91&&A.StackBefore==4&&A.StackAfter==5&&A.MembersBefore==1&&A.MembersAfter==2&&A.CurrentMembers==2);
    assert(A.DryMilligrams==1000&&A.WaterMilligrams==250&&A.LengthMillimetres==190&&A.ConditionPpm==900000);
    assert(!(A.History.Facts.Known&KnownMass)&&A.History.Facts.MoisturePpm==250000);
    assert(ReadWorldGatherCommittedEvidence(S,Key,false).Status==E::Denied);
    assert(ReadWorldGatherCommittedEvidence(S,{1,20,8,73,7001},true).Status==E::Missing);
    assert(ReadWorldGatherCommittedEvidence(S,{1,20,9,73,7002},true).Status==E::Missing);
    assert(ReadWorldGatherCommittedEvidence(S,{2,20,9,73,7001},true).Status==E::Invalid);
    assert(ReadWorldGatherCommittedEvidence(S,{1,21,9,73,7001},true).Status==E::Invalid);
    auto Next=Source;Next.Revision=91;Next.Object=7002;
    auto J=I;J.WorldRevision=91;J.StackRevision=5;J.Source=7002;J.Item=104;J.History=1004;J.Sequence=3;J.Transaction=74;
    assert(CommitWorldGather(S,Next,J,Access)==WorldGatherResult::Applied);
    const auto Neighbour=ReadWorldGatherCommittedEvidence(S,{1,20,9,74,7002},true);
    assert(Neighbour.Status==E::Ready&&Neighbour.Ref==(ItemRef{104,1004})&&Neighbour.MembersBefore==2&&Neighbour.MembersAfter==3);
    assert(ReadWorldGatherCommittedEvidence(S,{1,20,9,74,7001},true).Status==E::Missing);
    assert(ReadWorldGatherCommittedEvidence(S,{1,20,9,73,7002},true).Status==E::Missing);
    auto Stale=I;Stale.Transaction=75;Stale.Source=7003;Stale.Item=105;Stale.History=1005;Stale.Sequence=4;
    auto Uncommitted=Source;Uncommitted.Object=7003;
    assert(CommitWorldGather(S,Uncommitted,Stale,Access)==WorldGatherResult::Stale);
    assert(ReadWorldGatherCommittedEvidence(S,{1,20,9,75,7003},true).Status==E::Missing);

    const auto B=ReadWorldGatherCommittedEvidence(S,Key,true);
    assert(B.Status==E::Ready&&B.Ref==A.Ref&&B.History==A.History&&B.MembersAfter==A.MembersAfter&&B.CurrentMembers==3);
    const auto Encoded=EncodeWorldGatherInventory(S);WorldGatherInventory Restored;
    assert(DecodeWorldGatherInventory(Encoded,1,Restored));
    const auto C=ReadWorldGatherCommittedEvidence(Restored,Key,true);
    assert(C.Status==E::Ready&&C.Ref==A.Ref&&C.History==A.History&&C.Key.Transaction==73&&C.DryMilligrams==1000&&C.WaterMilligrams==250);
    assert(CommitWorldGather(Restored,Source,I,Access)==WorldGatherResult::Replay);
    assert(ReadWorldGatherCommittedEvidence(Restored,Key,true).CurrentMembers==3);
    Restored.Receipts[1].Intent.History=1003;
    const auto Invalid=ReadWorldGatherCommittedEvidence(Restored,Key,true);
    assert(Invalid.Status==E::Invalid&&!Invalid.DomainSourceRetired&&!Invalid.Ref.Item&&!Invalid.Ref.History&&!Invalid.Key.Transaction);
}
