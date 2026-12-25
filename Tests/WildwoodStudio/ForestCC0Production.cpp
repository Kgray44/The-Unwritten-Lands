#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
namespace A=WildwoodStudio::ForestArt;
using A::Role;
int main(){
    auto base=NativeGroundReadbackFixture(),cc=base;PopulateCC0ActualBounds(cc);
    constexpr auto seed=0x57494c44574f4f44ull;
    const auto sample=[](double x,double y){const double drain=std::abs(x),damp=.62+.25*std::sin(x*.07+y*.13),light=.44+.24*std::cos(y*.07);return A::Site{true,12.+.09*x,drain<1.4?.25:0.,-.0896377,0.,.995974,.09,damp,light,.83,.76,.29,drain,drain<1.4,drain<1.4};};
    const auto clear=[](const A::Placement& p){return std::abs(p.Y-12.)>1.+p.HeelRadiusM;};
    std::array<unsigned,unsigned(Role::Count)> count{};
    std::set<std::uint64_t> ids;std::map<std::uint64_t,A::Placement> all;
    unsigned regions=0,attempts=0,rejected=0,massBase=0,massNew=0;
    for(int j=-4;j<4;++j)for(int i=-4;i<4;++i){
        auto before=A::PlanTile(seed,i,j,sample,clear,&base),after=A::PlanTile(seed,i,j,sample,clear,&cc);
        auto far=A::PlanTile(seed,i,j,sample,clear,&cc,false);
        assert(after.Truncated==0&&after.Items.size()<=A::TileBudget);
        assert(A::PlanTile(seed,i,j,sample,clear,&cc).Items==after.Items);
        unsigned found=0,optional=0;
        for(const auto& p:before.Items){massBase+=unsigned(p.Group==A::Assembly::GroundMass);if(A::Mature(p.Kind)){const auto n=std::find(after.Items.begin(),after.Items.end(),p);assert(n!=after.Items.end());assert(std::find(far.Items.begin(),far.Items.end(),p)!=far.Items.end());}}
        for(const auto& p:after.Items){assert(ids.insert(p.Id).second&&A::Owns(p,i,j)&&clear(p));all.emplace(p.Id,p);++count[unsigned(p.Kind)];massNew+=unsigned(p.Group==A::Assembly::GroundMass);
            if(!A::CC0(p.Kind))continue;
            ++found;const auto h=sample(p.X,p.Y);const auto* d=cc.Scan(p.Kind,p.Variant);assert(d&&h.Valid&&!h.Wet&&!h.Channel&&h.DrainageDistanceM>=1.7&&std::abs(h.HeightM-p.EmbedM-p.Z)<1.e-9);
            if(A::CC0Living(p.Kind)){++optional;assert(p.Group==A::Assembly::CC0Visual&&p.Interaction==A::Contact::Rooted&&p.Scale>=.92&&p.Scale<=1.08&&p.TargetLengthM==0.);}
            else{assert(p.Interaction==A::Contact::Obstacle&&A::FittedLong(p)&&WildwoodStudio::Ecology::FitsAxis(sample,h,p.X,p.Y,p.FootprintYaw,p.HalfLengthM,p.HalfWidthM,.22));}
        }
        assert(optional+after.CC0BudgetRejected==after.CC0Requested);regions+=unsigned(found>0);attempts+=after.CC0Requested;rejected+=after.CC0BudgetRejected;
    }
    for(const auto& pair:all){const auto& p=pair.second;if(A::CC0Living(p.Kind)&&p.ParentId&&std::abs(p.X)<40.&&std::abs(p.Y)<40.){auto parent=all.find(p.ParentId);assert(parent!=all.end()&&A::Mature(parent->second.Kind)&&parent->second.AssemblyId==p.AssemblyId);}}
    std::printf("64 signed tiles: new roles regions=%u nominations=%u rejected=%u broad mass=%u to %u; medium=%u fringe=%u nettle=%u moss=%u log=%u root=%u\n",regions,attempts,rejected,massBase,massNew,count[unsigned(Role::ShrubMiddle)],count[unsigned(Role::ShrubFringe)],count[unsigned(Role::Nettle)],count[unsigned(Role::LivingMoss)],count[unsigned(Role::ScanDeadfall)],count[unsigned(Role::ScanRoot)]);
    assert(regions>=32&&attempts>100&&massNew>=massBase*8/10);
    assert(count[unsigned(Role::ScanDeadfall)]>0&&count[unsigned(Role::ScanRoot)]>0);
    assert(count[unsigned(Role::ShrubMiddle)]>0&&count[unsigned(Role::ShrubFringe)]>0&&count[unsigned(Role::Nettle)]>0&&count[unsigned(Role::LivingMoss)]>0);
    WildwoodStudio::TerrainRecipe recipe;recipe.Seed=seed;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.MicroReliefM=.42;recipe.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(recipe));
    const auto actual=[&](double x,double y){return A::FromTerrain(field.SampleMesh(x,y,1.));};
    unsigned actualRegions=0,actualCount=0;
    for(const auto t:{std::pair{-3,-6},std::pair{-2,-6},std::pair{-4,-5},std::pair{-3,-5},std::pair{2,2},std::pair{5,1},std::pair{-7,4},std::pair{8,-4}}){
        auto plan=A::PlanTile(seed,t.first,t.second,actual,A::NoExtraClearance{},&cc);unsigned n=0;assert(plan.Truncated==0);
        for(const auto& p:plan.Items)if(A::CC0(p.Kind)){++n;const auto h=actual(p.X,p.Y);assert(h.Valid&&!h.Wet&&!h.Channel&&h.WaterDepthM<=.001);}
        actualRegions+=unsigned(n>0);actualCount+=n;
    }
    std::printf("actual generated terrain: %u/8 sampled regions have new source roles, %u instances\n",actualRegions,actualCount);
    assert(actualRegions>=4&&actualCount>10);
}
