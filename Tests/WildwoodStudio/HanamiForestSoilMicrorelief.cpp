#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiForestSoilMicrorelief.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiGroundMicroGeometry.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiBankCutbanks.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace WildwoodStudio;
namespace G=HanamiTerrainGeomorphology;
static void Check(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"FAIL %s\n",msg);std::exit(1);}}
static TerrainSample Physical(const AdaptiveMesh& M,const TerrainField& F,double X,double Y){
 const auto q=M.Query(X,Y);TerrainSample s;if(!q.Valid)return s;const auto f=F.SampleMesh(X,Y,1.);
 s.Valid=true;s.HeightM=q.HeightM;s.WaterSurfaceM=q.WaterM;s.WaterDepthM=q.DepthM;s.Wet=q.Wet;s.Channel=q.Channel;s.Pond=f.Valid&&f.Pond&&q.Wet;
 s.NormalX=q.NX;s.NormalY=q.NY;s.NormalZ=q.NZ;s.Slope=q.NZ>0.?std::hypot(q.NX,q.NY)/q.NZ:1.e9;s.DrainageDistanceM=q.DrainageM;
 Check(F.ClassifySurface(s,X,Y),"actual shared habitat");return s;
}
struct Point{double X,Y,A,B;};
static double Detrend(const std::vector<Point>& p,bool candidate){
 double mx=0.,my=0.,mz=0.;for(const auto& q:p){mx+=q.X;my+=q.Y;mz+=candidate?q.B:q.A;}mx/=p.size();my/=p.size();mz/=p.size();
 double xx=0.,yy=0.,xy=0.,xz=0.,yz=0.;for(const auto& q:p){const double x=q.X-mx,y=q.Y-my,z=(candidate?q.B:q.A)-mz;xx+=x*x;yy+=y*y;xy+=x*y;xz+=x*z;yz+=y*z;}
 const double den=xx*yy-xy*xy;Check(den>1.e-9,"actual two-axis window samples");const double ax=(xz*yy-yz*xy)/den,ay=(yz*xx-xz*xy)/den;
 double residual=0.;for(const auto& q:p){const double dz=(candidate?q.B:q.A)-mz-ax*(q.X-mx)-ay*(q.Y-my);residual+=dz*dz;}return std::sqrt(residual/p.size());
}
struct Window{unsigned N=0;double Old=0.,New=0.,DeltaRms=0.,MaxDelta=0.,DeltaMin=0.,DeltaMax=0.;};
static Window Measure(const AdaptiveMesh& a,const AdaptiveMesh& b,double x,double y,double radius){
 std::vector<Point> samples;Window w;
 for(double dy=-radius;dy<=radius;dy+=.5)for(double dx=-radius;dx<=radius;dx+=.5){const auto A=a.Query(x+dx,y+dy),B=b.Query(x+dx,y+dy);if(!A.Valid||!B.Valid||A.Wet||B.Wet||A.Channel||B.Channel)continue;
  samples.push_back({dx,dy,A.HeightM,B.HeightM});const double delta=B.HeightM-A.HeightM;w.DeltaRms+=delta*delta;w.MaxDelta=std::max(w.MaxDelta,std::abs(delta));w.DeltaMin=std::min(w.DeltaMin,delta);w.DeltaMax=std::max(w.DeltaMax,delta);}
 if(samples.size()<16)return {};w.N=unsigned(samples.size());w.Old=Detrend(samples,false);w.New=Detrend(samples,true);w.DeltaRms=std::sqrt(w.DeltaRms/samples.size());return w;
}
static void Test(std::uint64_t Seed,const PhysicalMeso::Sources& Src){
 TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 TerrainField prior,F;Check(prior.Build(R),"historical topology");R.ContinuousDryValley=R.NaturalInletBanks=R.NaturalDryLandforms=true;Check(F.Build(R),"actual V9");
 AdaptiveMesh M;AdaptivePlan P;PhysicalGroundRelief::Stats relief;PhysicalMeso::Stats meso;ForestHummocks::Stats hummock;MesoHummockComposition::Stats composed;
 Check(BuildStudioAdaptive(F,M,P,StudioAdaptiveTriangleBudget,&relief,&Src,&meso,&hummock,&prior,true,&composed,true),"exact current V9 art physical terrain");
 const auto Old=M;const auto L=F.GetRosewaterLayout();const auto authored=Rosewater::FindWalk(L,[&](double x,double y){return F.SampleMesh(x,y,1.);});
 Check(authored.Found&&authored.MeadowFound,"actual authored route");
 const auto oldBank=MappedHydraulicAnchors::Bank(authored.Bank,[&](double x,double y){return Old.Query(x,y);},[](double,double){return true;});Check(bool(oldBank),"actual old bank");
 const auto oldWalk=Rosewater::FindWalk(L,[&](double x,double y){return Physical(Old,F,x,y);});Check(oldWalk.Found&&oldWalk.MeadowFound,"actual old native geometry route");
 const G::XY g{oldWalk.Grove.X,oldWalk.Grove.Y},b{oldBank->P.X,oldBank->P.Y};
 const G::XY me{oldWalk.Meadow.X,oldWalk.Meadow.Y};
 const auto route=G::ProtectActualWalk(Old,F);Check(route.Valid,"old exact dry route tangent protection");
 G::Stats S;const bool Qualified=G::Apply(M,Seed,route,S);if(!Qualified)std::fprintf(stderr,"ACTUAL_GEOMORPHOLOGY_HOLD stage=%u rise=%.6f cut=%.6f rms=%.6f add_grade=%.6f final_grade=%.6f raised=%zu lowered=%zu shore=%zu\n",S.Failure,S.MaxRise,S.MaxDepth,S.Rms,S.AddedGrade,S.FinalGrade,S.Raised,S.Lowered,S.ShoreVertices);Check(Qualified,"qualified exact face-gradient signed dry landforms");
 Check(Old.Indices()==M.Indices()&&Old.Vertices().size()==M.Vertices().size()&&ShoreBankMorphology::SameWet(BuildWaterMesh(Old,true),BuildWaterMesh(M,true)),"same wet source faces/positions/depth/normals and shared topology");
 const auto read=[&](double x,double y){return M.Query(x,y);};
 const auto walk=Rosewater::FindWalk(L,[&](double x,double y){return Physical(M,F,x,y);});
 const auto bank=MappedHydraulicAnchors::Bank(authored.Bank,read,[](double,double){return true;});
 const bool arrival=MappedHydraulicAnchors::Dry(read(authored.Approach.X,authored.Approach.Y)),shore=bool(MappedHydraulicAnchors::Shore(L,read)),outlet=bool(MappedHydraulicAnchors::Outlet(L,read)),connected=MappedHydraulicAnchors::OutletConnected(L,read);
 const bool routeOk=walk.Found&&walk.MeadowFound&&bank&&arrival&&shore&&outlet&&connected;
 std::printf("ACTUAL_GEOMORPHOLOGY_ROUTE seed=%llx walk=%d meadow=%d bank=%d arrival=%d shore=%d outlet=%d wet_connected=%d protected_strips=%zu\n",(unsigned long long)Seed,int(walk.Found),int(walk.MeadowFound),int(bool(bank)),int(arrival),int(shore),int(outlet),int(connected),route.Strips.size());
 // Fixed actual old Bank axes: positive across points to mapped wet sample,
 // along perpendicular. Emit paired before/after in metres, no camera proxy.
 const double theta=oldBank->YawDegrees*MappedHydraulicAnchors::Pi/180.,dx=std::cos(theta),dy=std::sin(theta);
 for(unsigned axis=0;axis<2;++axis)for(int k=-16;k<=16;++k){const double offset=.5*k,x=b.X+offset*(axis?dx:-dy),y=b.Y+offset*(axis?dy:dx);
  const auto A=Old.Query(x,y),B=M.Query(x,y);if(!A.Valid||!B.Valid)continue;
  std::printf("ACTUAL_GEOMORPHOLOGY_BANK_TRANSECT seed=%llx axis=%s offset_m=%.1f x_m=%.6f y_m=%.6f old_height_m=%.6f new_height_m=%.6f old_wet=%d new_wet=%d water_stage_m=%.6f\n",(unsigned long long)Seed,axis?"across":"along",offset,x,y,A.HeightM,B.HeightM,int(A.Wet),int(B.Wet),B.WaterM);
 }
 std::printf("ACTUAL_TERRAIN_GEOMORPHOLOGY seed=%llx broad=%zu medium=%zu foot=%zu shore_segments=%zu shore_vertices=%zu raised=%zu lowered=%zu above10cm=%zu above30cm=%zu above50cm=%zu max_rise_m=%.6f max_cut_m=%.6f rms_m=%.6f added_grade=%.6f final_grade=%.6f protected_faces=%zu changed_faces=%zu exact_wet=1 route=%d native=0\n",(unsigned long long)Seed,S.Broad,S.Medium,S.Foot,S.ShoreSegments,S.ShoreVertices,S.Raised,S.Lowered,S.Above10cm,S.Above30cm,S.AboveHalfM,S.MaxRise,S.MaxDepth,S.Rms,S.AddedGrade,S.FinalGrade,S.ProtectedFaces,S.ChangedFaces,int(routeOk));std::fflush(stdout);
 Check(routeOk,"actual dry arrival, grove walk, meadow, bank, distinct lake shore, connected outlet");
 Check(S.Raised>10000&&S.Lowered>1000&&S.Above30cm>1000&&S.AboveHalfM>300&&S.MaxRise>=.75&&S.MaxDepth>=.35&&S.Rms>=.12&&S.ShoreVertices>100&&S.AddedGrade<=G::MaxAddedGrade+.0002&&S.FinalGrade<=G::MaxFinalGrade+.0002,"substantial real multi-scale signed physical terrain variation");
 // Exact fixed scene windows, no camera-position-dependent selected bump.
 const std::array<std::pair<const char*,G::XY>,3> scenes{{{"Bank",b},{"Forest",g},{"Field",me}}};
 unsigned coherent=0;
 for(const auto& scene:scenes){
  bool strong=false;
  for(double radius:{2.,4.}){const Window W=Measure(Old,M,scene.second.X,scene.second.Y,radius);
   Check(W.N>=16,"actual shared valid physical window");
   std::printf("ACTUAL_TERRAIN_GEOMORPHOLOGY_WINDOW seed=%llx scene=%s width_m=%.0f dry_samples=%u old_detrended_rms_m=%.6f new_detrended_rms_m=%.6f delta_rms_m=%.6f delta_span_m=%.6f max_delta_m=%.6f native=0\n",(unsigned long long)Seed,scene.first,2.*radius,W.N,W.Old,W.New,W.DeltaRms,W.DeltaMax-W.DeltaMin,W.MaxDelta);
   if(W.New>=W.Old+.020&&W.DeltaMax-W.DeltaMin>=.15&&W.MaxDelta>=.10)strong=true;
  }
  coherent+=strong;std::fflush(stdout);
 }
 Check(coherent==3,"all actual named Bank, forest and field 4/8m windows gain physical nonplanar variation");
 // World-spanning elevation and slope-change evidence, not a near crop.
 double maxElevation=0.,minElevation=1.e9;std::size_t elevated=0,quadrants[4]={};
 for(int y=-248;y<=248;y+=4)for(int x=-248;x<=248;x+=4){
  const auto A=Old.Query(double(x)+.37,double(y)+.61),B=M.Query(double(x)+.37,double(y)+.61);
  Check(A.Valid&&B.Valid,"actual whole-domain sample");
  if(A.Wet){Check(A.Wet==B.Wet&&A.HeightM==B.HeightM&&A.WaterM==B.WaterM,"actual wet cross-domain sample exact");continue;}
  Check(!B.Wet,"no invented new water");const double dz=B.HeightM-A.HeightM;
  if(std::abs(dz)>.30){++quadrants[unsigned(x>=0)+2u*unsigned(y>=0)];maxElevation=std::max(maxElevation,B.HeightM);minElevation=std::min(minElevation,B.HeightM);elevated+=B.HeightM>50.;}
 }
 std::printf("ACTUAL_TERRAIN_GEOMORPHOLOGY_WORLD seed=%llx quadrants=%zu,%zu,%zu,%zu elevated=%zu affected_min_m=%.6f affected_max_m=%.6f native=0\n",(unsigned long long)Seed,quadrants[0],quadrants[1],quadrants[2],quadrants[3],elevated,minElevation,maxElevation);std::fflush(stdout);
 Check(*std::min_element(std::begin(quadrants),std::end(quadrants))>30&&elevated>100&&maxElevation-minElevation>=20.,"actual multi-quadrant broad varying elevation source, not camera-only patch");
 // Independent successor of the ACTUAL baseline macro, not a different recipe.
 const auto Baseline=M;
 const auto Human=HanamiHumanLandforms::Prepare(Baseline,route,Seed);
 G::Stats H;Check(HanamiHumanLandforms::Apply(M,Seed,Human,H),"actual dry human-scale source enhancement");
 Check(M.Indices()==Baseline.Indices()&&ShoreBankMorphology::SameWet(BuildWaterMesh(Baseline,true),BuildWaterMesh(M,true)),"exact prior hydraulic geometry unchanged");
 if(Seed==HanamiHumanLandforms::FrozenFieldSeed){namespace H=HanamiHumanLandforms;unsigned samples=0;
   for(int i=0;i<=32;++i)for(double side:{-.65,0.,.65}){
     const double along=.5*i,x=H::FrozenFieldStart.X+along*H::FrozenFieldDX-side*H::FrozenFieldDY,y=H::FrozenFieldStart.Y+along*H::FrozenFieldDY+side*H::FrozenFieldDX;
     const auto A=Baseline.Query(x,y),B=M.Query(x,y);Check(A.Valid&&B.Valid&&!A.Wet&&!B.Wet&&!A.Channel&&!B.Channel&&A.HeightM==B.HeightM&&A.WaterM==B.WaterM&&A.NX==B.NX&&A.NY==B.NY&&A.NZ==B.NZ,"actual prior field center and shoulders unchanged by Human layer");++samples;
   }
   Check(samples==99,"complete frozen field source samples");std::printf("ACTUAL_HUMAN_FROZEN_FIELD_SOURCE seed=%llx samples=%u same_height_normal_wet=1 prior_native_path=1 final_population_pending=1 native=0\n",(unsigned long long)Seed,samples);
 }
 unsigned forest=0,open=0,forestGain=0,openGain=0,loss=0;
 double forestBefore=0.,forestAfter=0.,openBefore=0.,openAfter=0.;
 // World-distributed, fixed 12m lattice; no best-window re-ranking.
 for(int y=-228;y<=228;y+=12)for(int x=-228;x<=228;x+=12){
    const auto A=Baseline.Query(x,y);if(!HanamiHumanLandforms::Dry(A))continue;
    const auto W=Measure(Baseline,M,x,y,2.);
    if(W.N<60)continue;
    const bool wooded=A.Canopy>=.47;
    if(wooded){++forest;forestBefore+=W.Old;forestAfter+=W.New;forestGain+=W.New>=W.Old+.010;}
    else{++open;openBefore+=W.Old;openAfter+=W.New;openGain+=W.New>=W.Old+.010;}
    loss+=W.New<W.Old-.015;
 }
 std::printf("ACTUAL_HUMAN_LANDFORM seed=%llx forest_cells=%zu open_cells=%zu forest_windows=%u forest_gain=%u forest_rms=%.6f->%.6f open_windows=%u open_gain=%u open_rms=%.6f->%.6f loss=%u rise=%.6f cut=%.6f added_grade=%.6f final_grade=%.6f exact_wet=1 native=0\n",(unsigned long long)Seed,Human.Forest,Human.Open,forest,forestGain,forestBefore/std::max(1u,forest),forestAfter/std::max(1u,forest),open,openGain,openBefore/std::max(1u,open),openAfter/std::max(1u,open),loss,H.MaxRise,H.MaxDepth,H.AddedGrade,H.FinalGrade);std::fflush(stdout);
 Check(forest>=20&&open>=20&&forestGain*5>=forest&&openGain*5>=open&&forestAfter>=forestBefore&&openAfter>=openBefore&&loss*10<=forest+open,"distributed genuine 4m relief gain in both habitat bands and limited regressions");
 for(std::size_t k=0;k<M.Vertices().size();++k){
   const double dh=double(M.Vertices()[k].HeightM)-double(Old.Vertices()[k].HeightM);
   Check(dh<=G::MaxRaise+.00002&&dh>=-G::MaxCut-.00002,"total signed macro envelope not increased");
 }
 // Exact optional dry woodland soil-history candidate after the prior human
 // macro and before the existing bank+micro sequence. No new vertices here.
 namespace Soil=HanamiForestSoilMicrorelief;
 auto PriorSoil=M;
 const auto SoilDesign=Soil::Prepare(PriorSoil,route,Seed);G::Stats SoilStats;
 Check(Soil::Apply(M,Seed,SoilDesign,SoilStats),"actual forest soil source application");
 Check(M.Indices()==PriorSoil.Indices()&&M.Vertices().size()==PriorSoil.Vertices().size()&&ShoreBankMorphology::SameWet(BuildWaterMesh(PriorSoil,true),BuildWaterMesh(M,true)),"actual same original topology and exact wet source");
 std::size_t Protected=0,RouteProtected=0,Above5cm=0,Changed=0;double DeltaSquared=0.;
 for(std::size_t k=0;k<M.Vertices().size();++k){const auto& a=PriorSoil.Vertices()[k];const auto& candidateVertex=M.Vertices()[k];const double delta=double(candidateVertex.HeightM)-a.HeightM;
   bool InRoute=false;for(const auto& strip:route.Strips)if(G::Distance({M.X(a),M.Y(a)},strip.A,strip.B)<=strip.Radius){InRoute=true;break;}
   const bool Frozen=Seed==HanamiHumanLandforms::FrozenFieldSeed&&G::Distance({M.X(a),M.Y(a)},HanamiHumanLandforms::FrozenFieldStart,HanamiHumanLandforms::FrozenFieldOpen)<=4.;
   if(a.DrainageM<Soil::ProtectedDrainage||InRoute||Frozen){
      Check(a.HeightM==candidateVertex.HeightM&&a.WaterM==candidateVertex.WaterM&&a.NX==candidateVertex.NX&&a.NY==candidateVertex.NY&&a.NZ==candidateVertex.NZ,"exact old drainage/route geometry and normal");
      Protected+=a.DrainageM<Soil::ProtectedDrainage;RouteProtected+=InRoute||Frozen;
   }
   Check(delta<=Soil::MaxRise+.00002&&delta>=-Soil::MaxCut-.00002,"exact local soil signed amplitude");
   Above5cm+=std::abs(delta)>=.05;Changed+=std::abs(delta)>.001;DeltaSquared+=delta*delta;
 }
 const double ChangedRms=std::sqrt(DeltaSquared/std::max<std::size_t>(Changed,1));
 std::printf("ACTUAL_FOREST_SOIL_MICRORELIEF seed=%llx features=%zu protected_drainage=%zu protected_route=%zu changed=%zu above5cm=%zu changed_rms_m=%.6f rise=%.6f cut=%.6f added_grade=%.6f final_grade=%.6f exact_wet=1 topology=1 native=0\n",(unsigned long long)Seed,SoilDesign.Admitted,Protected,RouteProtected,Changed,Above5cm,ChangedRms,SoilStats.MaxRise,SoilStats.MaxDepth,SoilStats.AddedGrade,SoilStats.FinalGrade);std::fflush(stdout);
 Check(SoilDesign.Admitted>100&&Protected>1000&&RouteProtected>100&&Changed>10000&&Above5cm>=1000&&ChangedRms>=.025&&SoilStats.MaxRise>=.08&&SoilStats.MaxDepth>=.05&&SoilStats.FinalGrade<=.5502,"meaningful distributed actual canopy soil relief and exact physical bounds");
 // The previous physical terrain after Human is independently marched through
 // the identical bank/micro stage. Compare local drainage source geometry
 // rather than assume global terrain digest remains the same.
 HanamiBankCutbanks::Stats PriorCut;AdaptiveMesh::MicroStats PriorMicro;
 Check(HanamiBankCutbanks::Apply(PriorSoil,F,Seed,PriorCut)&&HanamiGroundMicroGeometry::Apply(PriorSoil,Src,Seed,PriorMicro),"actual previous final physical terrain");
 HanamiBankCutbanks::Stats Cutbank;Check(HanamiBankCutbanks::Apply(M,F,Seed,Cutbank),"actual runtime cutbank stage before micro");
 const auto MacroWater=BuildWaterMesh(M,true);const auto OldFaces=M.Indices().size()/3,OldVertices=M.Vertices().size();
 AdaptiveMesh::MicroStats micro;Check(HanamiGroundMicroGeometry::Apply(M,Src,Seed,micro),"actual exact combined macro + signed source micro");
 Check(M.Indices().size()/3==OldFaces+2*micro.Refined&&M.Vertices().size()==OldVertices+micro.Refined&&micro.Refined>=2000&&micro.Above2mm>=300&&micro.PositiveTiles>=50,"actual independent new dry physical sibling faces");
 Check(ShoreBankMorphology::SameWet(MacroWater,BuildWaterMesh(M,true)),"actual combined source wet faces exact");
 Check(ShoreBankMorphology::SameWet(BuildWaterMesh(PriorSoil,true),BuildWaterMesh(M,true)),"exact previous final hydraulic source");
 unsigned LocalProtected=0;
 for(int y=-252;y<=252;y+=2)for(int x=-252;x<=252;x+=2){const auto a=PriorSoil.Query(x+.31,y+.47);if(!a.Valid||a.DrainageM>=Soil::ProtectedDrainage)continue;
   const auto candidateQuery=M.Query(x+.31,y+.47);Check(candidateQuery.Valid&&a.HeightM==candidateQuery.HeightM&&a.WaterM==candidateQuery.WaterM&&a.NX==candidateQuery.NX&&a.NY==candidateQuery.NY&&a.NZ==candidateQuery.NZ&&a.Wet==candidateQuery.Wet,"actual previous final near-drainage physical height and face normal");++LocalProtected;
 }
 std::printf("ACTUAL_FOREST_SOIL_FINAL_DRAINAGE seed=%llx protected_queries=%u same_local_geometry=1 same_wet=1 sediment_replay_pending=1 native=0\n",(unsigned long long)Seed,LocalProtected);std::fflush(stdout);
 Check(LocalProtected>500,"substantial actual final drainage source sample coverage");

 if(Seed==HanamiHumanLandforms::FrozenFieldSeed){namespace H=HanamiHumanLandforms;
   auto Reference=Baseline;HanamiBankCutbanks::Stats OldCut;AdaptiveMesh::MicroStats OldMicro;
   Check(HanamiBankCutbanks::Apply(Reference,F,Seed,OldCut)&&HanamiGroundMicroGeometry::Apply(Reference,Src,Seed,OldMicro),"actual prior native terrain layer order");
   const auto Classify=[&](AdaptiveMesh& mesh){return mesh.ClassifyHabitat([&](const AdaptiveVertex& v,AdaptiveHabitat& h){TerrainSample q;q.Valid=true;q.HeightM=v.HeightM;q.WaterSurfaceM=v.WaterM;q.WaterDepthM=std::max(0.,q.WaterSurfaceM-q.HeightM);q.Wet=q.WaterDepthM>.025;q.Channel=v.Channel&&q.Wet;q.DrainageDistanceM=v.DrainageM;q.NormalX=v.NX;q.NormalY=v.NY;q.NormalZ=v.NZ;if(!F.ClassifySurface(q,mesh.X(v),mesh.Y(v)))return false;h.Moisture=float(q.Moisture);h.Canopy=float(q.CanopyPotential);h.Fern=float(q.FernPotential);h.Rock=float(q.RockPotential);h.Exposure=float(q.Exposure);return true;});};
   Check(Classify(Reference)&&Classify(M),"actual native final dry habitat reclassification");
   unsigned valid=0;double maxSlope=0.,maxHeightDelta=0.;
   for(int i=0;i<=16;++i)for(double side:{-.65,0.,.65}){
     const double along=double(i),x=H::FrozenFieldStart.X+along*H::FrozenFieldDX-side*H::FrozenFieldDY,y=H::FrozenFieldStart.Y+along*H::FrozenFieldDY+side*H::FrozenFieldDX;
     const auto A=Reference.Query(x,y),B=M.Query(x,y);const auto Safe=[](const AdaptiveQuery& q){return q.Valid&&!q.Wet&&!q.Channel&&q.DepthM<=.001&&q.DrainageM>=1.2&&q.NZ>.5&&std::hypot(q.NX,q.NY)/q.NZ<=.32&&q.Rock<.70;};
     Check(Safe(A)&&Safe(B),"actual reference and current final 32m mapped corridor dry width and grade");
     maxSlope=std::max(maxSlope,std::hypot(B.NX,B.NY)/B.NZ);maxHeightDelta=std::max(maxHeightDelta,std::abs(double(A.HeightM)-B.HeightM));++valid;
   }
   Check(valid==51,"actual final full physical route width");std::printf("ACTUAL_HUMAN_FROZEN_FIELD_FINAL samples=%u max_grade=%.6f max_reference_height_delta_m=%.6f both_actual_dry_width=1 native_population_pending=1 native=0\n",valid,maxSlope,maxHeightDelta);
 }
 const auto both=Rosewater::FindWalk(L,[&](double x,double y){return Physical(M,F,x,y);});const auto combinedRead=[&](double x,double y){return M.Query(x,y);};
 Check(both.Found&&both.MeadowFound&&MappedHydraulicAnchors::Dry(combinedRead(authored.Approach.X,authored.Approach.Y))&&MappedHydraulicAnchors::Bank(authored.Bank,combinedRead,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(L,combinedRead)&&MappedHydraulicAnchors::Outlet(L,combinedRead)&&MappedHydraulicAnchors::OutletConnected(L,combinedRead),"actual combined protected reachable route");
 for(const auto& scene:scenes){bool strong=false;for(double radius:{2.,4.}){const Window W=Measure(Old,M,scene.second.X,scene.second.Y,radius);strong|=W.New>=W.Old+.020&&W.DeltaMax-W.DeltaMin>=.15&&W.MaxDelta>=.10;}Check(strong,"macro gain remains after actual fine physical source");}
 std::printf("ACTUAL_GEOMORPHOLOGY_MICRO_COMBINED seed=%llx actual_refined=%zu old_faces=%zu new_faces=%zu above2mm=%zu positive_tiles=%zu exact_wet=1 route=1 all_three_windows=1 native=0\n",(unsigned long long)Seed,micro.Refined,OldFaces,M.Indices().size()/3,micro.Above2mm,micro.PositiveTiles);
}
int main(int argc,char** argv){
 Check(argc==2,"actual existing private physical height source");std::ifstream f(argv[1],std::ios::binary);Check(bool(f),"actual source bytes");
 std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});Check(bytes.size()==4u*3u*128u*128u*2u,"exact source input");
 PhysicalMeso::Sources src;const std::array<std::array<double,3>,3> P{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> V(128*128);
 for(unsigned K=0;K<3;++K){std::size_t i=std::size_t(K)*3*128*128*2;for(auto& v:V){v=std::uint16_t(bytes[i])|(std::uint16_t(bytes[i+1])<<8);i+=2;}Check(src.Maps[K].Set(P[K][0],P[K][1],P[K][2],V.data()),"exact current relative source");}
 Check(src.Valid(),"source closure");Test(UINT64_C(0x48414e414d493031),src);Test(UINT64_C(0x48414e414d493032),src);
 std::puts("ACTUAL_FOREST_SOIL_MICRORELIEF_PASS_NO_NATIVE_OR_OPTICAL");
}
