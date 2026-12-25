#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;
namespace F=WildwoodStudio::Ecology::FernNatural;
int main()
{
    const std::array<F::Dimensions,4> Source{{{.55194,.61342,.28680},{.98975,.89369,.42769},{.87433,.76523,.34902},{.57278,.59328,.21309}}};
    unsigned BankJ=0,BankH=0,ForestJ=0,ForestH=0;std::array<unsigned,4> Variants{};
    const F::Habitat Bank{.923,.865,.123,2.,.6},Forest{.82,.90,.08,8.,.8};
    for(std::uint64_t ID=1;ID<=2000;++ID)
    {
        const unsigned Original=unsigned(ID%4);const auto B=F::Select(ID,Original,1.45,Source,Bank),T=F::Select(ID,Original,1.45,Source,Forest);
        BankJ+=B.Class==F::Age::Juvenile;BankH+=B.Class==F::Age::Hero;ForestJ+=T.Class==F::Age::Juvenile;ForestH+=T.Class==F::Age::Hero;
        for(const auto& C:{B,T})
        {
            assert(C.Variant<4&&C.Scale>=.76&&C.Scale<=1.12);
            const auto& Old=Source[Original];const auto& New=Source[C.Variant];
            assert(New.X*C.Scale<=Old.X*1.45+1.e-9&&New.Y*C.Scale<=Old.Y*1.45+1.e-9&&New.Z*C.Scale<=Old.Z*1.45+1.e-9);
        }
        ++Variants[B.Variant];
    }
    assert(BankJ>ForestJ&&BankH<ForestH&&BankH>0&&std::all_of(Variants.begin(),Variants.end(),[](unsigned X){return X>0;}));
    using namespace WildwoodStudio;
    auto Base=NativeGroundReadbackFixture();PopulateCC0ActualBounds(Base);Base.SpatialLayers=true;Base.GeologicalLayers=true;
    Base.Scans[unsigned(A::Role::AspenYoung)][0]={1.78753,1.78271,4.99879};Base.Scans[unsigned(A::Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    Base.Scans[unsigned(A::Role::AlderYoung)][0]={.89097,.77872,.97941};Base.Scans[unsigned(A::Role::AlderYoung)][1]={1.35825,1.59319,1.02252};Base.Scans[unsigned(A::Role::AlderYoung)][2]={.37996,.38006,.41616};
    for(unsigned V=0;V<4;++V)Base.Scans[unsigned(A::Role::Fern)][V]={Source[V].X,Source[V].Y,Source[V].Z};
    auto Trial=Base;Trial.FernNaturalScale=true;
    TerrainRecipe Recipe;Recipe.HalfExtentM=256.;Recipe.CellM=4.;Recipe.ReliefM=84.;Recipe.FineReliefM=.055;TerrainField Field;assert(Field.Build(Recipe,true,true));AdaptiveMesh Mesh;AdaptivePlan Adaptive;assert(BuildStudioAdaptive(Field,Mesh,Adaptive));
    const auto Sample=[&](double X,double Y){const auto Q=Mesh.Query(X,Y);if(!Q.Valid||std::abs(X)>=256.||std::abs(Y)>=256.)return A::Site{};return A::Site{true,Q.HeightM,Q.DepthM,Q.NX,Q.NY,Q.NZ,std::hypot(Q.NX,Q.NY)/Q.NZ,Q.Moisture,Q.Exposure,Q.Canopy,Q.Fern,Q.Rock,Q.DrainageM,Q.Channel,Q.Wet};};
    constexpr auto Seed=UINT64_C(0x57494c44574f4f44);unsigned Seen=0,Changed=0;
    for(const auto& K:{std::pair{2,1},std::pair{1,1},std::pair{2,2},std::pair{-4,-7},std::pair{-3,-7},std::pair{-4,-6},std::pair{-12,7},std::pair{-11,7}})
    {
        const auto Old=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Base),New=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Trial);
        assert(Old.Items.size()==New.Items.size()&&New.FernNaturalAdjusted<=New.FernNaturalSeen&&New.FernNewMaxWidth<=New.FernOldMaxWidth+1.e-9);
        for(std::size_t I=0;I<Old.Items.size();++I)
        {
            const auto& O=Old.Items[I];auto P=New.Items[I];
            if(O.Kind==A::Role::Fern){P.Variant=O.Variant;P.Scale=O.Scale;}
            assert(P==O); // All identities, roots, orientation, source roles, heel clearance unchanged.
        }
        const auto Far0=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Base,true,true,true),Far1=A::PlanTile(Seed,K.first,K.second,Sample,A::NoExtraClearance{},&Trial,true,true,true);assert(Far0.Items==Far1.Items);
        Seen+=New.FernNaturalSeen;Changed+=New.FernNaturalAdjusted;
        std::printf("tile=%d,%d seen=%u changed=%u prior_width=%.3f new_width=%.3f\n",K.first,K.second,New.FernNaturalSeen,New.FernNaturalAdjusted,New.FernOldMaxWidth,New.FernNewMaxWidth);
    }
    assert(Seen>0&&Changed>0);
    std::printf("fern=%u changed=%u bank_juvenile=%u bank_hero=%u forest_juvenile=%u forest_hero=%u species_claim=0\n",Seen,Changed,BankJ,BankH,ForestJ,ForestH);
}
