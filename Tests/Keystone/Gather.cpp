// Optional combined-source check. No branch-only dependency in the main target.
#include "Samples.h"
#include "Quartermaster/NaturalTwigPickup.h"
#include "Compass/Units.h"
#include <memory>

using namespace Samples;
namespace Q=Quartermaster;

static void CompareCompass()
{
    using namespace Compass::Units;
    static_assert(Compass::Units::Inch*1e6==Keystone::Inch);
    for (int i=0; i<100; ++i)
    {
        for (const auto unit : {"mm","m","in"})
        {
            const auto shown=Convert(20,"mm",unit);
            KS_REQUIRE(shown && std::abs(*Convert(*shown,unit,"mm")-20)<1e-12);
            QuantityEdit focus{"mm",unit,20,"25/32 in",false};
            KS_REQUIRE(focus.Interpret()==20);
            focus.Changed=true;
            KS_REQUIRE(std::abs(*focus.Interpret()-19.84375)<1e-12);
            focus.Buffer="25/0 in";
            KS_REQUIRE(!focus.Interpret());
        }
    }
    KS_REQUIRE(!Convert(20,"kg","mm"));
    std::puts("PASS Compass #135: unchanged 20 mm, intentional 25/32 in = 19.84375 mm, invalid fraction refused");
}

