#include "../../Source/UnwrittenLands/Quartermaster/WorldGatherProposal.h"
#include <cassert>
using namespace Quartermaster;
int main()
{
    MemberStack Before{1,20,4,70,1}; Before.Members[0]={{100,1000}};
    const ItemHistory Old{1,1000,100,70,1,3000,4000,9,HistoryKind::Gathered};
    std::array<ItemHistory,1> Archive{Old};
    GroundTwigObservation Source;
    Source.World=1;Source.Revision=90;Source.Object=7001;Source.Tree=4003;Source.Place=3003;Source.Material=70;
    Source.DryMilligrams=1000;Source.WaterMilligrams=250;Source.LengthMillimetres=190;Source.ConditionPpm=900000;
    Source.Present=Source.FallenOak=Source.WetHabitat=Source.ContactVerified=true;
    GatherTwigIntent Intent{1,90,20,4,7001,103,1003,2,9,73};
    GatherTwigAccess Access{true,true,true};
    const auto P=PlanGroundTwigGather(Before,Archive,Source,Intent,Access);
    assert(P.Status==PackResult::Ready&&P.Inventory.Count==2&&P.Inventory.Revision==5);
    assert(P.Inventory.Members[0]==Before.Members[0]&&P.Inventory.Members[1].Ref==(ItemRef{103,1003}));
    assert(P.History.NaturalSource==4003&&P.History.Context==7001&&P.History.Actor==9);
    assert(P.SourceAfter.Present==false&&P.SourceAfter.Revision==91);
    assert(P.History.Facts.MoisturePpm==250000&&P.DryMilligrams==1000&&P.WaterMilligrams==250);
    assert(!(P.History.Facts.Known&KnownMass)); // 1.25 grams cannot honestly be represented in integer grams.
    auto Bad=Intent;Bad.WorldRevision=89;
    assert(PlanGroundTwigGather(Before,Archive,Source,Bad,Access).Status==PackResult::Stale);
    Bad=Intent;Bad.Item=100;assert(PlanGroundTwigGather(Before,Archive,Source,Bad,Access).Status!=PackResult::Ready);
    Bad=Intent;Bad.History=1000;assert(PlanGroundTwigGather(Before,Archive,Source,Bad,Access).Status!=PackResult::Ready);
    auto Gone=Source;Gone.Present=false;
    assert(PlanGroundTwigGather(Before,Archive,Gone,Intent,Access).Status!=PackResult::Ready);
    auto Dry=Source;Dry.WetHabitat=false;
    assert(PlanGroundTwigGather(Before,Archive,Dry,Intent,Access).Status!=PackResult::Ready);
    auto Unreachable=Access;Unreachable.InReach=false;
    const auto Denied=PlanGroundTwigGather(Before,Archive,Source,Intent,Unreachable);
    assert(Denied.Status==PackResult::Denied&&Denied.Inventory==Before&&Denied.SourceAfter==Source);
    std::array<ItemHistory,1> Used{Old};Used[0].Context=Source.Object;
    assert(PlanGroundTwigGather(Before,Used,Source,Intent,Access).Status!=PackResult::Ready);
    return 0;
}
