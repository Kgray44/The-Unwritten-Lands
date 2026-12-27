#include "../../Source/UnwrittenLands/Quartermaster/NaturalTwigMaterial.h"
#include <cassert>
using namespace Quartermaster;
int main(){
    NaturalSourceContext C;
    C.Guid={1,2,3,4};C.DomainWorld=70;C.Recipe={-31,std::bit_cast<std::uint32_t>(512.f),std::bit_cast<std::uint32_t>(84.f),8,2,1};
    C.TerrainDigest=3;C.GeneratorRevision=4;C.Producer=5;C.GeneratorDigest=6;
    const NaturalSourceKey K{C,{100,200,2}},Other{C,{100,200,3}};
    const std::array Keys{Other,K};NaturalSourceRegistry R;
    assert(BuildNaturalSourceRegistry(C,{900,1000,4},Keys,{},true,R)==NaturalSourceRegistryResult::Applied);
    // Synthetic IDs, density and exact geometry: not a qualified oak property.
    const TwigMaterialSpec Spec{20,21,22,23,500,TwigDensityBasis::OvenDrySameReferenceVolume};
    const TwigGeometry G{K,1000,1001,30,31,32,33,20,21,23,200,20,40000,950000,TwigVolumeMethod::MeasuredDryReferenceSolid};
    MoistureState S;S.World=70;S.Item=1001;S.DryGrams=20;S.Ppm=470000;S.Time=100;
    const MoistureInterval I{70,1001,0,100,120,470000,20,470000,20,0,0,false};
    auto Advance=AdvanceMoisture(S,I,true);assert(Advance.Status==MoistureResult::Applied);
    S=Advance.State;
    const TwigMaterialExpectation E{K,1000,1001,30,31,32,33,1,120};
    const auto V=ReadNaturalTwigMaterial(R,Spec,G,S,E,true);
    using Status=TwigMaterialStatus;
    assert(V.Status==Status::Ready&&V.Key==K&&V.SourceId==1000&&V.ItemId==1001&&V.Material==Spec&&V.Geometry==G&&V.Moisture==S);
    assert(V.DryMilligrams==20000&&V.WaterMilligrams==9400&&V.WetMilligrams==29400);
    assert(V.Geometry.ConditionPpm==950000&&V.Geometry.Custodian==33);
    assert(ReadNaturalTwigMaterial(R,Spec,G,S,E,false).Status==Status::Denied);
    auto Bad=G;Bad.Key=Other;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.ItemId=1003;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.MaterialRevision++;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.VolumeBasisRevision++;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.SourceRevision++;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.Custodian++;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.ConditionPpm=1000001;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.Method=TwigVolumeMethod::Unknown;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    Bad=G;Bad.DryVolumeMm3=40001;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Unrepresentable);
    Bad=G;Bad.DryVolumeMm3=UINT64_MAX;assert(ReadNaturalTwigMaterial(R,Spec,Bad,S,E,true).Status==Status::Invalid);
    auto M=Spec;M.Basis=TwigDensityBasis::Unknown;assert(ReadNaturalTwigMaterial(R,M,G,S,E,true).Status==Status::Invalid);
    M=Spec;M.DensityKgM3=600;assert(ReadNaturalTwigMaterial(R,M,G,S,E,true).Status==Status::Invalid);
    M=Spec;M.Qualification=0;assert(ReadNaturalTwigMaterial(R,M,G,S,E,true).Status==Status::Invalid);
    auto T=S;T.Item=1003;assert(ReadNaturalTwigMaterial(R,Spec,G,T,E,true).Status==Status::Invalid);
    T=S;T.Time++;assert(ReadNaturalTwigMaterial(R,Spec,G,T,E,true).Status==Status::Invalid);
    T=S;T.Ppm++;assert(ReadNaturalTwigMaterial(R,Spec,G,T,E,true).Status==Status::Invalid);
    auto Init=S;Init.Revision=0;Init.Last={};Init.LastStartPpm=0;
    assert(ReadNaturalTwigMaterial(R,Spec,G,Init,E,true).Status==Status::Invalid);
    auto J=I;J.PassivePpm=470001;J.KilnPpm=470001;S.Ppm=470001;S.Revision=0;S.Time=100;S.Last={};S.LastStartPpm=0;
    const auto Fine=AdvanceMoisture(S,J,true);assert(Fine.Status==MoistureResult::Applied);
    const auto Refuse=ReadNaturalTwigMaterial(R,Spec,G,Fine.State,E,true);
    assert(Refuse.Status==Status::Unrepresentable&&Refuse.SourceId==0&&Refuse.DryMilligrams==0);
}
