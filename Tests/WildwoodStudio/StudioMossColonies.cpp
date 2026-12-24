#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace A=WildwoodStudio::ForestArt;
using A::Role;
static A::Site Bank(double x,double y) {
    const double gx=.08,gy=.02,n=std::sqrt(1.+gx*gx+gy*gy);
    return {true,20.+gx*x+gy*y,0.,-gx/n,-gy/n,1./n,std::hypot(gx,gy),.91,.28,.81,.7,.15,3.,false,false};
}
int main(){
    constexpr std::uint64_t seed=0x57494c44574f4f44ull;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    auto old=NativeGroundReadbackFixture();PopulateCC0ActualBounds(old);old.SpatialLayers=true;old.GeologicalLayers=true;
    old.Scans[unsigned(Role::AspenYoung)][0]={1.78753,1.78271,4.99879};old.Scans[unsigned(Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    old.Scans[unsigned(Role::AlderYoung)][0]={.89097,.77872,.97941};old.Scans[unsigned(Role::AlderYoung)][1]={1.35825,1.59319,1.02252};old.Scans[unsigned(Role::AlderYoung)][2]={.37996,.38006,.41616};
    auto trial=old;trial.MossColonies=true;
    const auto wet=[](double x,double y){auto h=Bank(x,y);h.Wet=true;h.WaterDepthM=.02;return h;};
    const auto dry=[](double x,double y){auto h=Bank(x,y);h.Moisture=.25;return h;};
    const auto bright=[](double x,double y){auto h=Bank(x,y);h.Exposure=.9;return h;};
    assert(A::MossMicroHabitat(Bank(0,0))&&!A::MossMicroHabitat(wet(0,0))&&!A::MossMicroHabitat(dry(0,0))&&!A::MossMicroHabitat(bright(0,0)));
    auto check=[&](const auto& sample,int tx,int ty,std::set<std::uint64_t>& ids){
        const auto base=A::PlanTile(seed,tx,ty,sample,A::NoExtraClearance{},&old);
        const auto now=A::PlanTile(seed,tx,ty,sample,A::NoExtraClearance{},&trial);
        const auto repeat=A::PlanTile(seed,tx,ty,sample,A::NoExtraClearance{},&trial);
        const auto far=A::PlanTile(seed,tx,ty,sample,A::NoExtraClearance{},&trial,false,true,true);
        assert(now.Items==repeat.Items&&now.MossColonyRequested==repeat.MossColonyRequested);
        auto retained=now.Items;std::erase_if(retained,[](const auto& p){return p.MossColony!=A::MossNiche::None;});
        assert(retained==base.Items);
        std::erase_if(retained,[](const auto& p){return !A::FarLayer(p);});assert(retained==far.Items);
        assert(now.Truncated==base.Truncated&&now.Items.size()<=A::TileBudget&&now.MossColonyAccepted<=A::MossColonyTileBudget);
        assert(now.MossColonyAccepted+now.MossColonyRejected==now.MossColonyRequested);
        assert(now.CC0Requested==base.CC0Requested+now.MossColonyRequested&&now.CC0BudgetRejected==base.CC0BudgetRejected+now.MossColonyRejected);
        unsigned admitted=0;std::set<std::uint64_t> colonies;unsigned kinds[5]={};
        for(const auto& p:now.Items)if(p.MossColony!=A::MossNiche::None){
            ++admitted;assert(ids.insert(p.Id).second&&A::Owns(p,tx,ty)&&!A::FarLayer(p));colonies.insert(p.AssemblyId);++kinds[unsigned(p.MossColony)];
            const auto h=sample(p.X,p.Y);const auto* dims=trial.Scan(p.Kind,p.Variant);
            assert(dims&&p.Kind==Role::LivingMoss&&p.Interaction==A::Contact::Rooted&&A::MossMicroHabitat(h)&&A::MossMicroSupport(p,*dims,h,sample));
            assert(p.Scale>=.89&&p.Scale<=1.12&&std::abs(p.Z+p.EmbedM-h.HeightM)<1.e-8);
            assert(p.X>=tx*16.+.9&&p.X<tx*16.+15.1&&p.Y>=ty*16.+.9&&p.Y<ty*16.+15.1);
            if(p.MossColony==A::MossNiche::Bank)assert(!p.ParentId&&h.Moisture>=.59);
            else assert(p.ParentId!=0);
        }
        assert(admitted==now.MossColonyAccepted&&colonies.size()<=3);
        std::printf("tile=%d,%d base=%zu now=%zu requested=%u accepted=%u colonies=%zu bank=%u root=%u deadfall=%u rock=%u\n",tx,ty,base.Items.size(),now.Items.size(),now.MossColonyRequested,admitted,colonies.size(),kinds[1],kinds[2],kinds[3],kinds[4]);
        return admitted;
    };
    std::set<std::uint64_t> ids;unsigned synthetic=0;
    for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i)synthetic+=check(Bank,i,j,ids);
    assert(synthetic>0);
    WildwoodStudio::TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(recipe,true,true));
    WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan plan;assert(WildwoodStudio::BuildStudioAdaptive(field,mesh,plan));
    const auto physical=[&](double a,double b){
        const auto q=mesh.Query(a,b);if(!q.Valid||std::abs(a)>=256.||std::abs(b)>=256.)return A::Site{};
        return A::Site{true,q.HeightM,q.DepthM,q.NX,q.NY,q.NZ,std::hypot(q.NX,q.NY)/q.NZ,q.Moisture,q.Exposure,q.Canopy,q.Fern,q.Rock,q.DrainageM,q.Channel,q.Wet};
    };
    ids.clear();unsigned actual=0;
    // Actual native Bank and Forest anchors and their immediate dry neighboring tiles.
    for(const auto& tile:{std::pair{0,11},std::pair{-1,11},std::pair{1,11},std::pair{0,10},std::pair{0,12},std::pair{-4,-7},std::pair{-3,-7},std::pair{-4,-6},std::pair{-5,-7},std::pair{-4,-8}})
        actual+=check(physical,tile.first,tile.second,ids);
    assert(actual>0);std::printf("Actual physical neighborhood native-scale moss candidates=%u (portable plan; render NOT RUN)\n",actual);
}
