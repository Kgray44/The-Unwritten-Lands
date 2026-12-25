#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace A=WildwoodStudio::ForestArt;
static A::Site Shade(double x,double y){return {true,10.+.02*x+.01*y,0.,-.02/std::sqrt(1.0005),-.01/std::sqrt(1.0005),1./std::sqrt(1.0005),.022361,.80,.20,.81,.75,.10,9.,false,false};}
static void Check(const A::TilePlan& p){
    assert(p.ShadePresentation.size()<=A::ShadeCoverageCap&&p.ShadePresentation.size()==p.ShadeCoverageFootprints.size());
    assert(p.ShadeTargetCells<=unsigned(std::ceil(.35*double(p.ShadeEligibleCells)))&&p.ShadeTargetCells>=unsigned(std::floor(.20*double(p.ShadeEligibleCells))));
    assert(p.ShadeAfterCells>=p.ShadeBeforeCells&&p.ShadeAfterCells<=p.ShadeEligibleCells&&p.Items.size()<=A::TileBudget);
    auto covered=p.ShadeCoverageBeforeMask;unsigned n=0;for(auto b:covered)if(b)++n;assert(n==p.ShadeBeforeCells);
    std::set<std::uint64_t> ids;std::array<unsigned,4> roles{};
    for(std::size_t i=0;i<p.ShadePresentation.size();++i){const auto& q=p.ShadePresentation[i];assert(ids.insert(q.Id).second&&q.Interaction==A::Contact::Rooted&&q.Group==A::Assembly::ShadeCoverage&&q.Kind!=A::Role::Grass&&q.Scale>=.86&&q.Scale<=1.04&&A::Owns(q,p.X,p.Y));++roles[A::ShadeRoleIndex(q.Kind)];for(unsigned c:p.ShadeCoverageFootprints[i]){assert(c<covered.size());if(!covered[c]){covered[c]=true;++n;}}}
    assert(n==p.ShadeAfterCells&&roles==p.ShadePresentationRoles);
}
int main(){
    constexpr std::uint64_t Seed=UINT64_C(0x57494c44574f4f44);auto metrics=NativeGroundReadbackFixture();PopulateCC0ActualBounds(metrics);metrics.CC0Production=true;metrics.ShadeCoverage=true;metrics.SpatialLayers=true;metrics.GeologicalLayers=true;
    // Exact current d19f native young/Alder dimensions, not legacy design placeholders.
    metrics.Scans[unsigned(A::Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};metrics.Scans[unsigned(A::Role::AspenYoung)][0]={1.78753,1.78271,4.99879};
    metrics.Scans[unsigned(A::Role::AlderYoung)][0]={.89097,.77872,.97941};metrics.Scans[unsigned(A::Role::AlderYoung)][1]={1.35825,1.59319,1.02252};metrics.Scans[unsigned(A::Role::AlderYoung)][2]={.37996,.38006,.41616};
    // A moist habitat without actual crowns is intentionally nearly full sun.
    // Synthetic shade fixture supplies four explicitly placed real measured
    // Spruce A crown envelopes, with their trunk clearances still active.
    std::vector<A::Placement> crowns;
    for(unsigned i=0;i<4;++i){A::Placement tree;tree.Id=100+i;tree.Kind=A::Role::Spruce;tree.Variant=0;tree.X=4.+8.*double(i%2);tree.Y=4.+8.*double(i/2);tree.Scale=1.;tree.HeelRadiusM=.35;tree.Interaction=A::Contact::Trunk;crowns.push_back(tree);}
    assert(A::GroundLightAt(4.,4.,Shade(4.,4.),metrics,{}, {})>.78);
    assert(A::GroundLightAt(4.,4.,Shade(4.,4.),metrics,crowns,{})<.20);
    std::setvbuf(stdout,nullptr,_IONBF,0);

    A::TilePlan noCrown;A::PlanShadeCoverage(noCrown,Seed,Shade,A::NoExtraClearance{},metrics,{},{});assert(noCrown.ShadeEligibleCells==0&&noCrown.ShadePresentation.empty());
    A::TilePlan p;A::PlanShadeCoverage(p,Seed,Shade,A::NoExtraClearance{},metrics,crowns,{});std::printf("synthetic actual-crown fixture eligible=%u target=%u before=%u after=%u extra=%zu\n",p.ShadeEligibleCells,p.ShadeTargetCells,p.ShadeBeforeCells,p.ShadeAfterCells,p.ShadePresentation.size());Check(p);assert(p.ShadeAfterCells>p.ShadeBeforeCells);A::TilePlan repeat;A::PlanShadeCoverage(repeat,Seed,Shade,A::NoExtraClearance{},metrics,crowns,{});assert(p.ShadePresentation==repeat.ShadePresentation&&p.ShadeCoverageFootprints==repeat.ShadeCoverageFootprints);
    auto wet=[](double x,double y){auto h=Shade(x,y);h.Wet=true;return h;};A::TilePlan absent;A::PlanShadeCoverage(absent,Seed,wet,A::NoExtraClearance{},metrics,crowns,{});assert(absent.ShadePresentation.empty()&&absent.ShadeEligibleCells==0);
    auto ordinary=metrics;ordinary.ShadeCoverage=false;
    WildwoodStudio::TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(recipe,true,true));WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan plan;assert(WildwoodStudio::BuildStudioAdaptive(field,mesh,plan));
    const auto physical=[&](double x,double y){const auto q=mesh.Query(x,y);if(!q.Valid)return A::Site{};return A::Site{true,q.HeightM,q.DepthM,q.NX,q.NY,q.NZ,std::hypot(q.NX,q.NY)/q.NZ,q.Moisture,q.Exposure,q.Canopy,q.Fern,q.Rock,q.DrainageM,q.Channel,q.Wet};};
    unsigned count=0,eligible=0,target=0,before=0,after=0;std::array<unsigned,4> roles{};
    for(int y=-5;y<=-3;++y)for(int x=7;x<=9;++x){
        const auto old=A::PlanTile(Seed,x,y,physical,A::NoExtraClearance{},&ordinary);const auto next=A::PlanTile(Seed,x,y,physical,A::NoExtraClearance{},&metrics);Check(next);assert(next.Items==old.Items&&next.Truncated==old.Truncated&&old.ShadePresentation.empty());
        std::printf("actual geography tile=%d,%d canonical=%zu eligible=%u target=%u before=%u after=%u extra=%zu\n",x,y,old.Items.size(),next.ShadeEligibleCells,next.ShadeTargetCells,next.ShadeBeforeCells,next.ShadeAfterCells,next.ShadePresentation.size());count+=unsigned(next.ShadePresentation.size());eligible+=next.ShadeEligibleCells;target+=next.ShadeTargetCells;before+=next.ShadeBeforeCells;after+=next.ShadeAfterCells;for(unsigned i=0;i<4;++i)roles[i]+=next.ShadePresentationRoles[i];
    }
    assert(count>0&&after>before);std::printf("actual terrain portable presentation=%u eligible=%u target=%u baseline=%u after=%u fern=%u shrub=%u fringe=%u nettle=%u; union envelope not optical\n",count,eligible,target,before,after,roles[0],roles[1],roles[2],roles[3]);
}
