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
    namespace N=WildwoodStudio::HanamiMeadowIrregular;
    namespace V=WildwoodStudio::HanamiMeadowV9;
    auto Old=Palette();Old.HanamiSpringHabitatV8=true;Old.GrassSwardTier=3;Old.HanamiMeadowV9=true;
    auto Trial=Old;Trial.HanamiMeadowIrregular=true;
    const auto Sample=[](double X,double){auto Q=Ground();Q.HeightM=.03*X;Q.NormalX=-.03/std::sqrt(1.+.03*.03);Q.NormalZ=1./std::sqrt(1.+.03*.03);Q.Slope=.03;return Q;};
    const auto Clear=[](const A::Placement& P){return std::hypot(P.X-8.,P.Y-8.)>2.+P.HeelRadiusM;};
    unsigned roots=0,oldRoots=0,patches=0,canonical=0,oldAxis=0,newAxis=0,oldNear=0,newNear=0;double minGap=100.,area=0.,envelope=0.;
    const auto CountAxis=[](const A::TilePlan& P,unsigned& Axis,unsigned& Near){
        for(const auto& X:P.Items)if(X.Group==A::Assembly::GrassSward){
            double D=100.;const A::Placement* Best=nullptr;
            for(const auto& Y:P.Items)if(Y.Group==A::Assembly::GrassSward&&Y.Id!=X.Id){const double Z=std::hypot(X.X-Y.X,X.Y-Y.Y);if(Z<D){D=Z;Best=&Y;}}
            if(Best&&D<.48){++Near;const double S=std::min(std::abs(X.X-Best->X),std::abs(X.Y-Best->Y))/D;if(S<.17365)++Axis;}
        }
    };
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        const auto P=A::PlanTile(0x48414e414d493031ull,X,Y,Sample,Clear,&Old,true,true,false,true);
        const auto Q=A::PlanTile(0x48414e414d493031ull,X,Y,Sample,Clear,&Trial,true,true,false,true);
        const auto Repeat=A::PlanTile(0x48414e414d493031ull,X,Y,Sample,Clear,&Trial,true,true,false,true);
        assert(Q.Items==Repeat.Items&&Q.HanamiV9Patches<=V::PatchCap&&Q.GrassSwardAccepted<=V::RootCap&&Q.Items.size()-Q.GrassSwardAccepted<=A::TileBudget);
        assert(Q.HanamiV9ReachedEnvelopeGoal<=Q.HanamiV9Patches&&Q.GrassSwardEnvelopeM2+.000001>=.30*Q.GrassSwardAreaM2);
        for(const auto& Item:P.Items)if(Item.Group!=A::Assembly::GrassSward){assert(std::find(Q.Items.begin(),Q.Items.end(),Item)!=Q.Items.end());++canonical;}
        for(const auto& Item:Q.Items)if(Item.Group==A::Assembly::GrassSward){
            assert(A::Owns(Item,X,Y)&&Clear(Item)&&Item.Kind==A::Role::Grass&&Item.ParentId&&Item.Variant<3&&Item.HeelRadiusM==V::RootRadiusM&&Item.Scale>=.88&&Item.Scale<=1.120001);
            assert(std::any_of(P.Items.begin(),P.Items.end(),[&](const A::Placement& Z){return Z.Id==Item.ParentId&&Z.Kind==A::Role::Grass&&Z.Group==A::Assembly::GroundMass;}));
            for(const auto& Other:Q.Items)if(Item.Id!=Other.Id){assert(!A::PhysicalConflict(Item,Other));if(Other.Group==A::Assembly::GrassSward){const double D=std::hypot(Item.X-Other.X,Item.Y-Other.Y);minGap=std::min(minGap,D);assert(D+.0000001>=N::MinCenterM);}}
            assert(std::none_of(P.Items.begin(),P.Items.end(),[&](const A::Placement& Z){return Item.Id==Z.Id;}));
        }
        CountAxis(P,oldAxis,oldNear);CountAxis(Q,newAxis,newNear);
        roots+=Q.GrassSwardAccepted;oldRoots+=P.GrassSwardAccepted;patches+=Q.HanamiV9Patches;area+=Q.GrassSwardAreaM2;envelope+=Q.GrassSwardEnvelopeM2;
    }
    assert(roots>0&&patches>0&&canonical>0&&area>0.&&envelope>=.30*area&&oldNear>0&&newNear>0);
    const double OldAxis=double(oldAxis)/oldNear,NewAxis=double(newAxis)/newNear;
    std::printf("HANAMI_IRREGULAR_PHYSICAL_PROXY old_roots=%u irregular_roots=%u patches=%u canonical=%u area=%.6f envelope=%.6f nearest_axis_old=%.6f nearest_axis_new=%.6f min_gap_m=%.6f optical=0 native=0\n",oldRoots,roots,patches,canonical,area,envelope,OldAxis,NewAxis,minGap);
    assert(NewAxis<OldAxis*.80);
    const auto Wet=[](double,double){auto Q=Ground();Q.Wet=true;Q.WaterDepthM=.20;return Q;};
    const auto Background=[](double,double){return Ground(.30);};
    assert(!A::PlanTile(91,0,0,Wet,Clear,&Trial,true,true,false,true).GrassSwardAccepted);
    assert(!A::PlanTile(91,0,0,Background,Clear,&Trial,true,true,false,true).GrassSwardAccepted);
}
