#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiBloomPockets.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiSpringCarpetPlan.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string_view>
using namespace WildwoodStudio;
namespace B=Verdant::Zephyr::HanamiGround::Bloom;
namespace C=Verdant::Zephyr::HanamiGround::SpringCarpet;namespace A=WildwoodStudio::ForestArt;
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
static void VerifyCarpet(const C::Plan& Plan,int tx,int ty){
    Check(Plan.Groups.size()<=C::GroupCap&&Plan.Triangles<=C::TriangleCap&&Plan.Drifts<=2,"carpet exact visual budgets");
    std::set<std::uint64_t> ids;unsigned triangles=0,components=0;
    for(std::size_t i=0;i<Plan.Groups.size();++i){const auto& g=Plan.Groups[i];Check(g.Id&&g.Variant<3&&ids.insert(g.Id).second&&g.X>=tx*16.+.20&&g.X<(tx+1)*16.-.20&&g.Y>=ty*16.+.20&&g.Y<(ty+1)*16.-.20,"exact stable visual group and signed owner");
        triangles+=C::NativeTriangles[g.Variant];components+=C::SourcePetals[g.Variant];
        for(std::size_t j=0;j<i;++j)Check(std::hypot(g.X-Plan.Groups[j].X,g.Y-Plan.Groups[j].Y)>=C::MinCentreM,"distinct source group centers");}
    Check(triangles==Plan.Triangles&&components==Plan.SourceComponents,"actual source groups CPU triangle/support count bound, no optical claim");
}
int main(int argc,char** argv){
    const bool Gap=argc==3&&std::string_view(argv[2])=="petal-gap";Check(argc==2||Gap,"actual prior native source root TSV required");
    const auto clear=[](double,double){return true;};const auto sample0=[](double,double){return Site{};};
    const std::vector<G::Crown> roots{{123,8.,8.,true}};
    const auto q=B::PlanPockets(0,0,roots,sample0,clear);Verify(q,0,0);
    const auto repeat=B::PlanPockets(0,0,roots,sample0,clear);Check(q.Tokens.size()==repeat.Tokens.size(),"repeat size");
    unsigned core=0;std::map<std::uint64_t,double> areas;
    for(std::size_t i=0;i<q.Tokens.size();++i){const auto&a=q.Tokens[i];const auto&b=repeat.Tokens[i];Check(a.Id==b.Id&&a.X==b.X&&a.Y==b.Y&&a.Yaw==b.Yaw,"repeat exact");if(a.Core){++core;areas[a.Pocket]+=B::SourceProjectedM2[a.Variant];}}
    double peak=0.;for(const auto& a:areas)peak=std::max(peak,a.second/B::NominalPocketM2);
    Check(core>=500&&q.Pockets==4&&peak>=.05,"coherent eligible concentrated source geometry");
    if(Gap){
        const B::CoverField fromSynthetic({{7.4,7.4,8.6,9.5},{8.5,8.5,10.,9.8}},{{6.2,7.5,6.8,8.5}});
        Check(fromSynthetic.Hidden(8.,8.)&&!fromSynthetic.Hidden(6.,6.)&&fromSynthetic.Lee(6.9,8.)>.5,"synthetic actual-bounds-shaped index semantics only");
        const auto Gaps=B::PlanPockets(0,0,roots,sample0,clear,&fromSynthetic),Again=B::PlanPockets(0,0,roots,sample0,clear,&fromSynthetic);Verify(Gaps,0,0);
        Check(!Gaps.Tokens.empty()&&Gaps.Tokens.size()==Again.Tokens.size(),"positive repeat synthetic gap");
        for(std::size_t i=0;i<Gaps.Tokens.size();++i){const auto& a=Gaps.Tokens[i];const auto& b=Again.Tokens[i];Check(a.Id==b.Id&&a.X==b.X&&a.Y==b.Y&&!fromSynthetic.Hidden(a.X,a.Y),"exact repeat visible-gap bounds exclusion");}
        const B::CoverField Empty({},{});
        const auto Carpet=C::Build(0,0,roots,sample0,clear,Empty);VerifyCarpet(Carpet,0,0);
        std::fprintf(stderr,"SPRING_CARPET_SYNTHETIC_PRE groups=%zu components=%u drifts=%u triangles=%u centre=%u shape=%u centre_reject=%u habitat_reject=%u supports_reject=%u spacing_reject=%u dry_reject=%u moisture_reject=%u exposure_reject=%u spring_reject=%u\n",Carpet.Groups.size(),Carpet.SourceComponents,Carpet.Drifts,Carpet.Triangles,Carpet.CentreChoices,Carpet.ShapeCandidates,Carpet.RejectedCentre,Carpet.RejectedHabitat,Carpet.RejectedSupports,Carpet.RejectedSpacing,Carpet.RejectedDry,Carpet.RejectedMoisture,Carpet.RejectedExposure,Carpet.RejectedSpring);
        Check(Carpet.Groups.size()>=160&&Carpet.SourceComponents>=4000&&Carpet.Drifts>0,"one coherent multi-metre genuine source drift, not dot islands");
        const auto AgainCarpet=C::Build(0,0,roots,sample0,clear,Empty);Check(AgainCarpet.Groups.size()==Carpet.Groups.size(),"deterministic carpet size");
        for(std::size_t i=0;i<Carpet.Groups.size();++i){const auto&a=Carpet.Groups[i];const auto&b=AgainCarpet.Groups[i];Check(a.Id==b.Id&&a.X==b.X&&a.Y==b.Y&&a.Yaw==b.Yaw,"exact carpet positions");}
        A::Site Fern;Fern.Biome.Active=true;Fern.Biome.HanamiFloor=.9;Fern.Biome.SignatureCore=.9;Fern.Moisture=.65;Fern.Exposure=.3;Fern.CanopyPotential=.8;Fern.DrainageDistanceM=8.;
        unsigned kept=0;for(unsigned i=1;i<=1000;++i)kept+=unsigned(A::SpringCarpetFernAllowed(Fern,double(i%30),double(i/30),i,431));
        Check(kept<100,"greatly reduce dry signature fern admission");
        Fern.DrainageDistanceM=2.;Fern.Moisture=.82;Check(A::SpringCarpetFernAllowed(Fern,0.,0.,7,431)&&A::SpringCarpetFernSeep(Fern),"protected moist seep retained");
        std::printf("SPRING_CARPET_SYNTHETIC groups=%zu source_components=%u dry_fern_kept=%u of=1000 native=0 optical=0\n",Carpet.Groups.size(),Carpet.SourceComponents,kept);
        const B::CoverField Covered({{2.,2.,14.,14.}},{});Check(B::PlanPockets(0,0,roots,sample0,clear,&Covered).Tokens.empty(),"no fake cover bypass");
        std::printf("PETAL_GAP_SYNTHETIC tokens=%zu rejected_cover=%u actual_optical=0\n",Gaps.Tokens.size(),Gaps.RejectedCover);
    }
    const auto wet=[](double,double){Site h;h.Wet=true;return h;};
    const auto outside=[](double,double){Site h;h.Biome.HanamiFloor=0.;return h;};
    Check(B::PlanPockets(0,0,roots,wet,clear).Tokens.empty()&&B::PlanPockets(0,0,roots,outside,clear).Tokens.empty()&&B::PlanPockets(0,0,{},sample0,clear).Tokens.empty(),"wet/outside/absent native root denied");
    std::ifstream input(argv[1]);std::vector<G::Crown> actual;std::vector<B::CoverRect> recordedRoots;std::string id;double x=0.,y=0.,radius=0.;
    while(input>>id>>x>>y>>radius){Check(id.size()==16&&std::isfinite(x+y+radius)&&radius>0.,"actual prior exact root row");actual.push_back({std::stoull(id,nullptr,16),x,y,true});recordedRoots.push_back({x-radius,y-radius,x+radius,y+radius});}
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
    // Conservative boxes from actual prior native root center/radius records;
    // not a current native collider or foliage mask. Native bounds remain mandatory.
    const B::CoverField sourceGap({},recordedRoots);
    unsigned CarpetGroups=0,CarpetTiles=0,CarpetComponents=0,CarpetDenseTiles=0,FernCore=0,FernKept=0,FernSeep=0;
    std::set<std::pair<int,int>> visited;std::set<std::uint64_t> ids,gapIds,carpetIds;unsigned counts=0,cores=0,positive=0,gapTokens=0,gapCores=0,gapPositive=0;double gapPeak=0.;double maxLocal=0.,projected=0.;
    for(const auto& point:{walk.Approach,walk.Grove,walk.Bank}){
        const int tx=int(std::floor(point.X/16.)),ty=int(std::floor(point.Y/16.));
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            const int tileX=tx+dx,tileY=ty+dy;if(!visited.insert({tileX,tileY}).second)continue;
            const auto p=B::PlanPockets(tileX,tileY,actual,sample,clear);Verify(p,tileX,tileY);
            if(Gap){
                const auto GapPlan=B::PlanPockets(tileX,tileY,actual,sample,clear,&sourceGap);Verify(GapPlan,tileX,tileY);
                std::map<std::uint64_t,double> coreArea;for(const auto& token:GapPlan.Tokens){Check(gapIds.insert(token.Id).second&&B::Dry(sample(token.X,token.Y)),"actual source unique dry gap token");if(token.Core){++gapCores;coreArea[token.Pocket]+=B::SourceProjectedM2[token.Variant];}}
                for(const auto& row:coreArea)gapPeak=std::max(gapPeak,row.second/B::GapNominalPocketM2);
                gapTokens+=unsigned(GapPlan.Tokens.size());gapPositive+=unsigned(!GapPlan.Tokens.empty());
                const auto Carpet=C::Build(tileX,tileY,actual,sample,clear,sourceGap);VerifyCarpet(Carpet,tileX,tileY);
                for(const auto& token:Carpet.Groups)Check(carpetIds.insert(token.Id).second&&B::Dry(sample(token.X,token.Y)),"actual source unique dry carpet group");
                CarpetGroups+=unsigned(Carpet.Groups.size());CarpetTiles+=unsigned(!Carpet.Groups.empty());CarpetDenseTiles+=unsigned(Carpet.Groups.size()>=100);CarpetComponents+=Carpet.SourceComponents;
                for(int fy=0;fy<16;++fy)for(int fx=0;fx<16;++fx){const double X=tileX*16.+fx+.5,Y=tileY*16.+fy+.5;const auto H=sample(X,Y);if(!B::Dry(H)||!A::SpringCarpetFernCore(H))continue;++FernCore;FernKept+=unsigned(A::SpringCarpetFernAllowed(H,X,Y,A::Mix(std::uint64_t(std::int64_t(tileX*16+fx))^A::Mix(std::uint64_t(std::int64_t(tileY*16+fy)))),spec.Seed));FernSeep+=unsigned(A::SpringCarpetFernSeep(H));}
            }
            std::map<std::uint64_t,double> pocketArea;
            for(const auto& t:p.Tokens){Check(ids.insert(t.Id).second&&B::Dry(sample(t.X,t.Y)),"actual mapped unique dry source token");if(t.Core){++cores;pocketArea[t.Pocket]+=B::SourceProjectedM2[t.Variant];}}
            for(const auto& row:pocketArea)maxLocal=std::max(maxLocal,row.second/B::NominalPocketM2);
            counts+=unsigned(p.Tokens.size());positive+=unsigned(!p.Tokens.empty());projected+=p.SourceProjectedM2;
        }}
    std::printf("BLOOM_POCKET_ACTUAL_SOURCE tiles=%zu positive=%u tokens=%u core=%u projected_m2=%.6f peak_core_projection=%.6f native=0\\n",visited.size(),positive,counts,cores,projected,maxLocal);
    Check(counts>=1000&&cores>=500&&positive>=3&&maxLocal>=.05,"actual mapped eligible concentration; native masked optical proof pending");
    if(Gap){std::printf("SPRING_CARPET_ACTUAL_SOURCE groups=%u positive_tiles=%u dense_tiles=%u source_components=%u dry_core_fern_opportunities=%u allowed=%u seep=%u native=0 optical=0\n",CarpetGroups,CarpetTiles,CarpetDenseTiles,CarpetComponents,FernCore,FernKept,FernSeep);Check(CarpetGroups>=160&&CarpetTiles>=2&&CarpetDenseTiles>=1&&CarpetComponents>=4000&&FernCore>0&&FernKept<FernCore/2,"actual real mapped coherent carpet and strongly reduced signature dry fern opportunity; native pending");}
    if(Gap){std::printf("PETAL_GAP_ACTUAL_SOURCE tokens=%u core=%u positive=%u peak_source_projection=%.6f original_peak=%.6f native_cover=0 optical=0\n",gapTokens,gapCores,gapPositive,gapPeak,maxLocal);
        Check(gapTokens>=1000&&gapCores>=500&&gapPositive>=3&&gapPeak>=.05,"actual mapped eligible compact natural gap source, native visibility pending");}
}
