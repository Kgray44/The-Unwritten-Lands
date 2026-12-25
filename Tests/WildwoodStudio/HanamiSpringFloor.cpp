#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioGroundLife.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include <cassert>
#include <map>
#include <set>
using namespace WildwoodStudio;
namespace F=HanamiSpringFloor;
namespace P=Verdant::Zephyr::HanamiGround;
int main()
{
    assert(F::Named("rosewater-hollow")&&!F::Named("wildwood")&&F::RegionStrength(0x48410111u)==0.);
    assert(F::RegionStrength(0x48410114u)>F::RegionStrength(0x48410116u));
    for(const auto* Name:{"rosewater-hollow-v2","rosewater-hollow-v3","rosewater-hollow-v4","rosewater-hollow-v5","rosewater-hollow-v6","rosewater-hollow-v7"})assert(F::Named(Name));
    assert(!F::Named("rosewater-hollow-v8")&&!F::Named("rosewater-hollow-v7-other"));
    assert(F::RegionStrength(0x48410208u)==F::RegionStrength(0x48410112u)&&F::RegionStrength(0x48410309u)>.8);
    assert(F::RegionStrength(0x48410117u)==.70&&F::RegionStrength(0x48410310u)==0.);
    const auto Open=F::Weights(.65,.6,.95,.1,.8,.8),Shade=F::Weights(.65,.6,.1,.1,.8,.8),Margin=F::Weights(.65,.6,.55,.1,.8,.8);
    const auto Bare=F::Weights(.65,.6,.55,.1,.1,.8);
    assert(Open.Grass>3.*Shade.Grass&&Shade.Fern>3.*Open.Fern&&Shade.Moss>Open.Moss&&Shade.Litter>Open.Litter);
    assert(Margin.Shrub>Open.Shrub&&Margin.Flowers>3.*Shade.Flowers&&Margin.Flowers>Bare.Flowers);
    ForestArt::Site h;h.Valid=true;h.NormalZ=1.;h.Moisture=.65;h.Exposure=.6;h.RockPotential=.1;h.FernPotential=.6;
    const auto Base=Ecology::GroundCommunity(h,.55,.8,.8,.6);
    const auto Chosen=F::Compose(h,.55,.8,.8,1.,Base,true),NoFlower=F::Compose(h,.55,.8,.8,1.,Base,false);
    assert(Chosen.RootedAdmission()<=.9800001&&Chosen.RootedAdmission()>Base.RootedAdmission()&&Chosen.Flower>Base.Flower);
    assert(NoFlower.Flower==0.&&F::Compose(h,.55,.8,.8,0.,Base,true).Flower==Base.Flower);
    h.Wet=true;assert(F::Compose(h,.55,.8,.8,1.,{},true).RootedAdmission()==0.);
    const auto sample=[](double,double,double Style){ForestArt::Site s;s.Valid=true;s.NormalZ=1.;s.Moisture=.75;s.Exposure=.25;s.CanopyPotential=.65;s.RockPotential=.1;s.Biome.HanamiFloor=Style;return s;};
    const auto Old=[&](double X,double Y){return sample(X,Y,0.);};
    const auto New=[&](double X,double Y){return sample(X,Y,1.);};
    const auto Clear=[](double,double){return true;};
    const std::vector<P::Crown> crowns{{1,8.,8.,true}};
    const auto initial=P::Plan(0,0,crowns,Old,Clear),spring=P::Plan(0,0,crowns,New,Clear);
    assert(initial.size()==spring.size()&&spring.size()<=P::TileVisualCap&&spring.size()>100);
    std::map<std::pair<int,int>,unsigned> oldBins,newBins;std::set<std::uint64_t> ids;
    unsigned oldPeak=0,newPeak=0;
    for(const auto& T:initial)oldPeak=std::max(oldPeak,++oldBins[{int(std::floor(T.X*2.)),int(std::floor(T.Y*2.))}]);
    for(const auto& T:spring){newPeak=std::max(newPeak,++newBins[{int(std::floor(T.X*2.)),int(std::floor(T.Y*2.))}]);assert(ids.insert(T.Id).second&&T.Variant<3);}
    assert(newPeak>oldPeak);
    const auto clearLitter=[](double,double,double){return true;};
    const auto L0=GroundLife::Plan(55,0,0,Old,clearLitter),L1=GroundLife::Plan(55,0,0,New,clearLitter);
    assert(L0.size()==L1.size()&&L1.size()<=GroundLife::TileCap);
    unsigned needles0=0,needles1=0,leaves0=0,leaves1=0;
    for(const auto& T:L0){needles0+=unsigned(T.Code==405);leaves0+=unsigned(T.Code==404);}
    for(const auto& T:L1){needles1+=unsigned(T.Code==405);leaves1+=unsigned(T.Code==404);}
    assert(needles1<needles0&&leaves1>leaves0);
}
