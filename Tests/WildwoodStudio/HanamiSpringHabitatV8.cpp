#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;
namespace H=WildwoodStudio::HanamiSpringHabitat;
static A::Site Ground(double Strength=.95){
    A::Site S{};S.Valid=true;S.NormalZ=1.;S.Moisture=.65;S.Exposure=.82;S.CanopyPotential=.12;S.FernPotential=.65;S.RockPotential=.12;S.DrainageDistanceM=6.;
    S.Biome.Active=true;S.Biome.HanamiFloor=Strength;S.Biome.Grass=1.;S.Biome.Fern=1.;S.Biome.Flower=.60;S.Biome.Shrub=.6;S.Biome.Moss=.6;S.Biome.Litter=.6;
    return S;
}
static A::CrownMetrics Palette(){
    A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};
    M.CC0Production=true;M.SpatialLayers=true;M.Yoshino=true;
    // Actual prior d19f source dimensions, not measured optical area.
    const A::ScanDimensions Grass[]={{.31701,.32656,.14669},{.28410,.27574,.16926},{.27879,.25507,.14235},{.21562,.22138,.21774},{.18779,.20103,.17772},{.19233,.20286,.14464},{.18484,.16231,.14043},{.16596,.18989,.09990}};
    const A::ScanDimensions Fern[]={{.55194,.61342,.28680},{.98975,.89369,.42769},{.87433,.76523,.34902},{.57278,.59328,.21309}};
    const A::ScanDimensions Flower[]={{.22035,.25766,.16423},{.20180,.21796,.11387},{.16987,.16713,.10094},{.12211,.14354,.05544},{.21387,.20529,.04747}};
    for(unsigned I=0;I<8;++I)M.Scans[unsigned(A::Role::Grass)][I]=Grass[I];
    for(unsigned I=0;I<4;++I)M.Scans[unsigned(A::Role::Fern)][I]=Fern[I];
    for(unsigned I=0;I<5;++I)M.Scans[unsigned(A::Role::Flower)][I]=Flower[I];
    return M;
}
int main(){
    auto S=Ground();assert(H::Meadow(S,.85)&&!H::Meadow(S,.25)&&H::Shade(S,.25)&&!H::Shade(S,.85));
    S.Biome.HanamiFloor=.30;assert(!H::Meadow(S,.85)&&!H::Shade(S,.25));S=Ground();S.Wet=true;assert(!H::Eligible(S));
    assert(H::GrassScale(0)==.88&&H::GrassScale(1)<=1.120001);
    assert(H::FernScale(1.5,.99,.8,.5)<1.5&&H::FernScale(.72,.55,.2,.5)==.72);
    auto Base=Palette(),Trial=Base;Trial.HanamiSpringHabitatV8=true;Trial.GrassSwardTier=H::SwardTier;
    const auto Sample=[](double X,double Y){auto Q=Ground();Q.HeightM=.03*X;Q.NormalX=-.03/std::sqrt(1.+.03*.03);Q.NormalZ=1./std::sqrt(1.+.03*.03);Q.Slope=.03;(void)Y;return Q;};
    // Actual ordinary caller keeps arrival disk clear; no extra crowding.
    const auto Clear=[](const A::Placement& P){return std::hypot(P.X-8.,P.Y-8.)>2.+P.HeelRadiusM;};
    unsigned Children=0,Parents=0,BaseCount=0;
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        const auto Old=A::PlanTile(0x48414e414d493031ull,X,Y,Sample,Clear,&Base,true,true,false,true);
        const auto New=A::PlanTile(0x48414e414d493031ull,X,Y,Sample,Clear,&Trial,true,true,false,true);
        const auto Repeat=A::PlanTile(0x48414e414d493031ull,X,Y,Sample,Clear,&Trial,true,true,false,true);
        assert(New.Items==Repeat.Items&&New.GrassSwardAccepted<=WildwoodStudio::Ecology::GrassSwardCap(H::SwardTier)&&New.ShadeUnderstoryAccepted<=H::ShadeCap);
        assert(New.Items.size()-New.GrassSwardAccepted<=A::TileBudget);
        for(const auto& P:Old.Items){
            auto I=std::find_if(New.Items.begin(),New.Items.end(),[&](const A::Placement& N){return N.Id==P.Id;});assert(I!=New.Items.end());
            auto Q=*I;assert(Q.Scale<=P.Scale);Q.Scale=P.Scale;assert(Q==P);++BaseCount;
        }
        for(const auto& P:New.Items){
            assert(Clear(P)&&A::Owns(P,X,Y));if(P.Group!=A::Assembly::GrassSward)continue;
            assert(P.Kind==A::Role::Grass&&P.Variant<3&&P.ParentId&&P.GrassSwardLight>=.62&&P.Scale>=.88&&P.Scale<=1.120001);
            assert(std::any_of(Old.Items.begin(),Old.Items.end(),[&](const A::Placement& O){return O.Id==P.ParentId&&O.Kind==A::Role::Grass;}));
        }
        Children+=New.GrassSwardAccepted;Parents+=New.GrassSwardParents;
    }
    assert(Children>0&&Parents>0&&BaseCount>0);
    const auto Background=[](double,double){return Ground(.30);};
    const auto B=A::PlanTile(91,0,0,Background,Clear,&Base,true,true,false,true);
    const auto N=A::PlanTile(91,0,0,Background,Clear,&Trial,true,true,false,true);
    assert(B.Items==N.Items&&N.GrassSwardAccepted==0&&N.ShadeUnderstoryAccepted==0&&N.HanamiV8FernAdjusted==0);
    static_assert(Verdant::Zephyr::HanamiGround::TileVisualCap==2048&&Verdant::Zephyr::HanamiGround::InitialSeasonReserve==4096);
    std::printf("HANAMI_V8_SOURCE_IDENTITY original=%u grass_children=%u parents=%u native=0 optical=0\n",BaseCount,Children,Parents);
}
