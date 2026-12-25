#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiNaturalPassage.h"
#include <array>
#include <cassert>
namespace P=WildwoodStudio::HanamiPassage;
int main(){
    constexpr std::array<P::WoodCell,3> C{{{0,0,1},{12,0,1u<<7},{13,0,1u<<7}}};
    const P::Profile Q{.25,.20,1.80,C};assert(Q.Valid());
    struct Ground{bool Valid;double HeightM;};
    const auto flat=[](double,double){return Ground{true,0.};};
    const P::Tree Tree{0.,0.,0.,0.,1.};
    auto Hit=P::KnownWoodPassage(Q,Tree,{3.,-2.,0.},{3.,2.,0.},flat);
    assert(Hit.Valid&&Hit.KnownWoodIntersects);
    auto Miss=P::KnownWoodPassage(Q,Tree,{-3.,-2.,0.},{-3.,2.,0.},flat);assert(Miss.Valid&&!Miss.KnownWoodIntersects);
    auto Rot=Tree;Rot.Yaw=3.141592653589793/2.;
    auto Turn=P::KnownWoodPassage(Q,Rot,{-2.,3.,0.},{2.,3.,0.},flat);assert(Turn.Valid&&Turn.KnownWoodIntersects);
    const auto high=[](double,double){return Ground{true,3.};};
    auto Below=P::KnownWoodPassage(Q,Tree,{3.,-2.,0.},{3.,2.,0.},high);assert(Below.Valid&&!Below.KnownWoodIntersects);
    const auto unknown=[](double,double){return Ground{false,0.};};
    assert(!P::KnownWoodPassage(Q,Tree,{3.,-2.,0.},{3.,2.,0.},unknown).Valid);
    auto Scale=Tree;Scale.Scale=1.2;assert(!P::KnownWoodPassage(Q,Scale,{3.,-2.,0.},{3.,2.,0.},flat).Valid);
}
