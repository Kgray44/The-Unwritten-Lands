#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <map>
namespace A=WildwoodStudio::ForestArt;
int main(){
    A::CrownMetrics M{{8.,6.,4.},{5.,3.,2.}};M.SpatialLayers=true;M.Yoshino=true;
    M.YoshinoProxyRadiusM=.15;M.YoshinoProxyHalfHeightM=.40;M.YoshinoProxyEmbedM=.08;
    M.Scans[unsigned(A::Role::Yoshino)][0]={13.68,13.85,8.46};
    const auto Sample=[](double,double){A::Site H;H.Valid=true;H.HeightM=10.;H.NormalZ=1.;H.Slope=.08;H.Moisture=.6;H.Exposure=.45;H.CanopyPotential=.8;H.FernPotential=.65;H.RockPotential=.15;H.DrainageDistanceM=8.;
        H.Biome.Active=true;H.Biome.Conifer=.2;H.Biome.Pioneer=.1;H.Biome.Hardwood=.7;H.Biome.YoshinoShare=.6;H.Biome.Density=.95;H.Biome.Closure=.85;H.Biome.Age=.8;return H;};
    auto Trial=M;Trial.IndyAdult=true;Trial.IndyAdultRadiusM=.04;Trial.IndyAdultHalfM=.35;Trial.IndyAdultEmbedM=.17;Trial.IndyAdultSeatM=.3720318458622274;
    Trial.Scans[unsigned(A::Role::Yoshino)][A::IndyAdultYoshinoVariant]={9.896,8.978,8.319};
    unsigned Indy=0,Original=0;
    for(int Y=-3;Y<=3;++Y)for(int X=-3;X<=3;++X){
        const auto B=A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&M,false,true,true,true);
        const auto T=A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&Trial,false,true,true,true);
        const auto Replay=A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&Trial,false,true,true,true);
        assert(T.Items==Replay.Items);
        std::map<std::uint64_t,A::Placement> Canon;
        for(const auto& V:B.Items)if(V.Kind==A::Role::Yoshino)assert(Canon.emplace(V.Id,V).second);
        unsigned ActualCount=0;
        for(const auto& V:T.Items){
            if(V.Kind!=A::Role::Yoshino)continue;
            ++ActualCount;const auto It=Canon.find(V.Id);assert(It!=Canon.end());const auto& C=It->second;
            assert(V.Kind==C.Kind&&V.Group==C.Group&&V.X==C.X&&V.Y==C.Y&&V.Yaw==C.Yaw&&V.HeelRadiusM==C.HeelRadiusM&&V.Interaction==C.Interaction&&V.Scale==C.Scale);
            if(V.Variant==A::IndyAdultYoshinoVariant){assert(C.Variant==0&&V.Scale==1.&&V.YoshinoProxyRadiusM==.04&&V.YoshinoProxyHalfHeightM==.35&&V.EmbedM==.17&&V.Z==10.-.17);++Indy;}
            else{assert(V.Variant==0&&V==C);++Original;}
        }
        assert(ActualCount==Canon.size());
    }
    assert(Indy>0&&Original>0);
    auto Missing=Trial;Missing.Scans[unsigned(A::Role::Yoshino)][A::IndyAdultYoshinoVariant]={};
    const auto Hold=A::PlanTile(92461,0,0,Sample,A::NoExtraClearance{},&Missing,false,true,true,true);
    for(const auto& V:Hold.Items)assert(V.Kind!=A::Role::Yoshino);
    const auto Young=[&](double X,double Y){auto S=Sample(X,Y);S.Biome.Age=.2;return S;};
    for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X)for(const auto& V:A::PlanTile(92461,X,Y,Young,A::NoExtraClearance{},&Trial,false,true,true,true).Items)if(V.Kind==A::Role::Yoshino)assert(V.Variant==0);
}
