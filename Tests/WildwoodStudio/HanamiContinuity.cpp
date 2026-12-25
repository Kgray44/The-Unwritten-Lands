#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiContinuity.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiBlossomLedger.h"
#include <cassert>
#include <limits>
using namespace Unwritten::Hanami;
int main()
{
    OwnerBloomObservation spring{19,28,1,1,BloomMode::FixedSpringStudy,BloomPhase::Ripe,.9,.1,true,true};
    assert(Valid(spring)&&CanShed(spring));
    auto later=spring;later.Update=9;later.Season=2;
    assert(!CanAdmitNextSeason(spring,later,true));
    auto seasonal=spring;seasonal.Mode=BloomMode::NaturalSeasons;
    later.Mode=BloomMode::ExtendedBloom;
    assert(CanAdmitNextSeason(seasonal,later,true)&&!CanAdmitNextSeason(seasonal,later,false));
    auto wrong=later;wrong.World=20;assert(!CanAdmitNextSeason(seasonal,wrong,true));
    wrong=later;wrong.Update=1;assert(!CanAdmitNextSeason(seasonal,wrong,true));
    wrong=later;wrong.Phase=BloomPhase::Spent;assert(!CanShed(wrong));
    wrong=later;wrong.Wetness=.9;assert(!CanShed(wrong));
    wrong=later;wrong.Ripe=std::numeric_limits<double>::quiet_NaN();assert(!Valid(wrong));
    DepositContactObservation q{19,28,11,41,4,7,DepositDisturbanceKind::Foot,.1,0.,true,true,true,false};
    assert(Disturbance(q,19,28,4,7)==DepositDisposition::Lift);
    q.Wetness=.9;assert(Disturbance(q,19,28,4,7)==DepositDisposition::Hold);
    q.Cause=DepositDisturbanceKind::Water;q.ActualWaterContact=true;assert(Disturbance(q,19,28,4,7)==DepositDisposition::Afloat);
    assert(Disturbance(q,19,28,5,7)==DepositDisposition::Hold);
    assert(Disturbance(q,19,28,4,8)==DepositDisposition::Hold);
    q.ActualZephyrAccepted=false;assert(Disturbance(q,19,28,4,7)==DepositDisposition::Hold);
    q.ActualZephyrAccepted=true;q.ActualWaterContact=false;q.Cause=DepositDisturbanceKind::SharedAir;q.Wetness=.1;q.LocalAirMps=1.;
    assert(Disturbance(q,19,28,4,7)==DepositDisposition::Hold);
    q.LocalAirMps=2.;assert(Disturbance(q,19,28,4,7)==DepositDisposition::Lift);
    BlossomLedger L;const CohortKey key{99,1};PhysicalSource a{12,13,32,true,true,true,true,true};
    assert(!L.AdmitObserved(key,a,spring,nullptr,false,19,28));
    assert(L.AdmitObserved(key,a,spring,nullptr,true,19,28));
    assert(L.AdmitObserved(key,a,spring,nullptr,true,19,28)&&L.TotalCapacity()==32);
    auto fixedNext=spring;fixedNext.Season=2;fixedNext.Update=10;
    assert(!L.AdmitObserved({99,2},a,fixedNext,&spring,true,19,28));
    auto other=a;other.AppearanceIdentity=14;assert(!L.AdmitObserved(key,other,spring,nullptr,true,19,28));
    ShedOpportunity op{99,1,1,1,99,.6,.9,4.,.8,true,true,true,false};
    assert(!L.CommitObserved(key,op,wrong,true,19,28).Count);
    const auto grant=L.CommitObserved(key,op,spring,true,19,28);assert(grant.Count&&L.Balanced());
    assert(L.ContactOnce(grant.ReleaseId,ContactStage::Air,ContactStage::Ground,10,true));
    q.Event=grant.ReleaseId;q.Sequence=11;
    assert(L.DisturbGround(q,19,28,4,7)&&L.Count(ContactStage::Air)==grant.Count);
    assert(L.ContactOnce(grant.ReleaseId,ContactStage::Air,ContactStage::Ground,12,true));
    assert(!L.DisturbGround(q,19,28,4,7)); // delayed callback cannot lift again
    q.Sequence=13;q.TerrainRevision=5;
    assert(!L.DisturbGround(q,19,28,4,7)&&L.Count(ContactStage::Ground)==grant.Count);
    q.TerrainRevision=4;q.Cause=DepositDisturbanceKind::Water;q.ActualWaterContact=true;q.Wetness=.9;
    assert(L.DisturbGround(q,19,28,4,7)&&L.Count(ContactStage::Afloat)==grant.Count);
    assert(L.TotalReleased()==grant.Count&&L.Balanced());
    BlossomLedger S;assert(S.AdmitObserved(key,a,seasonal,nullptr,true,19,28));
    assert(S.AdmitObserved({99,2},a,later,&seasonal,true,19,28));
    auto third=later;third.Season=3;third.Update=10;
    assert(!S.AdmitObserved({99,3},a,third,&seasonal,true,19,28));
    S.Fell({99,2});assert(!S.AdmitObserved({99,3},a,third,&later,true,19,28));
    assert(S.TotalCapacity()==64&&S.Balanced());
}
