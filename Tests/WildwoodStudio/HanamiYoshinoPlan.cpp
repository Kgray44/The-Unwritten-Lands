#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <map>
namespace A=WildwoodStudio::ForestArt;
int main()
{
    // Synthetic admitted metadata fixture tests placement rules only. The
    // real private wood profile is not represented by these proxy dimensions.
    A::CrownMetrics M{{8.,6.,4.},{5.,3.,2.}};M.SpatialLayers=true;
    M.Yoshino=true;M.YoshinoProxyRadiusM=.15;M.YoshinoProxyHalfHeightM=.40;M.YoshinoProxyEmbedM=.08;
    M.Scans[unsigned(A::Role::Yoshino)][0]={13.68,13.85,8.46};
    const auto Sample=[](double,double){A::Site H;H.Valid=true;H.HeightM=10.;H.NormalZ=1.;H.Slope=.08;H.Moisture=.6;H.Exposure=.45;H.CanopyPotential=.8;H.FernPotential=.65;H.RockPotential=.15;H.DrainageDistanceM=8.;
        H.Biome.Active=true;H.Biome.Conifer=.2;H.Biome.Pioneer=.1;H.Biome.Hardwood=.7;H.Biome.YoshinoShare=.6;H.Biome.Density=.95;H.Biome.Closure=.85;H.Biome.Age=.8;return H;};
    std::map<std::uint64_t,A::Placement> Available;
    for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){
        const auto P=A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&M,false,true,true,true);
        const auto Replay=A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&M,false,true,true,true);
        assert(P.Items==Replay.Items);
        for(const auto& V:P.Items)if(V.Kind==A::Role::Yoshino){
            assert(A::Owns(V,X,Y)&&V.Scale==1.&&V.Variant==0&&V.YoshinoProxyRadiusM==.15&&V.YoshinoProxyHalfHeightM==.40&&V.EmbedM==.08&&V.Interaction==A::Contact::Trunk);
            assert(Available.emplace(V.Id,V).second);
        }
    }
    assert(Available.size()>=10);
    for(const auto& P:Available)for(const auto& Q:Available)if(P.first<Q.first)assert(std::hypot(P.second.X-Q.second.X,P.second.Y-Q.second.Y)>=7.5);
    M.Yoshino=false;
    for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X)
        for(const auto& V:A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&M,false,true,true,true).Items)assert(V.Kind!=A::Role::Yoshino);
    auto S=Sample(0.,0.);A::Placement G;G.Id=12;G.Kind=A::Role::Grass;S.Biome.Grass=1.;S.Biome.Flower=0.;assert(A::BiomeAdmits(S,G));G.Kind=A::Role::Flower;assert(!A::BiomeAdmits(S,G));
    S.Biome.Grass=0.;S.Biome.Flower=1.;assert(A::BiomeAdmits(S,G));G.Kind=A::Role::Grass;assert(!A::BiomeAdmits(S,G));
}
