#include "Samples.h"
#include "Integration/MaterialPractice.h"
#include "Verdant/Arbor/Stand.h"
#include <limits>

using namespace Samples;
namespace Q=Quartermaster;

static void Registry()
{
    auto duplicate=Aliases;
    duplicate[1].From=duplicate[0].From;
    KS_REQUIRE(Resolve(NaturalTwig,duplicate).Status==Resolution::Duplicate);
    const std::array left{Alias{NaturalTwig,Twig}}, right{Alias{NaturalTwig,Beam}};
    KS_REQUIRE(Validate(Definitions,left)==Resolution::Ready && Validate(Definitions,right)==Resolution::Ready);
    const std::array both{left[0],right[0]};
    KS_REQUIRE(Validate(Definitions,both)==Resolution::Duplicate);
    KS_REQUIRE(Resolve(NaturalTwig,right).Status==Resolution::BadTarget);
    KS_REQUIRE(ReviewProposal({"object.wood.sprig",1},Twig)==Resolution::Review);
    auto definitions=Definitions;
    definitions.back()=Twig;
    KS_REQUIRE(Validate(definitions,Aliases)==Resolution::Duplicate);
    auto missing=MillStock;
    missing.Revision=0;
    KS_REQUIRE(Resolve(missing).Status==Resolution::MissingRevision);
    auto ambiguous=MillStock;
    ambiguous.Owner=Domain::Unknown;
    const auto held=Resolve(ambiguous);
    KS_REQUIRE(held.Status==Resolution::Unknown && held.Original==ambiguous && held.Form.Id.empty());
    KS_REQUIRE(Resolve(MillStock).Form==Beam && Resolve(PracticeTwig).Form==Twig);
    KS_REQUIRE(MillStock.Code==PracticeTwig.Code);
    const FMaterialPracticeState practice;
    const auto* h=practice.HistoryFor(practice.SelectedMember()->Ref);
    KS_REQUIRE(h && h->Material==PracticeTwig.Code && h->NaturalSource==4042);
    auto old=Q::EncodeItemHistory(*h);
    old[3]='1'; // v1 has no Context
    Q::ItemHistory recovered;
    KS_REQUIRE(Q::DecodeItemHistory({old.data(),Q::LegacyItemHistoryBytes},1,recovered));
    KS_REQUIRE(recovered==*h && Q::EncodeItemHistory(recovered)==Q::EncodeItemHistory(*h));
    // A label, an old practice code or a known spruce cannot qualify oak.
    const auto& spruce=Verdant::Arbor::Stand::Forms[0];
    auto tree=Rain;
    tree.Species={spruce.Species,1};
    KS_REQUIRE(!ReadTwig(tree,Exposure(tree,470000)));
    tree=Rain; tree.Definition=PracticeTwig;
    KS_REQUIRE(!ReadTwig(tree,Exposure(tree,470000)));
    std::puts("PASS registry: duplicated aliases rejected, practice 70 and Willowbend 70 isolated, v1 recovered");
}

