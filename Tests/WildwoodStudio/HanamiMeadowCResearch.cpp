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
    namespace C=WildwoodStudio::HanamiMeadowCResearch;
    auto M=Palette();M.HanamiSpringHabitatV8=true;M.HanamiMeadowV9=true;M.GrassSwardTier=3;M.HanamiThe8CResearch=true;
    const auto Sample=[](double X,double){auto Q=Ground();Q.HeightM=.03*X;Q.NormalX=-.03/std::sqrt(1.+.03*.03);Q.NormalZ=1./std::sqrt(1.+.03*.03);Q.Slope=.03;return Q;};
    const auto Clear=[](const A::Placement&){return true;};
    assert(C::Supports.size()==66&&C::Fits(Sample(0,0),0.,0.,0.,Sample));
    const auto Wet=[](double,double){auto Q=Ground();Q.Wet=true;return Q;};assert(!C::Fits(Sample(0,0),0.,0.,0.,Wet));
    unsigned positive=0,baseRoots=0,roots=0;
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        auto Base=M;Base.HanamiThe8CResearch=false;
        // Explicit isolated test parent, then actual V9 allocator with same seed/ground.
        A::TilePlan L,Q;L.X=Q.X=X;L.Y=Q.Y=Y;
        A::Placement P{};P.Id=123;P.Kind=A::Role::Grass;P.Group=A::Assembly::GroundMass;P.Interaction=A::Contact::Rooted;P.X=X*16.+8.;P.Y=Y*16.+8.;P.GroundCanopyLight=.9;P.HeelRadiusM=.09;L.Items.push_back(P);Q.Items.push_back(P);
        std::vector<A::Placement> empty;
        A::AppendHanamiMeadowV9(L,0x48414e414d493031ull,Sample,Clear,Base,empty,empty);
        A::AppendHanamiMeadowV9(Q,0x48414e414d493031ull,Sample,Clear,M,empty,empty);
        assert(L.Items.front()==P&&Q.Items.front()==P&&Q.HanamiV9CResearch<=Q.HanamiV9Patches&&Q.GrassSwardAccepted<=L.GrassSwardAccepted);
        for(const auto& Z:Q.Items)if(Z.The8CResearch){
            assert(Z.Scale==1.&&Z.ParentId==P.Id&&Z.HeelRadiusM==C::ReserveM&&Z.EmbedM==C::EmbedM&&C::Fits(Sample(Z.X,Z.Y),Z.X,Z.Y,Z.Yaw,Sample));
            assert(std::any_of(L.Items.begin(),L.Items.end(),[&](const A::Placement& Old){return Old.Id==Z.Id&&Old.ParentId==Z.ParentId;}));
        }
        positive+=Q.HanamiV9CResearch;baseRoots+=L.GrassSwardAccepted;roots+=Q.GrassSwardAccepted;
    }
    assert(positive>0&&roots<=baseRoots);
    std::printf("HANAMI_C_RESEARCH_SYNTHETIC exact_contact_points=66 original_supplementary_roots=%u research_roots=%u accents=%u native=0 optical=0\n",baseRoots,roots,positive);
}
