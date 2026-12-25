#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiBlossomLedger.h"
#include <cassert>
using namespace Unwritten::Hanami;
int main()
{
    BlossomLedger L;const CohortKey Key{132,2};PhysicalSource A{12,13,16,true,true,true,true,true};
    assert(L.Admit(Key,A)&&L.Admit(Key,A)&&L.TotalCapacity()==16&&L.TotalReleased()==0&&L.Balanced());
    auto Wrong=A;Wrong.Count=20;assert(!L.Admit(Key,Wrong));Wrong=A;Wrong.ActualInheritedVelocity=false;assert(!L.Admit({133,2},Wrong));
    ShedOpportunity S{132,2,3,1,999,.9,.1,4.,.8,true,true,true,false};
    assert(!L.Commit(Key,S,false).Count);const auto G=L.Commit(Key,S,true);assert(G.Count&&G.Count<=16&&L.TotalReleased()==G.Count&&L.Balanced());assert(!L.Commit(Key,S,true).Count);
    assert(!L.ContactOnce(G.ReleaseId,ContactStage::Ground,ContactStage::Air,2,true));
    assert(L.ContactOnce(G.ReleaseId,ContactStage::Air,ContactStage::Ground,1,true)&&!L.ContactOnce(G.ReleaseId,ContactStage::Air,ContactStage::Ground,1,true));
    assert(L.ContactOnce(G.ReleaseId,ContactStage::Ground,ContactStage::Air,2,true));
    assert(L.ContactOnce(G.ReleaseId,ContactStage::Air,ContactStage::Afloat,3,true));
    L.Fell(Key);++S.Ordinal;assert(!L.Commit(Key,S,true).Count);
    assert(L.ContactOnce(G.ReleaseId,ContactStage::Afloat,ContactStage::Retired,4,true));
    assert(!L.ContactOnce(G.ReleaseId,ContactStage::Retired,ContactStage::Air,5,true)&&L.Balanced());
}
