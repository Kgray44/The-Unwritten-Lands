#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiDenseLitter.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
using namespace WildwoodStudio;
namespace D=DenseLitter;
namespace H=Unwritten::Hanami;
static void Check(bool ok,const char* m){if(!ok){std::fprintf(stderr,"FAIL %s\n",m);std::exit(1);}}
static void Verify(const D::Plan& p,const std::vector<D::Disc>& blocked){
    Check(p.Items.size()<=D::TileCap&&p.Triangles<=D::TriangleCap&&p.Requested==p.Rejected+p.Items.size(),"bounded exact source accounting");
    unsigned base=0,tri=0;double area=0.;std::vector<D::Disc> occupied;
    for(const auto& i:p.Items){
        const auto* form=Verdant::Arbor::Litter::Find(i.L.Code);const auto* src=D::Find(i.L.Code);
        Check(form&&src&&i.L.Id&&i.L.Scale>=form->MinScale&&i.L.Scale<=form->MaxScale,"original source identity/scale");
        const double radius=form->RadiusM*i.L.Scale;Check(D::Clear(i.L.X,i.L.Y,radius,blocked)&&D::Clear(i.L.X,i.L.Y,radius,occupied),"no footprint overlap");
        occupied.push_back({i.L.X,i.L.Y,radius});base+=unsigned(i.Base);tri+=src->Triangles;area+=src->ProjectedM2*i.L.Scale*i.L.Scale;
        Check(i.L.X-radius>=p.Tile.X*D::TileMetres&&i.L.X+radius<=(p.Tile.X+1)*D::TileMetres&&i.L.Y-radius>=p.Tile.Y*D::TileMetres&&i.L.Y+radius<=(p.Tile.Y+1)*D::TileMetres,"exact signed tile");
    }
    Check(base==std::min<unsigned>(unsigned(p.Items.size()),D::BaseCap)&&area==p.ProjectedM2&&tri==p.Triangles,"nested stable near/far source accounting");
}
int main(int argc,char** argv){
    Check(argc==2,"exact prior native root positions");
    const auto plane=[](double x,double y){ForestArt::Site h;h.Valid=true;h.HeightM=.02*x-.01*y;h.NormalX=-.02/std::sqrt(1.0005);h.NormalY=.01/std::sqrt(1.0005);h.NormalZ=1./std::sqrt(1.0005);h.Slope=std::sqrt(.0005);h.CanopyPotential=.85;h.Moisture=.72;h.Exposure=.22;h.RockPotential=.04;h.Biome.Active=true;h.Biome.HanamiFloor=.90;return h;};
    const std::vector<D::Disc> roots{{-2.,-2.,.10,true},{-2.,2.,.10,true},{2.,-2.,.10,true},{2.,2.,.10,true}};
    unsigned total=0;double best=0.;std::set<std::uint64_t> ids;
    for(int y=-2;y<=1;++y)for(int x=-2;x<=1;++x){
        const auto p=D::Build(91331,{x,y},plane,roots),repeat=D::Build(91331,{x,y},plane,roots);Check(p.Items==repeat.Items,"stable seed/pose and near subset");
        Verify(p,roots);for(const auto& i:p.Items)Check(ids.insert(i.L.Id).second,"deterministic unique world identities");total+=unsigned(p.Items.size());
        if(p.EligibleCells)best=std::max(best,p.ProjectedM2/(p.EligibleCells*std::pow(double(D::TileMetres)/D::Grid,2)));
    }
    const auto wet=[&](double x,double y){auto h=plane(x,y);h.Wet=true;h.WaterDepthM=.1;return h;};
    const auto open=[&](double x,double y){auto h=plane(x,y);h.CanopyPotential=.04;h.Exposure=.95;return h;};
    const auto steep=[&](double x,double y){auto h=plane(x,y);h.NormalZ=.81;h.Slope=.72;return h;};
    Check(D::Build(91331,{0,0},wet,roots).Items.empty()&&D::Build(91331,{0,0},open,roots).Items.empty()&&D::Build(91331,{0,0},steep,roots).Items.empty()&&D::Build(91331,{0,0},plane,{}).Items.empty(),"wet/open/steep/absent actual mature root denied");
    std::printf("DENSE_LITTER_SYNTHETIC roots=%u best_local_source_projection=%.6f\n",total,best);
    Check(total>900&&best>=.08,"genuine dense source coverage in suitable shade, not whole-tile area claim");
    std::ifstream input(argv[1]);std::vector<D::Disc> actual;std::string id;double x=0.,y=0.,radius=0.;
    while(input>>id>>x>>y>>radius){Check(id.size()==16&&std::isfinite(x+y+radius)&&radius>0.,"exact prior actual native root row");actual.push_back({x,y,radius,true});}
    Check(actual.size()==274,"exact prior native Yoshino roster");
    TerrainRecipe spec;spec.Version=RosewaterTerrainVersion;spec.Seed=UINT64_C(0x48414e414d493031);spec.HalfExtentM=256.;spec.ReliefM=84.;spec.MicroReliefM=.42;spec.FineReliefM=.055;
    TerrainField field;Check(field.Build(spec),"actual Rosewater source field");const auto& layout=field.GetRosewaterLayout();
    const auto source=[&](double X,double Y){return field.SampleMesh(X,Y,1.);};const auto walk=Rosewater::FindWalk(layout,source);Check(walk.Found&&walk.MeadowFound,"actual source geography");
    const auto pt=[](const Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};H::RegionAnchors a;
    a.First={pt(walk.Approach),pt(walk.Grove),pt(walk.Bank),pt(walk.WetReach),pt(walk.Meadow),true,true,false,false,false};
    a.IslandCrown=pt(layout.IslandCrown);a.Ridge=pt(layout.Ridge);a.ActualIslandDry=H::Dry(source(a.IslandCrown.X,a.IslandCrown.Y));a.ActualRidgeDry=H::Dry(source(a.Ridge.X,a.Ridge.Y));
    const auto outlet=layout.Local(layout.OutletSill.X,layout.OutletSill.Y);
    for(double d:{6.,-6.,9.,-9.,12.,-12.}){const auto point=layout.World(outlet.X+d,outlet.Y);const auto q=source(point.X,point.Y);if(H::Dry(q)){a.OutletBank={point.X,point.Y,q.HeightM};a.ActualOutletDry=true;break;}}
    const auto recipe=H::AuthorRosewaterInteriorCohorts(spec,a,layout,source);Check(recipe&&recipe->Name=="rosewater-hollow-v7","exact V7 source");
    BiomePopulation::Frozen biome;Check(biome.Begin(*recipe,spec,H::YoshinoLineage,true),"actual named habitat");
    AdaptiveMesh mesh;AdaptivePlan plan;Check(BuildStudioAdaptive(field,mesh,plan),"actual unchanged shared terrain");
    const auto physical=[&](double X,double Y){TerrainSample h;const auto q=mesh.Query(X,Y);if(!q.Valid)return h;
      h.Valid=true;h.HeightM=q.HeightM;h.WaterSurfaceM=q.WaterM;h.WaterDepthM=q.DepthM;h.Wet=q.Wet;h.Channel=q.Channel;h.NormalX=q.NX;h.NormalY=q.NY;h.NormalZ=q.NZ;h.Slope=std::hypot(q.NX,q.NY)/q.NZ;h.Moisture=q.Moisture;h.Exposure=q.Exposure;h.CanopyPotential=q.Canopy;h.FernPotential=q.Fern;h.RockPotential=q.Rock;h.DrainageDistanceM=q.DrainageM;return h;};
    const auto sample=[&](double X,double Y){return biome.Sample(field,X,Y,physical(X,Y));};const auto seed=biome.Seed(spec.Seed);
    std::set<std::pair<int,int>> visited;unsigned count=0,tiles=0;double projected=0.,bestActual=0.;ids.clear();
    for(const auto& point:{walk.Approach,walk.Grove,walk.Bank}){
        const auto focus=D::At(point.X,point.Y);for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
            const D::Key tile{focus.X+dx,focus.Y+dy};if(!visited.insert({tile.X,tile.Y}).second)continue;
            std::vector<D::Disc> occupied;for(const auto& r:actual)if(std::abs(r.X-(tile.X*4.+2.))<11.&&std::abs(r.Y-(tile.Y*4.+2.))<11.)occupied.push_back(r);
            // Preserve original canonical litter as blocked physical footprint.
            const auto ordinary=GroundLife::Plan(seed,int(std::floor(double(tile.X)/4.)),int(std::floor(double(tile.Y)/4.)),sample,[](double,double,double){return true;});
            for(const auto& q:ordinary){const auto* form=Verdant::Arbor::Litter::Find(q.Code);if(form)occupied.push_back({q.X,q.Y,form->RadiusM*q.Scale});}
            const auto p=D::Build(seed,tile,sample,occupied);Verify(p,occupied);
            for(const auto& i:p.Items){Check(ids.insert(i.L.Id).second,"actual signed tile unique IDs");const auto s=sample(i.L.X,i.L.Y);Check(GroundLife::DriftHabitat(s)&&s.Biome.HanamiFloor>=.25,"real source habitat");}
            count+=unsigned(p.Items.size());tiles+=unsigned(!p.Items.empty());projected+=p.ProjectedM2;
            if(p.EligibleCells)bestActual=std::max(bestActual,p.ProjectedM2/(p.EligibleCells*std::pow(double(D::TileMetres)/D::Grid,2)));
        }}
    std::printf("DENSE_LITTER_ACTUAL_SOURCE tiles=%zu positive_tiles=%u roots=%u source_projected_m2=%.6f best_local_projection=%.6f actual_prior_native_roots=%zu native_render=0\n",visited.size(),tiles,count,projected,bestActual,actual.size());
    Check(count>=300&&tiles>=6&&projected>1.&&bestActual>=.05,"meaningful real mapped source pockets; native visible pixels pending");
}
