#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiShoreBankMorphology.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedHydraulicAnchors.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace WildwoodStudio;
static void Check(bool Ok,const char* Msg){if(!Ok){std::fprintf(stderr,"FAIL %s\n",Msg);std::exit(1);}}
static TerrainSample ReadPhysical(const AdaptiveMesh& M,const TerrainField& F,double X,double Y){
 const auto Q=M.Query(X,Y);TerrainSample S;if(!Q.Valid)return S;const auto Authored=F.SampleMesh(X,Y,1.);
 S.Valid=true;S.HeightM=Q.HeightM;S.WaterSurfaceM=Q.WaterM;S.WaterDepthM=Q.DepthM;S.Wet=Q.Wet;S.Channel=Q.Channel;S.Pond=Authored.Valid&&Authored.Pond&&Q.Wet;S.NormalX=Q.NX;S.NormalY=Q.NY;S.NormalZ=Q.NZ;S.Slope=Q.NZ>0.?std::hypot(Q.NX,Q.NY)/Q.NZ:1.e9;S.DrainageDistanceM=Q.DrainageM;Check(F.ClassifySurface(S,X,Y),"actual same physical habitat sample");return S;
}
static bool Rootable(const TerrainSample& Q){return Q.Valid&&!Q.Wet&&!Q.Channel&&Q.WaterDepthM<=.001&&Q.Slope<=.42&&Q.NormalZ>=.90&&Q.DrainageDistanceM>=3.&&Q.CanopyPotential>=.35&&Q.RockPotential<=.65;}
static bool RootRing(const AdaptiveMesh& Mesh,const TerrainField& Field,double X,double Y){
 const auto C=ReadPhysical(Mesh,Field,X,Y);if(!Rootable(C))return false;
 for(unsigned I=0;I<8;++I){const double A=double(I)*3.141592653589793/4.;const auto P=ReadPhysical(Mesh,Field,X+.35*std::cos(A),Y+.35*std::sin(A));if(!Rootable(P)||std::abs(P.HeightM-C.HeightM)>.16)return false;}return true;
}
static void Test(std::uint64_t Seed,const PhysicalMeso::Sources& Src){
 TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 TerrainField Historical,OldField,NewField;Check(Historical.Build(R),"historical topology field");R.ContinuousDryValley=true;R.NaturalInletBanks=true;Check(OldField.Build(R),"current Art physical field");R.NaturalDryLandforms=true;Check(NewField.Build(R),"new alternate physically coherent field");
 AdaptiveMesh Old,New;AdaptivePlan OP,NP;PhysicalGroundRelief::Stats OG,NG;ForestHummocks::Stats OH,NH;PhysicalMeso::Stats OM,NM;MesoHummockComposition::Stats OC,NC;
 Check(BuildStudioAdaptive(OldField,Old,OP,StudioAdaptiveTriangleBudget,&OG,&Src,&OM,&OH,&Historical,true,&OC,true),"exact current Art shared physical mesh");
 Check(BuildStudioAdaptive(NewField,New,NP,StudioAdaptiveTriangleBudget,&NG,&Src,&NM,&NH,&Historical,true,&NC,true),"new alternate Art shared physical mesh");
 Check(Old.Indices()==New.Indices()&&Old.Vertices().size()==New.Vertices().size()&&OP.Cell==NP.Cell,"same signed topology and source triangle budget");
 Check(ShoreBankMorphology::SameWet(BuildWaterMesh(Old,true),BuildWaterMesh(New,true)),"exact wet source vertices/depth/normals/source faces");
 std::array<std::size_t,4> QGain{};std::size_t Dry=0,OldRoot=0,NewRoot=0,OldSteep=0,NewSteep=0,OldMeadow=0,NewMeadow=0;double MaxDelta=0.;
 for(int Y=-252;Y<=252;Y+=4)for(int X=-252;X<=252;X+=4){const double PX=X+.37,PY=Y+.61;const auto A=ReadPhysical(Old,OldField,PX,PY),B=ReadPhysical(New,NewField,PX,PY);
   Check(A.Valid&&B.Valid,"actual sample");if(A.Wet||A.Channel){Check(A.Wet==B.Wet&&A.WaterDepthM==B.WaterDepthM&&A.WaterSurfaceM==B.WaterSurfaceM,"same actual wet geography");continue;}
   if(B.Wet||B.Channel)Check(false,"no new water");++Dry;const bool ARoot=RootRing(Old,OldField,PX,PY),BRoot=RootRing(New,NewField,PX,PY);OldRoot+=ARoot;NewRoot+=BRoot;if(BRoot&&!ARoot)++QGain[unsigned(X>=0)+2u*unsigned(Y>=0)];OldSteep+=A.Slope>1.2;NewSteep+=B.Slope>1.2;
   OldMeadow+=A.Slope<=.42&&A.CanopyPotential<.35&&A.Moisture>.28&&A.RockPotential<.55;NewMeadow+=B.Slope<=.42&&B.CanopyPotential<.35&&B.Moisture>.28&&B.RockPotential<.55;MaxDelta=std::max(MaxDelta,std::abs(B.HeightM-A.HeightM));}
 const auto& L=NewField.GetRosewaterLayout();const double End=.82*L.E;double HeadOld=0.,HeadNew=0.,HeadNewY=0.,HeadNewD=0.,HeadNewHeight=0.;std::size_t HeadOldSteep=0,HeadNewSteep=0;
 for(double Y=End-4.;Y<=End+4.;Y+=.25)for(double D=-6.;D<=6.;D+=.25){const auto P=L.World(Rosewater::CenterX(L,Y)+D,Y);const auto A=ReadPhysical(Old,OldField,P.X,P.Y),B=ReadPhysical(New,NewField,P.X,P.Y);if(A.Wet||B.Wet)continue;HeadOld=std::max(HeadOld,A.Slope);if(B.Slope>HeadNew){HeadNew=B.Slope;HeadNewY=Y;HeadNewD=D;HeadNewHeight=B.HeightM;}HeadOldSteep+=A.Slope>1.5;HeadNewSteep+=B.Slope>1.5;}
 const auto Read=[&](double X,double Y){return New.Query(X,Y);};const auto Walk=Rosewater::FindWalk(L,[&](double X,double Y){return ReadPhysical(New,NewField,X,Y);});const auto Authored=Rosewater::FindWalk(L,[&](double X,double Y){return NewField.SampleMesh(X,Y,1.);});
 const bool Route=Walk.Found&&Walk.MeadowFound&&Authored.Found&&MappedHydraulicAnchors::Dry(Read(Authored.Approach.X,Authored.Approach.Y))&&MappedHydraulicAnchors::Bank(Authored.Bank,Read,[](double,double){return true;})&&MappedHydraulicAnchors::Shore(L,Read)&&MappedHydraulicAnchors::Outlet(L,Read)&&MappedHydraulicAnchors::OutletConnected(L,Read);
 std::printf("NATURAL_DRY_HEAD_EXTREME seed=%llx y_m=%.6f cross_m=%.6f height_m=%.6f actual_grade=%.6f\n",(unsigned long long)Seed,HeadNewY,HeadNewD,HeadNewHeight,HeadNew);
 std::printf("NATURAL_DRY_LANDFORMS seed=%llx dry=%zu old_rootable=%zu new_rootable=%zu root_gain_quadrants=%zu,%zu,%zu,%zu old_meadow=%zu new_meadow=%zu old_steep=%zu new_steep=%zu max_delta_m=%.6f head_old_grade=%.6f head_new_grade=%.6f head_old_steep=%zu head_new_steep=%zu route=%d exact_wet=1 native=0\n",(unsigned long long)Seed,Dry,OldRoot,NewRoot,QGain[0],QGain[1],QGain[2],QGain[3],OldMeadow,NewMeadow,OldSteep,NewSteep,MaxDelta,HeadOld,HeadNew,HeadOldSteep,HeadNewSteep,int(Route));std::fflush(stdout);
 Check(Route,"all actual physical route and existing hydraulic geography anchors");
 Check(Dry>=1000&&NewRoot>=OldRoot+Dry/20&&NewRoot*100>=OldRoot*115&&std::count_if(QGain.begin(),QGain.end(),[](std::size_t N){return N>0;})>=3&&NewMeadow>=OldMeadow&&NewSteep>0&&NewSteep<OldSteep&&MaxDelta>=5.,"actual whole-map substantial rootable and meadow physical support with retained steep rock");
 Check(HeadOld>5.&&HeadNew<=1.5&&HeadOldSteep>0&&HeadNewSteep==0,"actual upper inlet endpoint no longer artificial sheer wall");
}
int main(int argc,char** argv){
 Check(argc==2,"exact private source height input");std::ifstream f(argv[1],std::ios::binary);Check(bool(f),"raw source height");std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(f)),{});Check(Bytes.size()==4u*3u*128u*128u*2u,"exact source size");
 PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> P{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> V(128*128);for(unsigned K=0;K<3;++K){std::size_t i=std::size_t(K)*3*128*128*2;for(auto& Q:V){Q=std::uint16_t(Bytes[i])|(std::uint16_t(Bytes[i+1])<<8);i+=2;}Check(Src.Maps[K].Set(P[K][0],P[K][1],P[K][2],V.data()),"actual filtered source");}
 Check(Src.Valid(),"actual source closure");Test(UINT64_C(0x48414e414d493031),Src);Test(UINT64_C(0x48414e414d493032),Src);std::puts("ACTUAL_NATURAL_DRY_LANDFORMS_PASS_NO_NATIVE");
}
