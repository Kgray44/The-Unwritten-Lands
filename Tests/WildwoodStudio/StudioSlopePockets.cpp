#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace A=WildwoodStudio::ForestArt;
using A::Role;
static A::Site Bench(double x,double y){
    const double gx=.63+.10*std::cos(x*1.7),gy=.04;
    const double n=std::sqrt(1.+gx*gx+gy*gy);
    return {true,20.+.63*x+.10/1.7*std::sin(x*1.7)+.04*y,0.,-gx/n,-gy/n,1./n,std::hypot(gx,gy),.48,.54,.38,.42,.42,20.,false,false};
}
int main(){
    constexpr std::uint64_t seed=0x57494c44574f4f44ull;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    auto old=NativeGroundReadbackFixture();PopulateCC0ActualBounds(old);old.SpatialLayers=true;old.GeologicalLayers=true;
    old.Scans[unsigned(Role::AspenYoung)][0]={1.78753,1.78271,4.99879};old.Scans[unsigned(Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    old.Scans[unsigned(Role::AlderYoung)][0]={.89097,.77872,.97941};old.Scans[unsigned(Role::AlderYoung)][1]={1.35825,1.59319,1.02252};old.Scans[unsigned(Role::AlderYoung)][2]={.37996,.38006,.41616};
    auto trial=old;trial.SlopePockets=true;
    const double x=A::Pi/(2.*1.7),y=0.;const auto center=Bench(x,y);
    assert(center.Slope>.57&&A::StableSlopePocket(center,x,y,Bench));
    const auto cliff=[](double a,double b){auto h=Bench(a,b);h.Slope=.92;h.NormalX=-.677;h.NormalY=0.;h.NormalZ=.736;return h;};
    const auto wet=[](double a,double b){auto h=Bench(a,b);h.Wet=true;h.WaterDepthM=.02;return h;};
    const auto rock=[](double a,double b){auto h=Bench(a,b);h.RockPotential=.96;return h;};
    const auto hollow=[&](double a,double b){auto h=Bench(a,b);if(std::hypot(a-x,b-y)>.1)h.HeightM-=.50;return h;};
    assert(!A::StableSlopePocket(cliff(x,y),x,y,cliff)&&!A::StableSlopePocket(wet(x,y),x,y,wet)&&!A::StableSlopePocket(rock(x,y),x,y,rock)&&!A::StableSlopePocket(center,x,y,hollow));
    auto check=[&](const auto& sample,int tx,int ty,std::set<std::uint64_t>& ids){
        const auto baseline=A::PlanTile(seed,tx,ty,sample,A::NoExtraClearance{},&old);
        const auto next=A::PlanTile(seed,tx,ty,sample,A::NoExtraClearance{},&trial);
        const auto far=A::PlanTile(seed,tx,ty,sample,A::NoExtraClearance{},&trial,false,true,true);
        auto retained=next.Items;std::erase_if(retained,[](const auto& p){return p.SlopePocket;});assert(retained==baseline.Items);
        std::erase_if(retained,[](const auto& p){return !A::FarLayer(p);});assert(retained==far.Items);
        assert(next.Truncated==0&&next.Items.size()<=A::TileBudget&&next.SlopePocketAccepted<=24&&next.SlopePocketRequested>=next.SlopePocketAccepted);
        unsigned admitted=0;
        for(const auto& p:next.Items)if(p.SlopePocket){
            ++admitted;assert(ids.insert(p.Id).second&&A::Owns(p,tx,ty)&&!A::FarLayer(p));
            const auto h=sample(p.X,p.Y);assert(A::StableSlopePocket(h,p.X,p.Y,sample));
            assert(p.Kind==Role::Grass||p.Kind==Role::Fern);assert(p.Interaction==A::Contact::Rooted&&trial.Scan(p.Kind,p.Variant));
            assert(p.Scale>=.86&&p.Scale<=1.14&&std::abs(p.Z+p.EmbedM-h.HeightM)<1.e-8);
        }
        assert(admitted==next.SlopePocketAccepted);
        std::printf("tile=%d,%d old=%zu trial=%zu requested=%u pockets=%u\n",tx,ty,baseline.Items.size(),next.Items.size(),next.SlopePocketRequested,admitted);
        return admitted;
    };
    std::set<std::uint64_t> ids;unsigned synthetic=0;
    for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i)synthetic+=check(Bench,i,j,ids);
    assert(synthetic>0);std::printf("Synthetic stable ledges pockets=%u\n",synthetic);
    // Same actual native adaptive terrain field and seed; run only on a
    // separately granted portable worker. This is a physical mesh query,
    // NOT an optical ray through rendered foliage or native pixel proof.
    WildwoodStudio::TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    WildwoodStudio::TerrainField field;assert(field.Build(recipe,true,true));
    WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan plan;assert(WildwoodStudio::BuildStudioAdaptive(field,mesh,plan));
    assert(mesh.Vertices().size()==751025&&mesh.Indices().size()==4500000);
    const auto physical=[&](double a,double b){
        const auto q=mesh.Query(a,b);if(!q.Valid||std::abs(a)>=256.||std::abs(b)>=256.)return A::Site{};
        return A::Site{true,q.HeightM,q.DepthM,q.NX,q.NY,q.NZ,std::hypot(q.NX,q.NY)/q.NZ,q.Moisture,q.Exposure,q.Canopy,q.Fern,q.Rock,q.DrainageM,q.Channel,q.Wet};
    };
    ids.clear();unsigned actual=0;
    for(const auto tile:{std::pair{-7,-7},std::pair{-7,-6},std::pair{-7,-5},std::pair{-8,-7},std::pair{-8,-6},std::pair{-8,-5},std::pair{-6,-6},std::pair{-6,-5}}){
        actual+=check(physical,tile.first,tile.second,ids);
        unsigned dry=0,steep=0,pocket=0,cliffCount=0;double sum=0.;
        for(double b=.25;b<16.;b+=.5)for(double a=.25;a<16.;a+=.5){
            const double px=tile.first*16.+a,py=tile.second*16.+b;const auto q=physical(px,py);
            if(!q.Valid||q.Wet)continue;++dry;sum+=q.Slope;steep+=unsigned(q.Slope>.57);cliffCount+=unsigned(q.Slope>.76||q.RockPotential>.78);
            pocket+=unsigned(A::StableSlopePocket(q,px,py,physical));
        }
        std::printf("physical tile=%d,%d dry=%u mean_grade=%.4f old_slope_rejected=%u sheer_or_rock=%u shelf_supported=%u\n",tile.first,tile.second,dry,dry?sum/dry:0.,steep,cliffCount,pocket);
    }
    std::printf("Actual suspected slope tiles candidate pockets=%u (portable physical plan; not render acceptance)\n",actual);
    const double yaw=158.68013*A::Pi/180.,pitch=-4.*A::Pi/180.;
    for(const auto pix:{std::pair{575,115},std::pair{640,140},std::pair{675,165},std::pair{600,195},std::pair{695,225}}){
        const double sx=(pix.first-640.)/640.,sy=(360.-pix.second)/640.;
        const double dx=std::cos(yaw)*std::cos(pitch)-sx*std::sin(yaw)-sy*std::cos(yaw)*std::sin(pitch);
        const double dy=std::sin(yaw)*std::cos(pitch)+sx*std::cos(yaw)-sy*std::sin(yaw)*std::sin(pitch);
        const double dz=std::sin(pitch)+sy*std::cos(pitch);
        for(double t=.25;t<240.;t+=.25){const double px=-52.979788+t*dx,py=-105.178738+t*dy,pz=7.997368+t*dz;const auto q=physical(px,py);
            if(!q.Valid)break;if(pz<=q.HeightM){std::printf("ground-only ray pixel=%d,%d distance_param=%.2f xy=%.3f,%.3f grade=%.4f moisture=%.3f rock=%.3f canopy=%.3f\n",pix.first,pix.second,t,px,py,q.Slope,q.Moisture,q.RockPotential,q.CanopyPotential);break;}}
    }
}
