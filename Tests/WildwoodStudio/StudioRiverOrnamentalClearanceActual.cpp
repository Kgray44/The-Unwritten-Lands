#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverOpenGravel.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverOrnamentalClearance.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <fstream>
#include <cassert>
#include <iostream>
#include <string>
#include <array>
#include <iomanip>
namespace R=WildwoodStudio::RiverSuccession;
int main(int argc,char** argv){
 assert(argc==2);
 namespace F=WildwoodStudio::ForestArt;
 F::Placement Blade;Blade.Id=42;Blade.Kind=F::Role::Grass;Blade.Interaction=F::Contact::Rooted;Blade.HeelRadiusM=.13;
 assert(R::ShoreOrnamentalPlan(Blade));auto Hard=Blade;Hard.Kind=F::Role::Root;assert(!R::ShoreOrnamentalPlan(Hard));
 Hard=Blade;Hard.Kind=F::Role::Fern;Hard.Interaction=F::Contact::Obstacle;assert(!R::ShoreOrnamentalPlan(Hard));
 Hard=Blade;Hard.HalfLengthM=.1;assert(!R::ShoreOrnamentalPlan(Hard));
 Hard=Blade;Hard.Kind=F::Role::ShrubMiddle;assert(!R::ShoreOrnamentalPlan(Hard));
 assert(R::ShoreOrnamentalCrestLimitM(.30,.25,.22,true,true)==.05);
 assert(!R::ShoreOrnamentalCrestLimitM(.30,.25,.22,false,true));
 assert(!R::ShoreOrnamentalCrestLimitM(.30,.25,.22,true,false));
 assert(!R::ShoreOrnamentalCrestLimitM(1.,.25,.22,true,true));
 assert(!R::ShoreOrnamentalCrestFits(.05,.051));
 unsigned ActualFits=0,OverlayFits=0;
 WildwoodStudio::TerrainRecipe recipe;recipe.Seed=0x57494c44574f4f44ull;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.MicroReliefM=.42;recipe.FineReliefM=.055;
 WildwoodStudio::TerrainField field;WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan plan;
 assert(field.Build(recipe,true,true)&&WildwoodStudio::BuildStudioAdaptive(field,mesh,plan));
 const std::array<R::NativeEnvelope,4> bounds{{{2.427208480834961,2.0904773712158202,.06468685150146485,true},{2.119677505493164,1.7485079956054688,.05123980045318603,true},{2.9578997802734377,2.4096156311035157,.0969046688079834,true},{2.6185313415527345,1.9231056213378905,.08863373517990113,true}}};
 const std::array<unsigned,4> counts{{265,295,281,280}};
 struct Site {double X=0.,Y=0.,Weight=0.;};
 std::vector<Site> sites;
 for(int y=-232;y<=232;y+=4)for(int x=-232;x<=232;x+=4){
  const auto c=R::Read(field,mesh,x,y);const auto w=R::DryBankOpportunity(c,.85,.15);
  if(w.Gravel>=.07&&c.Slope<=.12)sites.push_back({double(x),double(y),w.Gravel});
 }
 std::stable_sort(sites.begin(),sites.end(),[](const Site&a,const Site&b){return a.Weight>b.Weight;});
 assert(!sites.empty());
 const auto sample=[&](double x,double y){return mesh.Query(x,y);};
 const auto clear=[&](double x,double y){const auto q=mesh.Query(x,y);return q.Valid&&!q.Wet&&!q.Channel&&q.DepthM<=.001&&q.DrainageM>.35;};
 const auto flat=[](double,double){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.NZ=1;q.HeightM=0.;return q;};
 std::cout<<std::setprecision(10)<<"actual_adaptive_triangles="<<plan.Triangles<<" eligible_sites="<<sites.size()<<"\n";
 for(std::size_t k=0;k<bounds.size();++k){
  const std::string path=std::string(argv[1])+"/SM_gravel_00"+std::to_string(k+1)+"-columns.tsv";
  std::ifstream f(path);assert(f.good());std::string header;std::getline(f,header);
  std::vector<R::OccupiedColumn> hits;R::OccupiedColumn h;
  while(f>>h.X>>h.Y>>h.Lower>>h.Upper)hits.push_back(h);
  assert(hits.size()==counts[k]);
  const auto pts=R::MarkNativeSheetRim(hits,bounds[k]);assert(pts.size()==hits.size());
  const auto ideal=R::SeatOpenGravel(bounds[k],pts,0.,0.,0.,flat,[](double,double){return true;});
  assert(ideal.Valid==(k<3));
  unsigned tried=0;bool selected=false;
  for(const auto& candidate:sites){
   for(unsigned i=0;i<8;++i){
    const double yaw=double(i)*3.14159265358979323846/4.;++tried;
    const auto s=R::SeatOpenGravel(bounds[k],pts,candidate.X,candidate.Y,yaw,sample,clear);
    if(!s.Valid)continue;
    assert(s.MaxRimGap<=.01000001&&s.MaxBurial<=.03000001&&s.MaxVisibleCrest<=.10000001);
    std::cout<<"actual_source="<<k+1<<" fit=1 tried="<<tried<<" x="<<candidate.X<<" y="<<candidate.Y<<" yaw="<<yaw<<" z="<<s.Z<<" rim="<<s.Rim<<" visible="<<s.VisibleInterior<<" inside="<<s.Interior<<" gap="<<s.MaxRimGap<<" burial="<<s.MaxBurial<<" crest="<<s.MaxVisibleCrest<<"\n";
    ++ActualFits;
    // Exact authentic source/actual terrain seat; hypothetical low rooted
    // ornamental only for reciprocal pure clearance proof, never a native plant.
    if(R::ShoreOrnamentalCrestFits(R::ShoreOrnamentalCrestLimitM(.30,.25,.22,true,true),s.MaxVisibleCrest))++OverlayFits;
    selected=true;break;
   }
   if(selected||tried>=512)break;
  }
  if(!selected)std::cout<<"actual_source="<<k+1<<" fit=0 tried="<<tried<<" HOLD\n";
 }
 assert(ActualFits==3&&OverlayFits>0);
 std::cout<<"SHORE_ORNAMENTAL_ACTUAL_SOURCE_PASS exact_scan_fits="<<ActualFits<<" reciprocal_eligible_fits="<<OverlayFits<<" real_native_root_pending=1\n";
}
