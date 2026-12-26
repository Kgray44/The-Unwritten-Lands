#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace WildwoodStudio;
static void Check(bool ok,const char* m){if(!ok){std::fprintf(stderr,"FAIL %s\n",m);std::exit(1);}}
static void Test(std::uint64_t Seed,const PhysicalMeso::Sources& Src){
 TerrainRecipe R;R.Seed=Seed;R.Version=RosewaterTerrainVersion;R.HalfExtentM=256.;R.CellM=4.;R.ReliefM=84.;R.MicroReliefM=.42;R.FineReliefM=.055;
 TerrainField Historical,Field;Check(Historical.Build(R),"exact historical field");R.ContinuousDryValley=true;R.NaturalInletBanks=true;Check(Field.Build(R),"exact current inlet field");
 AdaptiveMesh A,B;AdaptivePlan AP,BP;PhysicalGroundRelief::Stats AM,BM;ForestHummocks::Stats AH,BH;PhysicalMeso::Stats M;MesoHummockComposition::Stats C;
 Check(BuildStudioAdaptive(Field,A,AP,StudioAdaptiveTriangleBudget,&AM,nullptr,nullptr,&AH,&Historical,true),"baseline authored hills/relief");
 Check(BuildStudioAdaptive(Field,B,BP,StudioAdaptiveTriangleBudget,&BM,&Src,&M,&BH,&Historical,true,&C),"composed actual physical mesh");
 Check(A.Indices()==B.Indices()&&A.Vertices().size()==B.Vertices().size()&&AP.Cell==BP.Cell,"same adaptive topology");
 Check(AM.Raised==BM.Raised&&AM.MaximumM==BM.MaximumM&&AM.RmsM==BM.RmsM&&AH.Features==BH.Features&&AH.Raised==BH.Raised&&AH.Lowered==BH.Lowered&&AH.MeadowFeatures==BH.MeadowFeatures&&AH.MaxRiseM==BH.MaxRiseM&&AH.MaxCutM==BH.MaxCutM,"baseline exact macro and signed relief");
 const auto& X=A.Vertices();const auto& Y=B.Vertices();std::size_t Raised=0,Cm=0,Protected=0;
 for(std::size_t K=0;K<X.size();++K){const auto& U=X[K];const auto& V=Y[K];const double Z=double(V.HeightM)-U.HeightM;Check(U.X8==V.X8&&U.Y8==V.Y8&&U.WaterM==V.WaterM&&U.DrainageM==V.DrainageM&&U.Channel==V.Channel&&Z>=0.&&Z<=.04002,"same water/xy and bounded source delta");Raised+=Z>.0001;Cm+=Z>=.01;}
 const auto& I=A.Indices();
 for(std::size_t K=0;K<I.size();K+=3){bool P=false;for(unsigned j=0;j<3;++j){const auto& Q=X[I[K+j]];P|=Q.Channel||double(Q.HeightM)-Q.WaterM<2.5||Q.DrainageM<10.f;}if(P){++Protected;for(unsigned j=0;j<3;++j)Check(X[I[K+j]].HeightM==Y[I[K+j]].HeightM,"protected dry and wet support exact");}}
 const auto WA=BuildWaterMesh(A,true),WB=BuildWaterMesh(B,true);
 Check(WA.Indices==WB.Indices&&WA.SourceFaces==WB.SourceFaces&&WA.Faces==WB.Faces&&WA.AreaM2==WB.AreaM2&&WA.Vertices.size()==WB.Vertices.size(),"water exact roster");
 for(std::size_t i=0;i<WA.Vertices.size();++i){const auto& U=WA.Vertices[i];const auto& V=WB.Vertices[i];Check(U.X==V.X&&U.Y==V.Y&&U.Z==V.Z&&U.Depth==V.Depth&&U.NX==V.NX&&U.NY==V.NY&&U.NZ==V.NZ,"water exact payload");}
 std::printf("MESO_HUMMOCK_COMPOSED seed=%llx raised=%zu cm1=%zu maximum=%.6f rms=%.6f protected=%zu changed_faces=%zu limited_faces=%zu extra_grade=%.6f total_added_grade=%.6f final_grade=%.6f prior_max_added_grade=%.6f water_faces=%u\n",(unsigned long long)Seed,Raised,Cm,M.Maximum,M.Rms,Protected,C.ChangedFaces,C.GradeLimitedFaces,M.AddedGrade,C.MaxTotalAddedGrade,C.MaxFinalGrade,C.MaxExistingAddedGrade,WA.Faces);std::fflush(stdout);
 Check(Protected==C.ProtectedFaces&&Raised==M.Raised&&Cm==M.OneCm&&Cm>0&&M.Maximum>=.01&&M.AddedGrade<=.1002&&C.MaxTotalAddedGrade<=.5202&&C.MaxFinalGrade<=.5502,"genuine additional cm relief and combined actual triangle bounds");
}
int main(int argc,char** argv){
 Check(argc==2,"exact prior private raw height");std::ifstream f(argv[1],std::ios::binary);Check(bool(f),"raw height opened");std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(f)),{});Check(Bytes.size()==4u*3u*128u*128u*2u,"exact source sidecar size");
 PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> P{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};
 std::vector<std::uint16_t> V(128*128);for(unsigned K=0;K<3;++K){std::size_t i=std::size_t(K)*3*128*128*2;for(auto& Q:V){Q=std::uint16_t(Bytes[i])|(std::uint16_t(Bytes[i+1])<<8);i+=2;}Check(Src.Maps[K].Set(P[K][0],P[K][1],P[K][2],V.data()),"same actual filtered field");}
 Check(Src.Valid(),"exact raw source closure");Test(UINT64_C(0x48414e414d493031),Src);Test(UINT64_C(0x48414e414d493032),Src);std::puts("ACTUAL_MESO_HUMMOCK_COMPOSED_PASS");
}
