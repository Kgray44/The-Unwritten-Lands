#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiDenseLitter.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string_view>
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
static void VerifyOriented(const D::Plan& Base,const D::Plan& Extra,const std::vector<D::Disc>& Blocked){
    Check(Extra.Items.size()>=Base.Items.size()&&std::equal(Base.Items.begin(),Base.Items.end(),Extra.Items.begin())&&Extra.Items.size()<=D::TileCap&&Extra.Triangles<=D::TriangleCap,"exact previous dense stock prefix and original budgets");
    D::Footprints::Occupancy O;std::vector<unsigned> Cells;std::vector<D::Disc> Fallback;unsigned Count=0,Tri=0;double Projection=0.;
    for(std::size_t I=0;I<Extra.Items.size();++I){const auto& P=Extra.Items[I];const auto& L=P.L;const auto* Form=Verdant::Arbor::Litter::Find(L.Code);const auto* S=D::Find(L.Code);Check(Form&&S&&L.Id&&L.Scale>=Form->MinScale&&L.Scale<=Form->MaxScale,"actual original geometry source and scale");
        const double Radius=Form->RadiusM*L.Scale;Check(D::Clear(L.X,L.Y,Radius,Blocked),"ordinary roots/rocks/litter physical exclusion unchanged");
        Check(D::RasterItem(P,Extra.Tile,Cells,I<Base.Items.size()),"exact oriented raster support inside signed tile");
        if(I<Base.Items.size()){Check(!P.OrientedExtra&&O.Mark(Cells,true),"original conservative stock retained");if(!D::Footprints::ShapeFor(L.Code))Fallback.push_back({L.X,L.Y,Radius});}
        else{Check(P.OrientedExtra&&!P.Base&&D::Footprints::ShapeFor(L.Code)&&D::Clear(L.X,L.Y,Radius,Fallback)&&O.Mark(Cells),"actual conservative 4mm separated oriented leaf and unknown fallback clear");++Count;Projection+=P.ProjectedM2;}
        Tri+=P.Triangles;
    }
    Check(Tri==Extra.Triangles&&Count==Extra.OrientedAdded&&Projection==Extra.OrientedProjectionM2&&O.Cells()==Extra.OrientedCells&&Extra.Requested==Extra.Rejected+Extra.Items.size(),"actual bounded extra geometry/triangle/envelope accounting");
}
void ExactGeometry(const char* File){
    std::ifstream Input(File);std::map<std::pair<unsigned,unsigned>,D::Footprints::LocalCells> Cells;std::map<std::pair<unsigned,unsigned>,unsigned> Faces;
    unsigned Code=0,Lod=0;while(Input>>Code>>Lod){std::array<D::Footprints::Point,3> T{};for(auto& P:T)Check(bool(Input>>P.X>>P.Y>>P.Z),"complete original actual source face");Check(D::Footprints::ShapeFor(Code)&&Lod<4&&D::Footprints::RasterTriangle(T,Cells[{Code,Lod}]),"original authored source triangle raster");++Faces[{Code,Lod}];}
    Check(Input.eof()&&Cells.size()==20&&Faces.size()==20,"all 20 independent original source LOD geometry rows");
    for(const auto& S:D::Footprints::Shapes)for(unsigned L=0;L<4;++L)Check(D::Footprints::ExactLod(S,L,Faces[{S.Code,L}],Cells[{S.Code,L}]),"exact original silhouette digest and full Z extent");
    std::printf("ORIENTED_SOURCE_GEOMETRY lods=20 actual_authored_source=1 native_render=0\n");
}
static unsigned VerifyLowLeaf(const D::Plan& Old,const D::Plan& New,const std::vector<D::Disc>& Blocked){
    Check(New.Items.size()>=Old.Items.size()&&std::equal(Old.Items.begin(),Old.Items.end(),New.Items.begin())&&New.Items.size()<=D::TileCap&&New.Triangles==Old.Triangles&&New.OrientedAdded==Old.OrientedAdded&&New.ProjectedM2==Old.ProjectedM2&&New.OrientedProjectionM2==Old.OrientedProjectionM2&&New.LowLeafAdded<=D::LowLeafCap&&New.LowLeafTriangles<=D::LowLeafTriangleCap,"exact old prefix stock, original budgets and bounded cheap tier");
    D::Footprints::Occupancy O;std::vector<unsigned> Cells;unsigned Count=0,Tri=0,Grid=0;
    for(std::size_t I=0;I<New.Items.size();++I){const auto& Q=New.Items[I];const auto* F=Verdant::Arbor::Litter::Find(Q.L.Code);const auto* Shape=D::Footprints::ShapeFor(Q.L.Code);
        Check(F&&D::RasterItem(Q,New.Tile,Cells,I<Old.Items.size()),"full original multilevel source envelope");
        if(I<Old.Items.size()){Check(!Q.LowLeaf&&O.Mark(Cells,true),"old immutable footprint");continue;}
        Check(Q.LowLeaf&&Q.OrientedExtra&&!Q.Base&&Q.ProjectedM2==0.&&Q.Triangles==0&&Shape&&D::Clear(Q.L.X,Q.L.Y,F->RadiusM*Q.L.Scale,Blocked)&&O.Mark(Cells),"new exact authored leaf still reserves full source and real blocked roots");
        ++Count;Tri+=Shape->Lods[D::LowLeafLod].Triangles;Grid+=Shape->Lods[D::LowLeafLod].Cells;
    }
    Check(Count==New.LowLeafAdded&&Tri==New.LowLeafTriangles&&Grid==New.LowLeafSourceCells&&O.Cells()==New.OrientedCells+New.LowLeafEnvelopeCells&&New.Requested==New.Rejected+New.Items.size(),"independent low tier accounting; no optical area claim");return Count;
}
int main(int argc,char** argv){
    const bool LowLeaf=argc==4&&std::string_view(argv[3])=="low-leaf";const bool Oriented=argc==3||LowLeaf;Check(argc==2||Oriented,"exact prior native root positions and optional oriented original geometry");if(Oriented)ExactGeometry(argv[2]);
    const auto plane=[](double x,double y){ForestArt::Site h;h.Valid=true;h.HeightM=.02*x-.01*y;h.NormalX=-.02/std::sqrt(1.0005);h.NormalY=.01/std::sqrt(1.0005);h.NormalZ=1./std::sqrt(1.0005);h.Slope=std::sqrt(.0005);h.CanopyPotential=.85;h.Moisture=.72;h.Exposure=.22;h.RockPotential=.04;h.Biome.Active=true;h.Biome.HanamiFloor=.90;return h;};
    const std::vector<D::Disc> roots{{-2.,-2.,.10,true},{-2.,2.,.10,true},{2.,-2.,.10,true},{2.,2.,.10,true}};
    unsigned total=0,extraTotal=0,lowTotal=0,actualLowTotal=0,actualLowTiles=0;double best=0.,baseProjection=0.,extraProjection=0.;std::set<std::uint64_t> ids,OrientedIds,LowIds;
    for(int y=-2;y<=1;++y)for(int x=-2;x<=1;++x){
        const auto p=D::Build(91331,{x,y},plane,roots),repeat=D::Build(91331,{x,y},plane,roots);Check(p.Items==repeat.Items,"stable seed/pose and near subset");
        Verify(p,roots);if(Oriented){const auto Q=D::BuildOriented(91331,{x,y},plane,roots),R=D::BuildOriented(91331,{x,y},plane,roots);VerifyOriented(p,Q,roots);Check(Q.Items==R.Items&&Q.ReservationOwners==R.ReservationOwners,"deterministic occupancy and source IDs");for(const auto& I:Q.Items)Check(OrientedIds.insert(I.L.Id).second,"stable unique oriented signed owner identity");if(LowLeaf){const auto L=D::BuildOriented(91331,{x,y},plane,roots,true);lowTotal+=VerifyLowLeaf(Q,L,roots);for(const auto& I:L.Items)Check(LowIds.insert(I.L.Id).second,"unique signed low-tier synthetic stock");if(x==0&&y==0){const auto Again=D::BuildOriented(91331,{x,y},plane,roots,true);Check(Again.Items==L.Items&&Again.ReservationOwners==L.ReservationOwners,"deterministic exact low-tier stock");}}extraTotal+=Q.OrientedAdded;baseProjection+=p.ProjectedM2;extraProjection+=Q.OrientedProjectionM2;}for(const auto& i:p.Items)Check(ids.insert(i.L.Id).second,"deterministic unique world identities");total+=unsigned(p.Items.size());
        if(p.EligibleCells)best=std::max(best,p.ProjectedM2/(p.EligibleCells*std::pow(double(D::TileMetres)/D::Grid,2)));
    }
    const auto wet=[&](double x,double y){auto h=plane(x,y);h.Wet=true;h.WaterDepthM=.1;return h;};
    const auto open=[&](double x,double y){auto h=plane(x,y);h.CanopyPotential=.04;h.Exposure=.95;return h;};
    const auto steep=[&](double x,double y){auto h=plane(x,y);h.NormalZ=.81;h.Slope=.72;return h;};
    Check(D::Build(91331,{0,0},wet,roots).Items.empty()&&D::Build(91331,{0,0},open,roots).Items.empty()&&D::Build(91331,{0,0},steep,roots).Items.empty()&&D::Build(91331,{0,0},plane,{}).Items.empty(),"wet/open/steep/absent actual mature root denied");
    std::printf("DENSE_LITTER_SYNTHETIC roots=%u best_local_source_projection=%.6f\n",total,best);
    Check(total>900&&best>=.08,"genuine dense source coverage in suitable shade, not whole-tile area claim");
    if(Oriented){std::printf("ORIENTED_SYNTHETIC baseline=%u extras=%u baseline_projection=%.6f extra_projection=%.6f\n",total,extraTotal,baseProjection,extraProjection);Check(extraTotal>total/5&&extraProjection>=.25*baseProjection,"meaningful new source footprint within unchanged original caps");
        if(LowLeaf){std::printf("LOW_LEAF_SYNTHETIC actual_source_low_lod2=%u native_render=0\n",lowTotal);Check(lowTotal>0&&D::BuildOriented(91331,{0,0},wet,roots,true).Items.empty()&&D::BuildOriented(91331,{0,0},open,roots,true).Items.empty()&&D::BuildOriented(91331,{0,0},plane,{},true).Items.empty(),"positive bounded low leaf with wet/open/no-root denied");}
        Check(D::BuildOriented(91331,{0,0},wet,roots).Items.empty()&&D::BuildOriented(91331,{0,0},open,roots).Items.empty()&&D::BuildOriented(91331,{0,0},steep,roots).Items.empty()&&D::BuildOriented(91331,{0,0},plane,{}).Items.empty(),"oriented wet/open/steep/no actual mature root rejected");}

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
    std::set<std::pair<int,int>> visited;unsigned count=0,tiles=0,actualExtras=0,actualPositiveExtraTiles=0;double projected=0.,bestActual=0.,actualExtraProjection=0.;ids.clear();OrientedIds.clear();LowIds.clear();
    for(const auto& point:{walk.Approach,walk.Grove,walk.Bank}){
        const auto focus=D::At(point.X,point.Y);for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
            const D::Key tile{focus.X+dx,focus.Y+dy};if(!visited.insert({tile.X,tile.Y}).second)continue;
            std::vector<D::Disc> occupied;for(const auto& r:actual)if(std::abs(r.X-(tile.X*4.+2.))<11.&&std::abs(r.Y-(tile.Y*4.+2.))<11.)occupied.push_back(r);
            // Preserve original canonical litter as blocked physical footprint.
            const auto ordinary=GroundLife::Plan(seed,int(std::floor(double(tile.X)/4.)),int(std::floor(double(tile.Y)/4.)),sample,[](double,double,double){return true;});
            for(const auto& q:ordinary){const auto* form=Verdant::Arbor::Litter::Find(q.Code);if(form)occupied.push_back({q.X,q.Y,form->RadiusM*q.Scale});}
            const auto p=D::Build(seed,tile,sample,occupied);Verify(p,occupied);
            if(Oriented){const auto Q=D::BuildOriented(seed,tile,sample,occupied);VerifyOriented(p,Q,occupied);actualExtras+=Q.OrientedAdded;actualPositiveExtraTiles+=unsigned(Q.OrientedAdded>0);actualExtraProjection+=Q.OrientedProjectionM2;if(LowLeaf){const auto L=D::BuildOriented(seed,tile,sample,occupied,true);const unsigned Added=VerifyLowLeaf(Q,L,occupied);actualLowTotal+=Added;actualLowTiles+=unsigned(Added>0);for(const auto& I:L.Items)Check(LowIds.insert(I.L.Id).second,"actual unique signed low-tier stock");}
                for(const auto& I:Q.Items){Check(OrientedIds.insert(I.L.Id).second,"actual unique oriented signed owner identity");if(I.OrientedExtra){const auto S=sample(I.L.X,I.L.Y);Check(GroundLife::DriftHabitat(S)&&S.Biome.HanamiFloor>=.25,"actual genuine extra habitat and seat");}}}
            for(const auto& i:p.Items){Check(ids.insert(i.L.Id).second,"actual signed tile unique IDs");const auto s=sample(i.L.X,i.L.Y);Check(GroundLife::DriftHabitat(s)&&s.Biome.HanamiFloor>=.25,"real source habitat");}
            count+=unsigned(p.Items.size());tiles+=unsigned(!p.Items.empty());projected+=p.ProjectedM2;
            if(p.EligibleCells)bestActual=std::max(bestActual,p.ProjectedM2/(p.EligibleCells*std::pow(double(D::TileMetres)/D::Grid,2)));
        }}
    std::printf("DENSE_LITTER_ACTUAL_SOURCE tiles=%zu positive_tiles=%u roots=%u source_projected_m2=%.6f best_local_projection=%.6f actual_prior_native_roots=%zu native_render=0\n",visited.size(),tiles,count,projected,bestActual,actual.size());
    Check(count>=300&&tiles>=6&&projected>1.&&bestActual>=.05,"meaningful real mapped source pockets; native visible pixels pending");
    if(LowLeaf){std::printf("LOW_LEAF_REAL_SOURCE actual_source_low_lod2=%u positive_tiles=%u native_render=0\n",actualLowTotal,actualLowTiles);Check(actualLowTotal>0&&actualLowTiles>0,"actual mapped genuine low leaf opportunity; native/pixels pending");}
    if(Oriented){std::printf("ORIENTED_REAL_SOURCE baseline=%u extras=%u positive_extra_tiles=%u baseline_projection=%.6f extra_projection=%.6f native_render=0\n",count,actualExtras,actualPositiveExtraTiles,projected,actualExtraProjection);Check(actualExtras>=count/4&&actualPositiveExtraTiles>=6&&actualExtraProjection>=.30*projected,"meaningful real mapped extra source occupancy; no optical claim");}
}
