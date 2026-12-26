#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiTerrainGeomorphology.h"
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
 // The previous actual native bank revision is the comparison, not the
 // original V9. Preserve that proven source and test an additional genuine
 // dry cutbank layer. Metrics sample the actual same physical Bank, not a
 // synthetic flat patch or a chosen camera crop.
 const auto PriorBank=M;const auto PriorWater=BuildWaterMesh(PriorBank,true);
 const auto priorRead=[&](double x,double y){return PriorBank.Query(x,y);};
 const auto priorBank=MappedHydraulicAnchors::Bank(authored.Bank,priorRead,[](double,double){return true;});
 const auto priorRoute=G::ProtectActualWalk(PriorBank,F);
 Check(bool(priorBank)&&priorRoute.Valid,"actual previous shaped bank and protected real route");
 HanamiBankCutbanks::Stats cuts;const bool cutOK=HanamiBankCutbanks::Apply(M,F,Seed,cuts);
 std::printf("ACTUAL_DRY_CUTBANK_SOURCE seed=%llx result=%d failure=%u positive=%zu negative=%zu above30=%zu above50=%zu steep_faces=%zu max_rise_m=%.6f max_cut_m=%.6f added_grade=%.6f final_grade=%.6f wet_locked=%zu route_locked=%zu native=0\n",(unsigned long long)Seed,int(cutOK),cuts.Failure,cuts.Positive,cuts.Negative,cuts.Above30cm,cuts.Above50cm,cuts.SteepSeats,cuts.HeightRise,cuts.HeightCut,cuts.AddedGrade,cuts.FinalGrade,cuts.WetLocked,cuts.RouteLocked);std::fflush(stdout);
 Check(cutOK&&cuts.Above30cm>=100&&cuts.Above50cm>=30&&cuts.SteepSeats>0&&cuts.HeightRise>=.55&&cuts.HeightCut>=.25&&cuts.AddedGrade<=HanamiBankCutbanks::MaxAddedGrade+.0002&&cuts.FinalGrade<=HanamiBankCutbanks::MaxFinalGrade+.0002,"actual multiple substantial physical shoreforms, controlled steep dry adjacent faces");
 Check(ShoreBankMorphology::SameWet(PriorWater,BuildWaterMesh(M,true))&&PriorBank.Indices()==M.Indices(),"prior signed topology and exact wet geometry");
 const auto afterRead=[&](double x,double y){return M.Query(x,y);};
 const auto retained=Rosewater::FindWalk(L,[&](double x,double y){return Physical(M,F,x,y);});
 Check(retained.Found&&retained.MeadowFound&&MappedHydraulicAnchors::Bank(authored.Bank,afterRead,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(L,afterRead)&&MappedHydraulicAnchors::Outlet(L,afterRead)&&MappedHydraulicAnchors::OutletConnected(L,afterRead),"actual retained source routes and hydraulic anchors");
 unsigned pathContacts=0;
 for(const auto& strip:priorRoute.Strips){const double len=std::hypot(strip.B.X-strip.A.X,strip.B.Y-strip.A.Y);const unsigned steps=std::max(1u,unsigned(std::ceil(len/.25)));
  for(unsigned k=0;k<=steps;++k){const double t=double(k)/steps,x=std::lerp(strip.A.X,strip.B.X,t),y=std::lerp(strip.A.Y,strip.B.Y,t);const auto A=PriorBank.Query(x,y),B=M.Query(x,y);
   Check(A.Valid&&B.Valid&&A.HeightM==B.HeightM&&A.Wet==B.Wet&&A.WaterM==B.WaterM,"exact previous dry path center physical seats");++pathContacts;}}
 const G::XY center{priorBank->P.X,priorBank->P.Y};
 const double a=priorBank->YawDegrees*MappedHydraulicAnchors::Pi/180.,vx=std::cos(a),vy=std::sin(a);
 bool visibleShape=false;
 for(double radius:{4.,6.,8.}){
  const Window W=Measure(PriorBank,M,center.X,center.Y,radius);
  std::vector<double> offsets;unsigned raised=0,lowered=0,steep=0,nearWet=0;
  for(double y=-radius;y<=radius;y+=.25)for(double x=-radius;x<=radius;x+=.25){
   const double px=center.X+x,py=center.Y+y;const auto A=PriorBank.Query(px,py),B=M.Query(px,py);
   if(!A.Valid||!B.Valid||A.Wet||B.Wet||A.Channel||B.Channel||HanamiBankCutbanks::RouteDistance(priorRoute,px,py)<=.30)continue;
   const double delta=B.HeightM-A.HeightM;offsets.push_back(std::abs(delta));raised+=delta>=.30;lowered+=delta<=-.20;steep+=B.NZ>0.&&std::hypot(B.NX,B.NY)/B.NZ>.65;nearWet+=A.HeightM-A.WaterM<2.;
  }
  Check(offsets.size()>100,"actual dry adjacent Bank samples");
  std::sort(offsets.begin(),offsets.end());const double p90=offsets[std::size_t(.90*double(offsets.size()-1))];
  std::printf("ACTUAL_DRY_CUTBANK_LOCAL seed=%llx width_m=%.0f off_route=%zu raised30=%u lowered20=%u steep=%u near_stage=%u prior_detrended_rms_m=%.6f actual_detrended_rms_m=%.6f p90_abs_delta_m=%.6f max_delta_m=%.6f signed_span_m=%.6f exact_route_seats=%u native=0\n",(unsigned long long)Seed,2.*radius,offsets.size(),raised,lowered,steep,nearWet,W.Old,W.New,p90,W.MaxDelta,W.DeltaMax-W.DeltaMin,pathContacts);std::fflush(stdout);
  visibleShape|=W.New>=W.Old+.085&&p90>=.25&&W.MaxDelta>=.50&&W.DeltaMax-W.DeltaMin>=.70&&raised>=20&&lowered>=10&&steep>=10&&nearWet>=30;
 }
 // Fixed actual shoreline-parallel and cross-shore transects, including
 // lateral off-route shoulders. User-facing camera acceptance remains native.
 for(double lateral:{-5.,0.,5.})for(int k=-16;k<=16;++k){const double offset=.5*k,px=center.X-offset*vy-lateral*vx,py=center.Y+offset*vx-lateral*vy;const auto A=PriorBank.Query(px,py),B=M.Query(px,py);if(A.Valid&&B.Valid)std::printf("ACTUAL_DRY_CUTBANK_TRANSECT seed=%llx lateral_m=%.1f along_m=%.1f x_m=%.6f y_m=%.6f old_m=%.6f new_m=%.6f wet=%d\n",(unsigned long long)Seed,lateral,offset,px,py,A.HeightM,B.HeightM,int(B.Wet));}
 Check(visibleShape,"actual Bank multi-metre physical landform: material-independent shape, cut and fill off the preserved walk");
 const auto MacroWater=BuildWaterMesh(M,true);const auto OldFaces=M.Indices().size()/3,OldVertices=M.Vertices().size();
 AdaptiveMesh::MicroStats micro;Check(HanamiGroundMicroGeometry::Apply(M,Src,Seed,micro),"actual exact combined macro + signed source micro");
 Check(M.Indices().size()/3==OldFaces+2*micro.Refined&&M.Vertices().size()==OldVertices+micro.Refined&&micro.Refined>=2000&&micro.Above2mm>=300&&micro.PositiveTiles>=50,"actual independent new dry physical sibling faces");
 Check(ShoreBankMorphology::SameWet(MacroWater,BuildWaterMesh(M,true)),"actual combined source wet faces exact");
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
 std::puts("ACTUAL_DRY_CUTBANKS_PASS_NO_NATIVE_OR_OPTICAL");
}
