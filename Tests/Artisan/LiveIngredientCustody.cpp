#include "../../Source/UnwrittenLands/Artisan/IndividualRecipeReceipt.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
using namespace Quartermaster;
static void Check(bool Value,const char* Why)
{
    if(!Value){std::fprintf(stderr,"FAIL %s\n",Why);std::exit(1);}
}
static std::unique_ptr<IndividualRecipePlan> Craft(const MemberStack& Stock,ItemRef Ref,
    std::span<const ItemHistory> Archive,CraftIdentity Identity)
{
    const RecipeSpec R{1,50,80,1,{{{Stock.Material,1}}}};
    const std::array In{CraftStackInput{&Stock,PickMembers(Stock,{&Ref.Item,1},true),true}};
    return std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(
        PlanIndividualRecipe(R,Identity,In,Archive,{true,true,true,true,true})));
}
static void Refused(const IndividualRecipePlan& P,PackResult Status,const char* Why)
{
    Check(P.Status==Status,Why);
    const auto Empty=std::make_unique<IndividualRecipePlan>();
    Check(P.Count==0&&P.Remaining==Empty->Remaining&&P.History==ItemHistory{},"failure leaked partial recipe plan");
}
int main()
{
    const std::array<ItemHistory,2> Raw{{
        {1,1000,10,70,1,51,61,9,HistoryKind::Gathered},
        {1,1001,11,70,2,51,62,9,HistoryKind::Gathered}}};
    MemberStack Loose{1,20,1,70,2};Loose.Members[0]={{10,1000}};Loose.Members[1]={{11,1001}};
    const auto Before=Loose;
    const auto First=Craft(Loose,{10,1000},Raw,{1,2000,100,3,51,9});
    Check(First->Status==PackResult::Ready&&First->Remaining[0].Count==1,"ordinary craft from unspent natural twig");
    std::vector<ItemHistory> Archive(Raw.begin(),Raw.end());Archive.push_back(First->History);
    Refused(*Craft(Loose,{10,1000},Archive,{1,2001,101,4,51,9}),PackResult::Stale,
            "old saved pack cannot craft a previously consumed twig into a second basket");
    Check(Loose==Before,"refusal must preserve original snapshot");
    const auto Second=Craft(First->Remaining[0],{11,1001},Archive,{1,2001,101,4,51,9});
    Check(Second->Status==PackResult::Ready&&Second->Remaining[0].Count==0,"unused sibling still crafts");
    std::reverse(Archive.begin(),Archive.end());
    Refused(*Craft(Loose,{10,1000},Archive,{1,2001,101,4,51,9}),PackResult::Stale,"archive order doesn't change custody");

    ItemHistory Moved{1,1002,10,70,3,52,0,9,HistoryKind::Transferred,1,{{{10,1000}}}};
    Archive.assign(Raw.begin(),Raw.end());Archive.push_back(Moved);
    Refused(*Craft(Loose,{10,1000},Archive,{1,2000,100,4,51,9}),PackResult::Stale,
            "old holder image cannot craft after transfer");
    Loose.Members[0].Ref={10,1002};
    Check(Craft(Loose,{10,1002},Archive,{1,2000,100,4,52,9})->Status==PackResult::Ready,
          "fresh transferred member remains usable at a permitted local bench");
    ItemHistory Installed{1,1003,10,70,4,52,0,9,HistoryKind::Installed,1,{{{10,1002}}},{},77};
    Check(ValidItemHistory(Installed),"valid installed history fixture");
    Archive.push_back(Installed);
    Loose.Members[0].Ref={10,1003};
    Refused(*Craft(Loose,{10,1003},Archive,{1,2000,100,5,52,9}),PackResult::Stale,
            "installed material cannot appear as a loose ingredient");
    ItemHistory Removed{1,1004,10,70,5,52,0,9,HistoryKind::Removed,1,{{{10,1003}}},{},77};
    Archive.push_back(Removed);Loose.Members[0].Ref={10,1004};
    Check(Craft(Loose,{10,1004},Archive,{1,2000,100,6,52,9})->Status==PackResult::Ready,
          "retrieved installed material can now be crafted exactly once");
    // A different world's same local item number cannot retire this item.
    Archive.assign(Raw.begin(),Raw.end());Loose=Before;
    auto Foreign=First->History;Foreign.World=2;
    Archive.push_back(Foreign);
    Check(Craft(Loose,{10,1000},Archive,{1,2001,101,4,51,9})->Status==PackResult::Ready,
          "another world's unrelated descendant does not retire a local item");
    Archive.back()=First->History;Archive.back().Parents[0].Item=999;
    Refused(*Craft(Loose,{10,1000},Archive,{1,2001,101,4,51,9}),PackResult::Invalid,
            "parent reference with mismatched identity is invalid");
    // Simulate a browser-backed stack image and an archive collected at a
    // newer generation: a later ingredient validation fails after an earlier
    // eligible input has already been provisionally removed by the planner.
    MemberStack Fiber{1,21,1,71,1};Fiber.Members[0]={{12,1005}};
    ItemHistory FiberRoot{1,1005,12,71,1,51,63,9,HistoryKind::Gathered};
    const auto FiberBefore=Fiber;
    const auto OldFiberOutput=Craft(Fiber,{12,1005},{&FiberRoot,1},{1,2010,110,3,51,9});
    Check(OldFiberOutput->Status==PackResult::Ready,"original fiber craft accepted");
    Archive.assign(Raw.begin(),Raw.end());Archive.push_back(FiberRoot);Archive.push_back(OldFiberOutput->History);
    const RecipeSpec Weave{1,51,80,2,{{{70,1},{71,1}}}};
    const std::uint64_t TwigId=10,FiberId=12;
    const std::array Inputs{CraftStackInput{&Loose,PickMembers(Loose,{&TwigId,1},true),true},
        CraftStackInput{&Fiber,PickMembers(Fiber,{&FiberId,1},true),true}};
    const auto Mixed=std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(
        PlanIndividualRecipe(Weave,{1,2020,111,4,51,9},Inputs,Archive,{true,true,true,true,true})));
    Refused(*Mixed,PackResult::Stale,"mixed recipe refuses spent fiber after provisional twig debit");
    Check(Loose==Before&&Fiber==FiberBefore,"mixed refused recipe preserves both physical stocks");
    std::puts("PASS Artisan live ingredient custody: duplicate craft/transfer/installation refused; sibling, current custody and recovered piece accepted; world isolation, malformed edge and mixed recipe atomicity");
}