static void Units()
{
    KS_REQUIRE(ReadLength(20,Unit::Millimetres)==20000 && ReadLength(.02,Unit::Metres)==20000);
    KS_REQUIRE(Display(20000,Unit::Millimetres)->Text=="20 mm");
    KS_REQUIRE(Display(20000,Unit::Metres)->Text=="0.02 m");
    KS_REQUIRE(Display(20000,Unit::Inches)->Text=="~25/32 in");
    KS_REQUIRE(Display(38100,Unit::Inches)->Text=="1 1/2 in");
    KS_REQUIRE(ReadLength(1.5,Unit::Inches)==38100);
    // 19.84375 mm is inspectable but cannot be silently stored on the um grid.
    KS_REQUIRE((25./32)*Inch==19843.75 && !ReadLength(25./32,Unit::Inches));
    for (double bad : {0.,-1.,1e100,std::numeric_limits<double>::infinity(),
                        -std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        KS_REQUIRE(!ReadLength(bad,Unit::Metres));
    KS_REQUIRE(!Display(0,Unit::Inches) && !Display(MaxLength+1,Unit::Metres));
    KS_REQUIRE(Compare(20000,0,20000,100)==Fit::Within);
    KS_REQUIRE(Compare(19844,0,20000,100)==Fit::Outside);
}

static void Twigs()
{
    const auto wet=Exposure(Rain,470000), dry=Exposure(Shelter,100000);
    const auto a=ReadTwig(Rain,wet), b=ReadTwig(Shelter,dry);
    KS_REQUIRE(a && b && a->Weight==Mass{20000,9400,470000} && b->Weight==Mass{20000,2000,100000});
    KS_REQUIRE(a->Item!=b->Item && a->Source!=b->Source && a->ParentTree==b->ParentTree);
    KS_REQUIRE(a->Dimensions==b->Dimensions && a->Binding==b->Binding && a->Material==b->Material);
    KS_REQUIRE(a->Weight.Kilograms()==.0294 && b->Weight.Kilograms()==.022);
    KS_REQUIRE(!ReadTwig(Rain,dry));
    auto bad=wet; bad.Ppm=2000001;
    KS_REQUIRE(!Weigh(bad));
    KS_REQUIRE(!Weigh({70,1001,0,0,1,1}));
    const Q::MoistureInterval interval{70,1001,1,120,720,100000,20,100000,20};
    const auto rack=Q::AdvanceMoisture(wet,interval,true);
    KS_REQUIRE(rack.Status==Q::MoistureResult::Applied && Weigh(rack.State)==b->Weight);
    KS_REQUIRE(!ReadTwig(Rain,rack.State));
    auto later=Rain; ++later.MoistureRevision;
    const auto dried=ReadTwig(later,rack.State);
    KS_REQUIRE(dried && dried->Item==a->Item && dried->Dimensions==a->Dimensions);
    KS_REQUIRE(a->Weight.TotalMg()-dried->Weight.TotalMg()==7400);
    KS_REQUIRE(Q::AdvanceMoisture(rack.State,interval,true).Status==Q::MoistureResult::Replay);

    const std::array history{Gathered(*a,1012,1),Gathered(*b,1013,2)};
    Q::MemberStack stack{70,80,6,20,2};
    stack.Members[0]={{1001,1012}}; stack.Members[1]={{1003,1013}};
    KS_REQUIRE(MatchGather(*a,stack,{1001,1012},history[0])==Check::Ready);
    KS_REQUIRE(MatchGather(*b,stack,{1003,1013},history[1])==Check::Ready);
    auto wrong=history[0]; ++wrong.Context;
    KS_REQUIRE(MatchGather(*a,stack,{1001,1012},wrong)==Check::WrongParent);
    wrong=history[0]; wrong.Facts.Known|=Q::KnownMass; wrong.Facts.MassGrams=29;
    KS_REQUIRE(CheckInventory(*a,wrong)==Check::InconsistentHistory);
    const auto choice=Q::PickMembers(stack,{&a->Item,1},true);
    KS_REQUIRE(Q::WetMass(wet)==29 && !(history[0].Facts.Known&Q::KnownMass));
    KS_REQUIRE(Q::WetMass(dry)==22 && history[1].Facts.MassGrams==22);
    const Artisan::RecipeSpec recipe{70,ModelRecipe,ModelTiller.Code,1,{{{NaturalTwig.Code,1}}}};
    const std::array inputs{Artisan::CraftStackInput{&stack,choice,true}};
    const auto proposal=Artisan::PlanIndividualRecipe(recipe,{70,1101,1100,3,45,9},inputs,history,{true,true,true,true,true});
    KS_REQUIRE(proposal.Status==Q::PackResult::Ready && proposal.Remaining[0].Count==1);
    KS_REQUIRE(proposal.Remaining[0].Members[0]==stack.Members[1]);
    const auto& tiller=proposal.History;
    KS_REQUIRE(CheckProduct(*a,history[0],Finished,tiller,ModelRecipe,Shavings)==Check::Ready);
    KS_REQUIRE(CheckProduct(*a,history[0],Finished,tiller,ModelRecipe,{12000,5639})==Check::Unbalanced);
    KS_REQUIRE(CheckProduct(*b,history[1],Finished,tiller,ModelRecipe,Shavings)==Check::WrongParent);
    KS_REQUIRE(CheckFit(Finished,1,ModelJoint)==Fit::Within);
    Q::MemberStack model{70,82,1,ModelTiller.Code,1};
    model.Members[0]={{tiller.Item,tiller.History}};
    const Q::InstallationAccess access{true,true,true,true};
    const auto install=[&](const auto& stock,const auto& assembly,const auto& item,Key next) {
        return Q::InstallMember(stock,assembly,Q::PickMembers(stock,{&item.Item,1},true),item,
            {70,83,assembly.Revision,stock.Revision,1,next,next-1098,45,9},access);
    };
    const auto first=install(model,Q::InstalledSet{70,83,1},tiller,1102);
    KS_REQUIRE(first.Status==Q::PackResult::Ready);
    const auto back=Q::RemoveMember(first.Stack,first.Assembly,first.Event,{70,83,2,2,1,1103,5,45,9},access);
    KS_REQUIRE(back.Status==Q::PackResult::Ready);
    const auto again=install(back.Stack,back.Assembly,back.Event,1104);
    KS_REQUIRE(again.Status==Q::PackResult::Ready && again.Event.Item==1100);
    const std::array archive{history[0],tiller,first.Event,back.Event};
    const auto trace=Q::TraceOrigins(again.Event,archive,true);
    KS_REQUIRE(trace.Status==Q::HistoryStatus::Complete && trace.Origins.size()==1 && trace.Origins[0]==history[0]);
    std::puts("PASS tree 100: wet 29400 mg, control 22000 mg, lost 7400 mg once; tiller 1100 11760 mg + 17640 mg removed; refit traced to 1001");
}

int main()
{
    Registry();
    Units();
    Twigs();
}
