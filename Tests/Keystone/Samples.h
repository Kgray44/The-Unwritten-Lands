#pragma once
#include "Keystone/Adapters.h"
#include "Artisan/IndividualRecipe.h"
#include "Quartermaster/InstallationReceipt.h"
#include <cstdio>
#include <cstdlib>

#define KS_REQUIRE(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr,"%s:%d failed %s\n",__FILE__,__LINE__,#__VA_ARGS__); std::exit(1); \
} } while (false)

namespace Samples
{
using namespace Keystone;

// Synthetic observations only. Same identities as the NaturalTwigPickup
// owner trial. Two unthinned ordinals of parent 100, event 200.
inline constexpr TwigSurvey Rain{70,100,1000,1001,31,1,Oak,{200000,20000,20000,8000,50},NaturalTwig,Grade::Model};
inline constexpr TwigSurvey Shelter{70,100,1002,1003,31,1,Oak,{200000,20000,20000,8000,50},NaturalTwig,Grade::Model};

inline QM::MoistureState Exposure(const TwigSurvey& tree, std::int64_t ppm)
{
    const QM::MoistureState initial{tree.World,tree.Item,0,100,20,ppm};
    const QM::MoistureInterval interval{tree.World,tree.Item,0,100,120,ppm,20,ppm,20};
    const auto plan=QM::AdvanceMoisture(initial,interval,true);
    KS_REQUIRE(plan.Status==QM::MoistureResult::Applied);
    return plan.State;
}

inline QM::ItemHistory Gathered(const Specimen& s, Key history, Key sequence)
{
    QM::ItemHistory h{s.World,history,s.Item,s.Binding.Code,sequence,45,s.ParentTree,9,QM::HistoryKind::Gathered};
    h.Context=s.Source;
    h.Facts={QM::KnownLength|QM::KnownMoisture|QM::KnownCondition,0,
        static_cast<Key>(s.Dimensions.Length/1000),s.Weight.MoisturePpm,950000};
    if (s.Weight.TotalMg()%1000==0)
    {
        h.Facts.Known|=QM::KnownMass;
        h.Facts.MassGrams=s.Weight.TotalMg()/1000;
    }
    return h;
}

inline constexpr Specimen Finished{70,100,1000,1100,1,ModelTiller,Oak,Grade::Model,
    {160000,12000,12000,6000,50},{8000,3760,470000}};
inline constexpr Removed Shavings{12000,5640};
inline constexpr Key ModelRecipe=621;

inline Artisan::IndividualRecipePlan ShapeTiller(const QM::MemberStack& stack,
    std::span<const QM::ItemHistory> archive, const Specimen& twig)
{
    const auto selection=QM::PickMembers(stack,{&twig.Item,1},true);
    const Artisan::RecipeSpec recipe{70,ModelRecipe,ModelTiller.Code,1,{{{NaturalTwig.Code,1}}}};
    const std::array inputs{Artisan::CraftStackInput{&stack,selection,true}};
    return Artisan::PlanIndividualRecipe(recipe,{70,1101,1100,3,45,9},inputs,archive,{true,true,true,true,true});
}

// Willowbend, one repair. These are external fixture inputs, not stock grants.
inline constexpr Artisan::Billet Log{91,95,1,3780,80,80,11200,250000,true,{},2800};
inline constexpr Specimen Prepared{91,0,1020,100,1,MillStock,Oak,Grade::MillSurveyed,
    {3240000,80000,80000,0,50},{9600000,2400000,250000}};
inline constexpr Specimen Offcut{91,0,1020,103,1,MillStock,Oak,Grade::MillSurveyed,
    {486000,80000,80000,0,50},{1440000,360000,250000}};
inline constexpr Removed Loss{160000,40000};
inline constexpr Specimen LooseStone{91,0,1021,96,1,MillStone,Stone,Grade::Unknown,
    {120000,70000,45000,0,500},{850000,0,0}};

inline QM::ItemHistory Origin()
{
    QM::ItemHistory h{91,1000,95,69,1,14,1020,7,QM::HistoryKind::Gathered};
    h.Facts={QM::KnownMass|QM::KnownLength|QM::KnownMoisture|QM::KnownCondition,14000,3780,250000,930000};
    return h;
}

inline QM::ItemHistory Sawn(const Specimen& s, Key history)
{
    QM::ItemHistory h{91,history,s.Item,70,2,14,0,7,QM::HistoryKind::Crafted,1};
    h.Context=620;
    h.Parents[0]={95,1000};
    h.Facts={QM::KnownMass|QM::KnownLength|QM::KnownMoisture|QM::KnownCondition,
        s.Weight.TotalMg()/1000,static_cast<Key>(s.Dimensions.Length/1000),250000,930000};
    return h;
}
}
