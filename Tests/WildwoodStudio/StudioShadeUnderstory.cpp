#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace A=WildwoodStudio::ForestArt;
static A::Site Shade(double x,double y){return {true,10.+.02*x+.01*y,0.,-.02/std::sqrt(1.0005),-.01/std::sqrt(1.0005),1./std::sqrt(1.0005),.022361,.80,.20,.81,.75,.10,9.,false,false};}
int main(){
    constexpr std::uint64_t Seed=UINT64_C(0x57494c44574f4f44);
    const auto h=Shade(0.,0.);const auto dark=A::ShadeUnderstoryWeights(h,.12,.82),mid=A::ShadeUnderstoryWeights(h,.55,.82),open=A::ShadeUnderstoryWeights(h,.92,.82);
    assert(dark[0]>mid[0]&&dark[1]<mid[1]&&dark[3]<mid[3]&&open[0]==0.&&open[1]==0.&&open[2]==0.&&open[3]==0.);
    auto wet=h;wet.Wet=true;assert((A::ShadeUnderstoryWeights(wet,.2,.8)==std::array<double,4>{}));
    auto rock=h;rock.RockPotential=.9;assert((A::ShadeUnderstoryWeights(rock,.2,.8)==std::array<double,4>{}));
    auto metrics=NativeGroundReadbackFixture();PopulateCC0ActualBounds(metrics);metrics.CC0Production=true;metrics.ShadeUnderstory=true;metrics.SpatialLayers=true;metrics.GeologicalLayers=true;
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

    A::TilePlan noCrown;A::AppendShadeUnderstory(noCrown,Seed,Shade,A::NoExtraClearance{},metrics,{},{});assert(noCrown.Items.empty());
    A::TilePlan p;A::AppendShadeUnderstory(p,Seed,Shade,A::NoExtraClearance{},metrics,crowns,{});std::printf("synthetic actual-crown fixture requested=%u accepted=%u\n",p.ShadeUnderstoryRequested,p.ShadeUnderstoryAccepted);assert(p.ShadeUnderstoryAccepted>0&&p.ShadeUnderstoryAccepted<=A::ShadeUnderstoryCap&&p.ShadeUnderstoryEnvelopeM2>0.);
    A::TilePlan repeat;A::AppendShadeUnderstory(repeat,Seed,Shade,A::NoExtraClearance{},metrics,crowns,{});assert(p.Items==repeat.Items);
    std::set<std::uint64_t> ids;for(const auto& q:p.Items){assert(ids.insert(q.Id).second&&q.Interaction==A::Contact::Rooted&&q.Group==A::Assembly::ShadeUnderstory&&q.Kind!=A::Role::Grass&&q.Scale>=.86&&q.Scale<=1.04&&A::Owns(q,0,0));}
    auto ordinary=metrics;ordinary.ShadeUnderstory=false;
    WildwoodStudio::TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(recipe,true,true));WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan plan;assert(WildwoodStudio::BuildStudioAdaptive(field,mesh,plan));
    const auto physical=[&](double x,double y){const auto q=mesh.Query(x,y);if(!q.Valid)return A::Site{};return A::Site{true,q.HeightM,q.DepthM,q.NX,q.NY,q.NZ,std::hypot(q.NX,q.NY)/q.NZ,q.Moisture,q.Exposure,q.Canopy,q.Fern,q.Rock,q.DrainageM,q.Channel,q.Wet};};
    unsigned total=0;double envelope=0.;std::array<unsigned,4> roles{};for(int y=-6;y<=-2;++y)for(int x=6;x<=9;++x){
        const auto old=A::PlanTile(Seed,x,y,physical,A::NoExtraClearance{},&ordinary);const auto next=A::PlanTile(Seed,x,y,physical,A::NoExtraClearance{},&metrics);
        auto retained=next.Items;std::erase_if(retained,[](const auto& a){return a.Group==A::Assembly::ShadeUnderstory;});assert(retained==old.Items&&next.Truncated==old.Truncated&&next.Items.size()<=A::TileBudget);
        std::printf("actual geography tile=%d,%d canonical=%zu requested=%u extra=%u\n",x,y,old.Items.size(),next.ShadeUnderstoryRequested,next.ShadeUnderstoryAccepted);total+=next.ShadeUnderstoryAccepted;envelope+=next.ShadeUnderstoryEnvelopeM2;for(unsigned i=0;i<4;++i)roles[i]+=next.ShadeUnderstoryRoles[i];
    }
    assert(total>0);std::printf("woodland actual terrain portable extra=%u fern=%u shrub=%u fringe=%u nettle=%u ellipse_sum=%.4f m2 (not native or optical area)\n",total,roles[0],roles[1],roles[2],roles[3],envelope);
}
