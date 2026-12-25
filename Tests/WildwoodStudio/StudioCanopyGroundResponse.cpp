#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace A=WildwoodStudio::ForestArt;
namespace E=WildwoodStudio::Ecology;
static A::Site Site(double x,double y){
    const double gx=.08,gy=.02,n=std::sqrt(1.+gx*gx+gy*gy);
    return {true,20.+gx*x+gy*y,0.,-gx/n,-gy/n,1./n,std::hypot(gx,gy),.62,.45,.80,.75,.10,20.,false,false};
}
int main(){
    constexpr auto seed=UINT64_C(0x57494c44574f4f44);
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto s=Site(0.,0.);
    auto prior=E::GroundCommunity(s,0.,.74,.7);
    for(unsigned i=1;i<=1000;++i){
        const auto r=E::GroundCommunity(s,i*.001,.74,.7);
        assert(r.Grass>=prior.Grass-1.e-10&&r.Fern<=prior.Fern+1.e-10&&r.RootedAdmission()<.90&&r.OpenLitter>0.);
        assert(r.Moss<=prior.Moss+1.e-10&&r.Nettle<=prior.Nettle+1.e-10);
        prior=r;
    }
    const auto dense=E::GroundCommunity(s,0.,.74,.7),edge=E::GroundCommunity(s,.5,.74,.7),field=E::GroundCommunity(s,1.,.74,.7);
    assert(field.Grass>12*dense.Grass&&dense.Fern>10*field.Fern&&edge.Shrub>3*dense.Shrub&&edge.Shrub>3*field.Shrub);
    auto wet=s;wet.Wet=true;assert(E::GroundCommunity(wet,1.,1.,1.).RootedAdmission()==0.);
    auto dry=s;dry.Moisture=.02;assert(E::GroundCommunity(dry,1.,.74,.7).Grass<field.Grass*.7);
    auto rock=s;rock.RockPotential=.95;assert(E::GroundCommunity(rock,1.,.74,.7).Grass<field.Grass*.3);
    auto steep=s;steep.Slope=.65;assert(E::GroundCommunity(steep,1.,.74,.7).RootedAdmission()==0.);
    auto old=NativeGroundReadbackFixture();PopulateCC0ActualBounds(old);old.SpatialLayers=true;old.GeologicalLayers=true;
    old.Scans[unsigned(A::Role::AspenYoung)][0]={1.78753,1.78271,4.99879};old.Scans[unsigned(A::Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    old.Scans[unsigned(A::Role::AlderYoung)][0]={.89097,.77872,.97941};old.Scans[unsigned(A::Role::AlderYoung)][1]={1.35825,1.59319,1.02252};old.Scans[unsigned(A::Role::AlderYoung)][2]={.37996,.38006,.41616};
    auto trial=old;trial.CanopyGroundResponse=true;
    A::Placement crown;crown.Kind=A::Role::Spruce;crown.Variant=0;crown.Scale=1.;crown.X=-2.;crown.Y=4.;
    const std::vector<A::Placement> crowns={crown},none;
    const double beneath=A::GroundLightAt(-2,4,s,trial,crowns,none),outside=A::GroundLightAt(15,4,s,trial,crowns,none);
    assert(outside>beneath+.60);
    for(double pos=-2.;pos<13.;pos+=.01)
        assert(std::abs(A::GroundLightAt(pos,4,s,trial,crowns,none)-A::GroundLightAt(pos+.001,4,s,trial,crowns,none))<.001);
    // Actual default seed and terrain mesh; holy grail is same world, richer
    // ecological mix. Portable geometry surrogate, not optical canopy proof.
    WildwoodStudio::TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    WildwoodStudio::TerrainField terrain;assert(terrain.Build(recipe,true,true));WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan adaptive;
    assert(WildwoodStudio::BuildStudioAdaptive(terrain,mesh,adaptive));
    const auto sample=[&](double x,double y){const auto q=mesh.Query(x,y);if(!q.Valid||std::abs(x)>=256.||std::abs(y)>=256.)return A::Site{};return A::Site{true,q.HeightM,q.DepthM,q.NX,q.NY,q.NZ,std::hypot(q.NX,q.NY)/q.NZ,q.Moisture,q.Exposure,q.Canopy,q.Fern,q.Rock,q.DrainageM,q.Channel,q.Wet};};
    std::size_t totalBase=0,totalTrial=0;
    unsigned grass[3]={},ferns[3]={},flowers[3]={},shrubs[3]={},moss[3]={},nettle[3]={},sampled[3]={},unplanted[3]={};
    for(const auto& tile:{std::pair{-4,-7},std::pair{-3,-7},std::pair{-4,-6},std::pair{-5,-7},std::pair{-4,-8},std::pair{-9,-12},std::pair{0,11},std::pair{-1,11},std::pair{1,11},std::pair{0,10},std::pair{0,12},std::pair{-12,10}}){
        const auto base=A::PlanTile(seed,tile.first,tile.second,sample,A::NoExtraClearance{},&old);
        const auto next=A::PlanTile(seed,tile.first,tile.second,sample,A::NoExtraClearance{},&trial);
        const auto repeated=A::PlanTile(seed,tile.first,tile.second,sample,A::NoExtraClearance{},&trial);
        assert(next.Items==repeated.Items&&next.Items.size()<=A::TileBudget&&next.Truncated==0);
        const auto physical=[](const auto& src){auto p=src.Items;std::erase_if(p,[](const auto& item){return item.Interaction!=A::Contact::Trunk&&item.Interaction!=A::Contact::Obstacle&&!A::FarLayer(item);});return p;};
        assert(physical(base)==physical(next));
        for(unsigned b=0;b<3;++b){sampled[b]+=next.CanopyGroundOpportunity[b];unplanted[b]+=next.CanopyGroundUnplanted[b];}
        for(const auto& p:next.Items)if(p.GroundCanopyLight>=0.){
            const auto b=A::GroundLightBand(p.GroundCanopyLight);assert(p.Interaction==A::Contact::Rooted&&A::Owns(p,tile.first,tile.second));
            if(p.Kind==A::Role::Grass)++grass[b];else if(p.Kind==A::Role::Fern)++ferns[b];else if(p.Kind==A::Role::Flower)++flowers[b];
            else if(p.Kind==A::Role::ShrubMiddle||p.Kind==A::Role::ShrubFringe)++shrubs[b];else if(p.Kind==A::Role::LivingMoss)++moss[b];else if(p.Kind==A::Role::Nettle)++nettle[b];else assert(false);
        }
        totalBase+=base.Items.size();totalTrial+=next.Items.size();
        std::printf("tile=%d,%d base=%zu trial=%zu candidates=%u,%u,%u\n",tile.first,tile.second,base.Items.size(),next.Items.size(),next.CanopyGroundOpportunity[0],next.CanopyGroundOpportunity[1],next.CanopyGroundOpportunity[2]);
    }
    for(unsigned b=0;b<3;++b)std::printf("band=%u sampled=%u unplanted=%u grass=%u fern=%u flowers=%u shrubs=%u nettle=%u moss=%u\n",b,sampled[b],unplanted[b],grass[b],ferns[b],flowers[b],shrubs[b],nettle[b],moss[b]);
    std::printf("Total base=%zu trial=%zu\n",totalBase,totalTrial);assert(totalTrial*100>=totalBase*88);
    auto floorPrior=E::GroundCommunity(s,0.,.74,.7,.85);for(unsigned i=1;i<=1000;++i){auto f=E::GroundCommunity(s,i*.001,.74,.7,.85);assert(f.Grass>=floorPrior.Grass-1.e-10&&f.Fern<=floorPrior.Fern+1.e-10&&f.RootedAdmission()>=.84);floorPrior=f;}
    assert(sampled[0]>0&&sampled[2]>0&&grass[2]>0&&ferns[0]>0);
    assert(double(grass[2])/sampled[2]>double(grass[0])/sampled[0]);
}
