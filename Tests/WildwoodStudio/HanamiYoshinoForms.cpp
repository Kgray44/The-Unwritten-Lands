#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <map>
namespace A=WildwoodStudio::ForestArt;
int main()
{
    // Synthetic coverage/fit fixture, not native assembled B-D evidence.
    A::CrownMetrics M{{8.,6.,4.},{5.,3.,2.}};M.SpatialLayers=true;M.Yoshino=true;
    M.YoshinoProxyRadiusM=.15;M.YoshinoProxyHalfHeightM=.40;M.YoshinoProxyEmbedM=.08;
    auto& Scans=M.Scans[unsigned(A::Role::Yoshino)];
    Scans[0]={13.68,13.85,8.46};Scans[1]={8.,7.,6.};M.Scans[unsigned(A::Role::YoshinoCompact)][0]={3.933,4.198,3.828};M.Scans[unsigned(A::Role::YoshinoCompact)][1]={2.500,2.589,2.529};
    M.YoshinoFit={A::YoshinoFormFit{.15,.40,.08,.40},A::YoshinoFormFit{.08,.12,.04,.35},
                  A::YoshinoFormFit{0.,0.,.04,.35},A::YoshinoFormFit{0.,0.,.04,.35}};
    const auto Sample=[](double X,double Y){A::Site H;H.Valid=true;H.HeightM=10.;H.NormalZ=1.;H.Slope=.08;H.Moisture=.6;H.Exposure=.45;
        H.CanopyPotential=std::clamp(.6+.15*std::sin(X*.08)*std::cos(Y*.08),0.,1.);H.FernPotential=.65;H.RockPotential=.15;H.DrainageDistanceM=8.;
        H.Biome.Active=true;H.Biome.Conifer=.05;H.Biome.Pioneer=.05;H.Biome.Hardwood=.90;H.Biome.YoshinoShare=.90;H.Biome.Density=.95;H.Biome.Closure=.85;H.Biome.Age=.8;return H;};
    assert(!A::YoshinoFormsComplete(M)&&A::YoshinoCrownForm(1,Sample(0.,0.),M)==0);
    const auto Baseline=A::PlanTile(92461,0,0,Sample,A::NoExtraClearance{},&M,false,true,true,true);
    auto Legacy=M;for(unsigned V=1;V<4;++V)Legacy.Scans[unsigned(A::Role::Yoshino)][V]={};
    assert(Baseline.Items==A::PlanTile(92461,0,0,Sample,A::NoExtraClearance{},&Legacy,false,true,true,true).Items);
    for(const auto& P:Baseline.Items)if(P.Kind==A::Role::Yoshino){assert(P.Variant==0&&P.Scale==1.&&P.HeelRadiusM==.60&&P.EmbedM==.08);}
    M.YoshinoForms=true;assert(A::YoshinoFormsComplete(M)&&!A::YoshinoCompactComplete(M));
    M.YoshinoCompactForms=true;assert(A::YoshinoCompactComplete(M));
    A::Placement Big,Medium;Big.Kind=Medium.Kind=A::Role::Yoshino;Big.Variant=0;Medium.Variant=1;
    assert(A::YoshinoCrownPairGap(Big,Big,&M)>7.5&&A::YoshinoCrownPairGap(Medium,Medium,&M)>=4.4);
    std::array<unsigned,4> Open{},Closed{};auto OpenSite=Sample(0.,0.),ClosedSite=OpenSite;
    OpenSite.CanopyPotential=.1;OpenSite.Biome.Closure=.1;OpenSite.Exposure=.9;
    ClosedSite.CanopyPotential=.95;ClosedSite.Biome.Closure=.95;ClosedSite.Exposure=.12;
    for(std::uint64_t K=0;K<8000;++K){++Open[A::YoshinoCrownForm(K,OpenSite,M)];++Closed[A::YoshinoCrownForm(K,ClosedSite,M)];}
    for(unsigned V=0;V<2;++V)assert(Open[V]>0&&Closed[V]>0);
    assert(Open[2]==0&&Open[3]==0&&Closed[2]==0&&Closed[3]==0&&Closed[0]>Open[0]);
    std::map<std::uint64_t,A::Placement> Found;std::array<unsigned,4> Counts{};
    for(int Y=-3;Y<=3;++Y)for(int X=-3;X<=3;++X){
        const auto P=A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&M,false,true,true,true);
        assert(P.Items==A::PlanTile(92461,X,Y,Sample,A::NoExtraClearance{},&M,false,true,true,true).Items);
        for(const auto& V:P.Items)if(V.Kind==A::Role::Yoshino){
            assert(V.Variant<2&&V.Scale==1.&&A::Owns(V,X,Y)&&V.Interaction==A::Contact::Trunk);
            const auto& F=M.YoshinoFit[V.Variant];assert(V.YoshinoProxyRadiusM==F.ProxyRadiusM&&V.YoshinoProxyHalfHeightM==F.ProxyHalfHeightM&&V.EmbedM==F.EmbedM&&V.HeelRadiusM>=F.SeatRadiusM);
            ++Counts[V.Variant];assert(Found.emplace(V.Id,V).second);
        }else if(V.Kind==A::Role::YoshinoCompact){
            assert(V.Variant<2&&V.Scale==1.&&V.Group==A::Assembly::Midstory&&V.Interaction==A::Contact::Rooted);
            assert(V.YoshinoProxyRadiusM==0.&&V.YoshinoProxyHalfHeightM==0.&&V.EmbedM==.04&&A::Owns(V,X,Y));
            ++Counts[2+V.Variant];assert(Found.emplace(V.Id,V).second);
        }
    }
    for(unsigned N:Counts)assert(N>0);
    for(const auto& A0:Found)for(const auto& B0:Found)if(A0.first<B0.first){
        const auto& P=A0.second;const auto& Q=B0.second;if(P.Kind==A::Role::Yoshino&&Q.Kind==A::Role::Yoshino)assert(std::hypot(P.X-Q.X,P.Y-Q.Y)>=A::YoshinoCrownPairGap(P,Q,&M));assert(!A::PhysicalConflict(P,Q));
    }
    auto Missing=M;Missing.YoshinoFit[2]={};assert(A::YoshinoFormsComplete(Missing)&&!A::YoshinoCompactComplete(Missing));
    const auto Rejected=A::PlanTile(92461,0,0,Sample,A::NoExtraClearance{},&Missing,false,true,true,true);
    for(const auto& V:Rejected.Items)assert(V.Kind!=A::Role::YoshinoCompact);
}
