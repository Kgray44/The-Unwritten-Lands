#include "../../Source/UnwrittenLands/Quartermaster/NaturalTwigPickup.h"
#include <cassert>
#include <memory>
using namespace Quartermaster;
int main(){
    NaturalSourceContext C;
    C.Guid={1,2,3,4};C.DomainWorld=70;C.Recipe={-31,std::bit_cast<std::uint32_t>(512.f),std::bit_cast<std::uint32_t>(84.f),8,2,1};
    C.TerrainDigest=3;C.GeneratorRevision=4;C.Producer=5;C.GeneratorDigest=6;
    const NaturalSourceKey K{C,{100,200,2}},Other{C,{100,200,3}};
    const std::array Keys{Other,K};NaturalSourceRegistry R;
    assert(BuildNaturalSourceRegistry(C,{900,1000,4},Keys,{},true,R)==NaturalSourceRegistryResult::Applied);
    const TwigMaterialSpec Spec{20,21,22,23,500,TwigDensityBasis::OvenDrySameReferenceVolume};
    const TwigGeometry G{K,1000,1001,30,31,32,33,20,21,23,200,20,40000,950000,TwigVolumeMethod::MeasuredDryReferenceSolid};
    MoistureState S;S.World=70;S.Item=1001;S.DryGrams=20;S.Ppm=470000;S.Time=100;
    const MoistureInterval J{70,1001,0,100,120,470000,20,470000,20,0,0,false};
    const auto Advance=AdvanceMoisture(S,J,true);assert(Advance.Status==MoistureResult::Applied);S=Advance.State;
    const TwigMaterialExpectation E{K,1000,1001,30,31,32,33,1,120};
    const NaturalTwigTarget Target{K,1000,1001,30,31,444,45,90};
    const NaturalTwigHit Hit{Target,9,500,true,true,true};
    const NaturalTwigAdmission Access{true,true,true,true,true,true,true};
    const GatherTwigIntent I{70,90,80,4,1000,1001,1002+10,1,9,73};
    auto Current=std::make_unique<WorldGatherInventory>(),Candidate=std::make_unique<WorldGatherInventory>();
    auto Initial=std::make_unique<WorldGatherInventory>(),Frozen=std::make_unique<WorldGatherInventory>();
    assert(BeginWorldGatherInventory(70,90,MemberStack{70,80,4,20,0},{},*Current));*Initial=*Current;
    NaturalTwigPickupPrepared P{};
    const auto Prepare=[&](const NaturalTwigTarget& T,const NaturalTwigHit& H,const TwigGeometry& X,
        const GatherTwigIntent& Order,NaturalTwigAdmission A){
        return PrepareNaturalTwigPickup(*Current,R,Spec,X,S,E,T,H,9,500,Order,A,*Candidate,P);
    };
    using Status=NaturalTwigPickupStatus;
    const auto AssertEmpty=[&](){assert(*Current==*Initial&&Candidate->World==0&&P.Material.Status==TwigMaterialStatus::Invalid);};
    auto A=Access;A.SourceOwnerAuthorized=false;assert(Prepare(Target,Hit,G,I,A)==Status::Denied);AssertEmpty();
    A=Access;A.ContactVerified=false;assert(Prepare(Target,Hit,G,I,A)==Status::Denied);AssertEmpty();
    auto H=Hit;H.PawnVisible=false;assert(Prepare(Target,H,G,I,Access)==Status::Denied);AssertEmpty();
    H=Hit;H.Frame++;assert(Prepare(Target,H,G,I,Access)==Status::Stale);AssertEmpty();
    H=Hit;H.Actor++;assert(Prepare(Target,H,G,I,Access)==Status::Denied);AssertEmpty();
    H=Hit;H.Target.Binding++;assert(Prepare(Target,H,G,I,Access)==Status::Invalid);AssertEmpty();
    H=Hit;H.Target.Key=Other;assert(Prepare(Target,H,G,I,Access)==Status::Invalid);AssertEmpty();
    auto T=Target;T.ShapeRevision++;H=Hit;H.Target=T;assert(Prepare(T,H,G,I,Access)==Status::Invalid);AssertEmpty();
    auto Order=I;Order.Item=1003;assert(Prepare(Target,Hit,G,Order,Access)==Status::Invalid);AssertEmpty();
    Order=I;Order.WorldRevision--;assert(Prepare(Target,Hit,G,Order,Access)==Status::Stale);AssertEmpty();
    auto X=G;X.Custodian++;assert(Prepare(Target,Hit,X,I,Access)==Status::Invalid);AssertEmpty();
    assert(Prepare(Target,Hit,G,I,Access)==Status::Prepared);
    assert(*Current==*Initial&&P.Material.Key==K&&P.Material.ItemId==1001&&P.Material.Geometry.Custodian==33);
    assert(P.Observation.Tree==100&&P.Observation.Place==45&&P.Observation.DryMilligrams==20000&&P.Observation.WaterMilligrams==9400);
    const auto V=ReadWorldGather(*Candidate);
    assert(V.Valid&&V.Revision==91&&V.Stack.Count==1&&V.Stack.Members[0].Ref==(ItemRef{1001,1012}));
    assert(ReadWorldGatherSource(*Candidate,1000)==WorldGatherSourceDisposition::Retired);
    *Frozen=*Candidate;
    *Current=*Candidate;
    assert(Prepare(Target,Hit,G,I,Access)==Status::AlreadyRetired);
    assert(*Candidate==*Frozen&&*Current==*Frozen&&P.Material.Key==K);
    assert(PrepareNaturalTwigPickup(*Current,R,Spec,G,S,E,Target,Hit,9,500,I,Access,*Current,P)==Status::Invalid);
    assert(*Current==*Frozen);
}
