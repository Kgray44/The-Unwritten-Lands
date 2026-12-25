#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include <cassert>
#include <set>
namespace H=Verdant::Zephyr::HanamiGround;
int main(){
    static_assert(H::IndividualPetalScale==.48);
    const std::vector<H::Crown> Roots{{1,15.,15.,true},{2,23.,23.,true},{3,8.,8.,false}};
    const auto Sample=[](double X,double Y){WildwoodStudio::TerrainSample S;S.Valid=true;S.NormalZ=1.;S.Slope=.1;S.Moisture=.7;S.Exposure=.3;S.RockPotential=.15;if(X>20.&&Y<15.){S.Wet=true;S.WaterDepthM=.2;}return S;};
    const auto Clear=[](double X,double Y){return X<30.&&Y>0.;};
    std::set<std::uint64_t> IDs;unsigned PerTree[3]{};
    for(int Y=0;Y<3;++Y)for(int X=0;X<3;++X){
        const auto T=H::Plan(X,Y,Roots,Sample,Clear),R=H::Plan(X,Y,Roots,Sample,Clear);assert(T.size()==R.size()&&T.size()<=H::TileVisualCap);
        for(std::size_t I=0;I<T.size();++I){const auto& Q=T[I];assert(Q.Id==R[I].Id&&Q.Tree<=2&&Q.Variant<3&&IDs.insert(Q.Id).second&&std::floor(Q.X/16.)==X&&std::floor(Q.Y/16.)==Y&&!Sample(Q.X,Q.Y).Wet&&Clear(Q.X,Q.Y));++PerTree[Q.Tree];}
    }
    assert(PerTree[1]>100&&PerTree[2]>100&&PerTree[1]<=H::InitialSeasonReserve&&PerTree[2]<=H::InitialSeasonReserve);
    assert(H::Plan(0,0,{},Sample,Clear).empty());
}
