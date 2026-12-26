#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiBloomPockets.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
using namespace WildwoodStudio;
namespace B=Verdant::Zephyr::HanamiGround::Bloom;
namespace G=Verdant::Zephyr::HanamiGround;
namespace H=Unwritten::Hanami;
static void Check(bool ok,const char* m){if(!ok){std::fprintf(stderr,"FAIL %s\\n",m);std::exit(1);}}
struct Site {
    bool Valid=true,Wet=false,Channel=false;
    double HeightM=0.,WaterDepthM=0.,Slope=0.,NormalX=0.,NormalY=0.,NormalZ=1.,RockPotential=.1,Moisture=.6,Exposure=.25,CanopyPotential=.8,DrainageDistanceM=4.;
    struct Habitat{double HanamiFloor=1.;} Biome;
};
static void Verify(const B::PlanResult& p,int tx,int ty){
    Check(p.Tokens.size()<=B::TileCap,"bounded tile");
    std::set<std::uint64_t> ids;std::map<std::uint64_t,unsigned> reserves;double projected=0.;
    for(std::size_t i=0;i<p.Tokens.size();++i){const auto& a=p.Tokens[i];Check(a.Id&&a.Tree&&a.Variant<3&&a.Pocket&&ids.insert(a.Id).second&&++reserves[a.Tree]<=G::InitialSeasonReserve,"stable original finite token");
      Check(a.X>=tx*16.+B::MinSeparationM*.5&&a.X<(tx+1)*16.-B::MinSeparationM*.5&&a.Y>=ty*16.+B::MinSeparationM*.5&&a.Y<(ty+1)*16.-B::MinSeparationM*.5,"signed tile inset");
      projected+=B::SourceProjectedM2[a.Variant];
      for(std::size_t j=0;j<i;++j)Check(std::hypot(a.X-p.Tokens[j].X,a.Y-p.Tokens[j].Y)>=B::MinSeparationM,"actual source radius separation");
    }
    Check(std::abs(projected-p.SourceProjectedM2)<1.e-9,"actual original projected geometry sum");
}
int main(int argc,char** argv){
    Check(argc==2,"actual prior native source root TSV required");
    const auto clear=[](double,double){return true;};const auto sample0=[](double,double){return Site{};};
    const std::vector<G::Crown> roots{{123,8.,8.,true}};
    const auto q=B::PlanPockets(0,0,roots,sample0,clear);Verify(q,0,0);
    const auto repeat=B::PlanPockets(0,0,roots,sample0,clear);Check(q.Tokens.size()==repeat.Tokens.size(),"repeat size");
    unsigned core=0;std::map<std::uint64_t,double> areas;
    for(std::size_t i=0;i<q.Tokens.size();++i){const auto&a=q.Tokens[i];const auto&b=repeat.Tokens[i];Check(a.Id==b.Id&&a.X==b.X&&a.Y==b.Y&&a.Yaw==b.Yaw,"repeat exact");if(a.Core){++core;areas[a.Pocket]+=B::SourceProjectedM2[a.Variant];}}
    double peak=0.;for(const auto& a:areas)peak=std::max(peak,a.second/B::NominalPocketM2);
    Check(core>=500&&q.Pockets==4&&peak>=.05,"coherent eligible concentrated source geometry");
    const auto wet=[](double,double){Site h;h.Wet=true;return h;};
    const auto outside=[](double,double){Site h;h.Biome.HanamiFloor=0.;return h;};
    Check(B::PlanPockets(0,0,roots,wet,clear).Tokens.empty()&&B::PlanPockets(0,0,roots,outside,clear).Tokens.empty()&&B::PlanPockets(0,0,{},sample0,clear).Tokens.empty(),"wet/outside/absent native root denied");
    std::ifstream input(argv[1]);std::vector<G::Crown> actual;std::string id;double x=0.,y=0.,radius=0.;
    while(input>>id>>x>>y>>radius){Check(id.size()==16&&std::isfinite(x+y+radius)&&radius>0.,"actual prior exact root row");actual.push_back({std::stoull(id,nullptr,16),x,y,true});}
    Check(actual.size()==274,"actual prior native source roster");
    TerrainRecipe spec;spec.Version=RosewaterTerrainVersion;spec.Seed=UINT64_C(0x48414e414d493031);spec.HalfExtentM=256.;spec.ReliefM=84.;spec.MicroReliefM=.42;spec.FineReliefM=.055;
    TerrainField field;Check(field.Build(spec),"actual Rosewater source field");const auto& layout=field.GetRosewaterLayout();
    const auto source=[&](double X,double Y){return field.SampleMesh(X,Y,1.);};const auto walk=Rosewater::FindWalk(layout,source);Check(walk.Found&&walk.MeadowFound,"actual source geography");
    const auto pt=[](const Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};H::RegionAnchors a;
    a.First={pt(walk.Approach),pt(walk.Grove),pt(walk.Bank),pt(walk.WetReach),pt(walk.Meadow),true,true,false,false,false};
    a.IslandCrown=pt(layout.IslandCrown);a.Ridge=pt(layout.Ridge);a.ActualIslandDry=H::Dry(source(a.IslandCrown.X,a.IslandCrown.Y));a.ActualRidgeDry=H::Dry(source(a.Ridge.X,a.Ridge.Y));
    const auto outlet=layout.Local(layout.OutletSill.X,layout.OutletSill.Y);
    for(double d:{6.,-6.,9.,-9.,12.,-12.}){const auto point=layout.World(outlet.X+d,outlet.Y);const auto bankSite=source(point.X,point.Y);if(H::Dry(bankSite)){a.OutletBank={point.X,point.Y,bankSite.HeightM};a.ActualOutletDry=true;break;}}
    const auto recipe=H::AuthorRosewaterInteriorCohorts(spec,a,layout,source);Check(recipe&&recipe->Name=="rosewater-hollow-v7","exact V7 source");
    BiomePopulation::Frozen biome;Check(biome.Begin(*recipe,spec,H::YoshinoLineage,true),"actual named habitat");
    AdaptiveMesh mesh;AdaptivePlan plan;Check(BuildStudioAdaptive(field,mesh,plan),"actual unchanged shared terrain");
    const auto physical=[&](double X,double Y){TerrainSample h;const auto q=mesh.Query(X,Y);if(!q.Valid)return h;
      h.Valid=true;h.HeightM=q.HeightM;h.WaterSurfaceM=q.WaterM;h.WaterDepthM=q.DepthM;h.Wet=q.Wet;h.Channel=q.Channel;h.NormalX=q.NX;h.NormalY=q.NY;h.NormalZ=q.NZ;h.Slope=std::hypot(q.NX,q.NY)/q.NZ;h.Moisture=q.Moisture;h.Exposure=q.Exposure;h.CanopyPotential=q.Canopy;h.FernPotential=q.Fern;h.RockPotential=q.Rock;h.DrainageDistanceM=q.DrainageM;return h;};
    const auto sample=[&](double X,double Y){return biome.Sample(field,X,Y,physical(X,Y));};
    std::set<std::pair<int,int>> visited;std::set<std::uint64_t> ids;unsigned counts=0,cores=0,positive=0;double maxLocal=0.,projected=0.;
    for(const auto& point:{walk.Approach,walk.Grove,walk.Bank}){
        const int tx=int(std::floor(point.X/16.)),ty=int(std::floor(point.Y/16.));
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            const int tileX=tx+dx,tileY=ty+dy;if(!visited.insert({tileX,tileY}).second)continue;
            const auto p=B::PlanPockets(tileX,tileY,actual,sample,clear);Verify(p,tileX,tileY);
            std::map<std::uint64_t,double> pocketArea;
            for(const auto& t:p.Tokens){Check(ids.insert(t.Id).second&&B::Dry(sample(t.X,t.Y)),"actual mapped unique dry source token");if(t.Core){++cores;pocketArea[t.Pocket]+=B::SourceProjectedM2[t.Variant];}}
            for(const auto& row:pocketArea)maxLocal=std::max(maxLocal,row.second/B::NominalPocketM2);
            counts+=unsigned(p.Tokens.size());positive+=unsigned(!p.Tokens.empty());projected+=p.SourceProjectedM2;
        }}
    std::printf("BLOOM_POCKET_ACTUAL_SOURCE tiles=%zu positive=%u tokens=%u core=%u projected_m2=%.6f peak_core_projection=%.6f native=0\\n",visited.size(),positive,counts,cores,projected,maxLocal);
    Check(counts>=1000&&cores>=500&&positive>=3&&maxLocal>=.05,"actual mapped eligible concentration; native masked optical proof pending");
}