int main()
{
    CompareCompass();
    Q::NaturalSourceContext context;
    context.Guid={1,2,3,4}; context.DomainWorld=70;
    context.Recipe={-31,std::bit_cast<std::uint32_t>(512.f),std::bit_cast<std::uint32_t>(84.f),8,2,1};
    context.TerrainDigest=3; context.GeneratorRevision=4; context.Producer=5; context.GeneratorDigest=6;
    const Q::NaturalSourceKey first{context,{100,200,2}}, second{context,{100,200,3}};
    const std::array roster{second,first}, reversed{first,second};
    Q::NaturalSourceRegistry registry,reloaded;
    const Q::NaturalSourceGrant grant{900,1000,4};
    KS_REQUIRE(Q::BuildNaturalSourceRegistry(context,grant,roster,{},true,registry)==Q::NaturalSourceRegistryResult::Applied);
    const auto page=Q::EncodeNaturalSourceRegistry(registry);
    KS_REQUIRE(Q::DecodeNaturalSourceRegistry(page,context,grant,reversed,{},true,reloaded) && registry==reloaded);
    // Synthetic dry-reference observations from the owner fixture. Neither
    // 500 kg/m3 nor the measured volume is a game-wide property of oak.
    const Q::TwigMaterialSpec spec{NaturalTwig.Code,NaturalTwig.Revision,22,23,500,
        Q::TwigDensityBasis::OvenDrySameReferenceVolume};
    auto inventory=std::make_unique<Q::WorldGatherInventory>();
    KS_REQUIRE(Q::BeginWorldGatherInventory(70,90,{70,80,4,20,0},{},*inventory));
    const auto pick=[&](const TwigSurvey& survey,const Q::NaturalSourceKey& key,Key index,std::int64_t ppm) {
        const auto observation=Exposure(survey,ppm);
        const auto sample=ReadTwig(survey,observation);
        KS_REQUIRE(sample);
        const auto ids=Q::ResolveNaturalSource(reloaded,key,true);
        KS_REQUIRE(ids.SourceId==survey.Source && ids.ItemId==survey.Item && key.Identity.Parent==sample->ParentTree);
        const Q::TwigGeometry shape{key,ids.SourceId,ids.ItemId,30,31,32+index,33,20,21,23,200,20,40000,950000,
            Q::TwigVolumeMethod::MeasuredDryReferenceSolid};
        const Q::TwigMaterialExpectation expected{key,ids.SourceId,ids.ItemId,30,31,32+index,33,1,120};
        const Q::NaturalTwigTarget target{key,ids.SourceId,ids.ItemId,30,31,444+index,45,90+index};
        const Q::NaturalTwigHit hit{target,9,500,true,true,true};
        const Q::GatherTwigIntent intent{70,90+index,80,4+index,ids.SourceId,ids.ItemId,1012+index,1+index,9,73+index};
        auto candidate=std::make_unique<Q::WorldGatherInventory>();
        Q::NaturalTwigPickupPrepared prepared;
        const auto prepare=[&](bool species) {
            return Q::PrepareNaturalTwigPickup(*inventory,reloaded,spec,shape,observation,expected,target,hit,9,500,
                intent,{true,true,true,true,true,species,true},*candidate,prepared);
        };
        KS_REQUIRE(prepare(false)==Q::NaturalTwigPickupStatus::Denied && !candidate->World);
        KS_REQUIRE(prepare(true)==Q::NaturalTwigPickupStatus::Prepared);
        const auto& evidence=prepared.Material;
        KS_REQUIRE(evidence.Geometry.ShapeRevision==sample->Revision &&
            evidence.Geometry.MaxDiameterMm*1000==static_cast<Key>(sample->Dimensions.Width) &&
            evidence.WetMilligrams==sample->Weight.TotalMg());
        inventory.swap(candidate); // isolated owner image, never live publication
        KS_REQUIRE(prepare(true)==Q::NaturalTwigPickupStatus::AlreadyRetired);
        return *sample;
    };
    const auto a=pick(Rain,first,0,470000);
    const auto b=pick(Shelter,second,1,100000);
    const auto bytes=Q::EncodeWorldGatherInventory(*inventory);
    auto restored=std::make_unique<Q::WorldGatherInventory>();
    KS_REQUIRE(Q::DecodeWorldGatherInventory(bytes,70,*restored) && *inventory==*restored);
    const auto view=Q::ReadWorldGather(*restored);
    KS_REQUIRE(view.Valid && view.Count==2 && view.Stack.Count==2);
    const auto wet=Q::ReadWorldGatherCommittedEvidence(*restored,{70,80,9,73,1000},true);
    const auto dry=Q::ReadWorldGatherCommittedEvidence(*restored,{70,80,9,74,1002},true);
    KS_REQUIRE(MatchReceipt(a,view.Stack,wet,73)==Check::Ready && wet.History==Gathered(a,1012,1));
    KS_REQUIRE(MatchReceipt(b,view.Stack,dry,74)==Check::Ready && dry.History==Gathered(b,1013,2));
    KS_REQUIRE(MatchReceipt(a,view.Stack,dry,74)==Check::Stale);
    auto changed=wet; --changed.WaterMilligrams;
    KS_REQUIRE(MatchReceipt(a,view.Stack,changed,73)==Check::BadMass);
    const std::span<const Q::ItemHistory> archive{view.Archive.data(),view.Count};
    const auto proposal=ShapeTiller(view.Stack,archive,a);
    KS_REQUIRE(proposal.Status==Q::PackResult::Ready && proposal.History.Parents[0]==wet.Ref);
    KS_REQUIRE(proposal.Remaining[0].Count==1 && proposal.Remaining[0].Members[0].Ref==dry.Ref);
    KS_REQUIRE(CheckProduct(a,wet.History,Finished,proposal.History,ModelRecipe,Shavings)==Check::Ready);
    const auto trace=Q::TraceOrigins(proposal.History,archive,true);
    KS_REQUIRE(trace.Status==Q::HistoryStatus::Complete && trace.Count==1 && trace.Origins[0]==wet.History);
    auto reserved=view.Stack; reserved.Members[0].Reserved=true;
    KS_REQUIRE(ShapeTiller(reserved,archive,a).Status!=Q::PackResult::Ready);
    KS_REQUIRE(Q::EncodeWorldGatherInventory(*restored)==bytes);
    std::puts("PASS restored pickup 73 -> Artisan tiller 1100, 74 untouched, reserved 1001 refused");
    std::puts("PASS source registry reordered, pickup 73/74, retired once, both exact mass receipts restored; -1 mg refused");
}
