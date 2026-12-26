#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRosewaterMeadowContract.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRapids.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include <cstdio>
#include <cstdlib>
#include <queue>
#include <string_view>
using namespace WildwoodStudio;
namespace E=RosewaterMeadowExperiment;
namespace H=Unwritten::Hanami;
static_assert(E::Admit({E::Macro::WideMeadow,true,true,true,true,false,false,false,false})==E::Macro::WideMeadow);
static_assert(E::Admit({E::Macro::WideMeadow,true,true,true,true,true,false,false,false})==E::Macro::Off);
static_assert(E::Admit({E::Macro::WideMeadow,true,true,true,true,false,true,false,false})==E::Macro::Off);
static_assert(E::Admit({E::Macro::WideMeadow,true,true,true,true,false,false,false,true})==E::Macro::Off);
void Check(bool V,const char* Why){if(!V){std::fprintf(stderr,"FAIL %s\n",Why);std::exit(1);}}
bool Open(const TerrainSample& Q){
    return Q.Valid&&!Q.Wet&&!Q.Channel&&!Q.Pond&&Q.WaterDepthM<=.001&&Q.Slope<=.30&&Q.Exposure>=.48&&Q.CanopyPotential<=.40&&Q.RockPotential<.56&&Q.DrainageDistanceM>=6.;
}
struct Extent{unsigned Count=0,Width=0,Depth=0;};
Extent Connected(const std::vector<unsigned char>& Mask,int N){
    std::vector<unsigned char> Seen(Mask.size());Extent Best{};
    for(int J=0;J<N;++J)for(int I=0;I<N;++I){
        const auto At=std::size_t(J*N+I);if(!Mask[At]||Seen[At])continue;
        std::queue<std::pair<int,int>> Q;Q.emplace(I,J);Seen[At]=1;unsigned Count=0;int MinX=I,MaxX=I,MinY=J,MaxY=J;
        while(!Q.empty()){const auto P=Q.front();Q.pop();++Count;MinX=std::min(MinX,P.first);MaxX=std::max(MaxX,P.first);MinY=std::min(MinY,P.second);MaxY=std::max(MaxY,P.second);
            for(const auto& D:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
                const int X=P.first+D.first,Y=P.second+D.second;if(X<0||Y<0||X>=N||Y>=N)continue;
                const auto K=std::size_t(Y*N+X);if(!Mask[K]||Seen[K])continue;Seen[K]=1;Q.emplace(X,Y);
            }
        }
        if(Count>Best.Count)Best={Count,unsigned(MaxX-MinX+1),unsigned(MaxY-MinY+1)};
    }
    return Best;
}
template<class Sampler> H::RegionAnchors Anchors(const Rosewater::Layout& L,const Sampler& Sample){
    const auto Walk=Rosewater::FindWalk(L,Sample);Check(Walk.Found&&Walk.MeadowFound,"physical reversible source walk and meadow");
    const auto Pt=[](const Rosewater::Point& P){return H::Point{P.X,P.Y,P.Z};};
    H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
    R.IslandCrown=Pt(L.IslandCrown);R.Ridge=Pt(L.Ridge);R.ActualIslandDry=H::Dry(Sample(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Sample(R.Ridge.X,R.Ridge.Y));
    const auto Outlet=L.Local(L.OutletSill.X,L.OutletSill.Y);
    for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto P=L.World(Outlet.X+Offset,Outlet.Y);const auto Q=Sample(P.X,P.Y);if(H::Dry(Q)){R.OutletBank={P.X,P.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
    return R;
}
void Validate(std::uint64_t Seed,bool Full){
    TerrainRecipe Old;Old.Seed=Seed;Old.Version=RosewaterTerrainVersion;Old.HalfExtentM=256.;Old.CellM=4.;Old.ReliefM=84.;Old.MicroReliefM=.42;Old.FineReliefM=.055;
    auto New=Old;Check(E::Select(New,{E::Macro::WideMeadow,true,true,true,true,false,false,false,false}),"explicit distinct new geography recipe");
    TerrainField Before,After,Repeat;Check(Before.Build(Old)&&After.Build(New)&&Repeat.Build(New),"baseline and deterministic wide meadow");
    const auto& A=Before.GetRosewaterLayout();const auto& B=After.GetRosewaterLayout();
    Check(!A.WideMeadow&&B.WideMeadow&&A.Quarter==B.Quarter&&A.Stage==B.Stage&&A.LakeX==B.LakeX&&A.RX==B.RX&&A.RY==B.RY&&A.FallsTop.Z==B.FallsTop.Z&&A.FallsFoot.Z==B.FallsFoot.Z,"same hydraulic design, alternate land only");
    unsigned Changed=0,ReceiverChanges=0;double In=0.,Out=0.,MaxDelta=0.;
    const auto W=After.Width();
    for(std::size_t I=0;I<After.Nodes().size();++I){
        const auto& U=Before.Nodes()[I];const auto& V=After.Nodes()[I];const auto& R=Repeat.Nodes()[I];
        Check(U.Channel==V.Channel&&U.Pond==V.Pond&&U.WaterSurfaceM==V.WaterSurfaceM&&U.MeshWaterStageM==V.MeshWaterStageM,"exact whole source node water stage/classification");
        Check(V.RawHeightM==R.RawHeightM&&V.Receiver==R.Receiver&&V.FlowAreaM2==R.FlowAreaM2,"deterministic physical land and drainage");
        if(U.RawHeightM!=V.RawHeightM){++Changed;MaxDelta=std::max(MaxDelta,std::abs(U.RawHeightM-V.RawHeightM));Check(!U.Pond&&!U.Channel&&U.RawHeightM>A.Stage&&V.RawHeightM>B.Stage,"changed node dry above stage");}
        ReceiverChanges+=U.Receiver!=V.Receiver;
        if(V.RawHeightM>New.SeaLevelM)In+=New.CellM*New.CellM;
        if(V.Receiver==NoReceiver){Check(I%W==0||I%W==W-1||I/W==0||I/W==W-1,"boundary drainage sink");Out+=V.FlowAreaM2;}
        else{const auto& D=After.Nodes()[V.Receiver];Check(D.DrainRank<V.DrainRank&&D.FlowAreaM2>=V.FlowAreaM2&&std::abs(int(I%W)-int(V.Receiver%W))<=1&&std::abs(int(I/W)-int(V.Receiver/W))<=1,"actual adjacent acyclic downstream drainage");}
    }
    Check(Changed>100&&MaxDelta<=16.5&&std::abs(In-Out)<.001,"actual changed dry landform and conserved drainage area");
    // Entire analytical geographic classification fixed, including every
    // shoreline/channel support, lake/sea stage and wet terrain contact.
    unsigned Wet=0,Support=0;
    for(int Y=-256;Y<=256;Y+=2)for(int X=-256;X<=256;X+=2){
        const auto Q=Rosewater::Evaluate(A,X,Y,Old.MicroReliefM),P=Rosewater::Evaluate(B,X,Y,New.MicroReliefM);
        Check(Q.Kind==P.Kind&&Q.ChannelSupport==P.ChannelSupport&&Q.LakeSupport==P.LakeSupport&&Q.WaterStage==P.WaterStage&&Q.MeshStage==P.MeshStage&&Q.StageDX==P.StageDX&&Q.StageDY==P.StageDY,"whole-domain actual water support unchanged");
        if(Q.Kind!=Rosewater::WetKind::Dry){++Wet;Check(Q.Terrain==P.Terrain,"every wet physical bed unchanged");}
        if(Q.ChannelSupport||Q.LakeSupport){++Support;Check(Q.Terrain==P.Terrain,"every wet/dry hydraulic support unchanged");}
    }
    const auto AS=[&](double X,double Y){return Before.SampleMesh(X,Y,1.);};const auto BS=[&](double X,double Y){return After.SampleMesh(X,Y,1.);};
    const auto RA=Anchors(A,AS),RB=Anchors(B,BS);
    const auto MA=H::AuthorRosewaterInteriorCohorts(Old,RA,A,AS),MB=H::AuthorRosewaterWideMeadow(New,RB,B,BS);
    Check(MA&&MB&&MA->Name=="rosewater-hollow-v7"&&MB->Name=="rosewater-wide-meadow-v1","distinct physical and mapped area recipe");
    BiomePopulation::Frozen OldMap,NewMap;Check(OldMap.Begin(*MA,Old,H::YoshinoLineage,true)&&NewMap.Begin(*MB,New,H::YoshinoLineage,true)&&OldMap.Fingerprint()!=NewMap.Fingerprint(),"actual unique deterministic biome source");
    constexpr int N=81;std::vector<unsigned char> OldMask(N*N),NewMask(N*N);
    unsigned Mapped=0,OpenCount=0,CoreCount=0;double CoreGrade=0.,CoreX=0.,CoreY=0.;
    const auto M=B.Local(B.Meadow.X,B.Meadow.Y);
    for(int J=0;J<N;++J)for(int I=0;I<N;++I){
        const auto P=B.World(M.X+2.*(I-40),M.Y+2.*(J-40));const auto U=AS(P.X,P.Y),V=BS(P.X,P.Y);
        OldMask[std::size_t(J*N+I)]=Open(U);NewMask[std::size_t(J*N+I)]=Open(V);
        if(Open(V)){++OpenCount;const auto Site=NewMap.Sample(After,P.X,P.Y,V,true);if(Site.Valid&&Site.Biome.Grass>=.50&&Site.CanopyPotential<=.50)++Mapped;}
        const auto L=B.Local(P.X,P.Y);if(Rosewater::WideMeadowWeight(B,L.X,L.Y)>.90){++CoreCount;if(V.Slope>CoreGrade){CoreGrade=V.Slope;CoreX=L.X;CoreY=L.Y;}}
    }
    const auto C0=Connected(OldMask,N),C1=Connected(NewMask,N);
    std::printf("WIDE_MEADOW seed=%llx changed_nodes=%u max_delta_m=%.3f receiver_changes=%u unchanged_wet=%u support=%u old_connected_m2=%u new_connected_m2=%u span_m=%ux%u mapped=%u/%u core_max_grade=%.4f core_local_xy=%.3f,%.3f core_m2=%u\n",static_cast<unsigned long long>(Seed),Changed,MaxDelta,ReceiverChanges,Wet,Support,C0.Count*4,C1.Count*4,C1.Width*2,C1.Depth*2,Mapped,OpenCount,CoreGrade,CoreX,CoreY,CoreCount*4);
    std::fflush(stdout);
    Check(C1.Count*4>=3000&&C1.Count>=2*C0.Count&&C1.Width*2>=48&&C1.Depth*2>=48&&CoreCount*4>=2000&&CoreGrade<=.35&&Mapped*10>=OpenCount*7,"broad connected actual open meadow and mapped habitat, not artificial scatter");
    if(!Full)return;
    AdaptiveMesh Mesh;AdaptivePlan Plan;Check(BuildStudioAdaptive(After,Mesh,Plan),"actual alternate adaptive terrain");
    const auto Water=BuildWaterMesh(Mesh,true);const auto Rapids=SeparateRapids(After,Mesh,Water);
    // Independent baseline physical mesh: exact same lake/stream footprint,
    // stage and supported cascade geometry must survive the alternate dry land.
    {AdaptiveMesh BaselineMesh;AdaptivePlan BaselinePlan;Check(BuildStudioAdaptive(Before,BaselineMesh,BaselinePlan),"actual baseline adaptive terrain");
     const auto BaselineWater=BuildWaterMesh(BaselineMesh,true);const auto BaselineRapids=SeparateRapids(Before,BaselineMesh,BaselineWater);
     std::printf("WIDE_MEADOW_WATER_PARITY baseline_faces=%u new_faces=%u baseline_area=%.9f new_area=%.9f baseline_rapids=%u new_rapids=%u\n",BaselineWater.Faces,Water.Faces,BaselineWater.AreaM2,Water.AreaM2,BaselineRapids.RapidFaceCount,Rapids.RapidFaceCount);
     Check(BaselinePlan.Cell==Plan.Cell&&BaselineMesh.Indices()==Mesh.Indices(),"exact shared terrain triangle topology from baseline, new sampled heights");
     Check(BaselineWater.Faces==Water.Faces&&BaselineWater.AreaM2==Water.AreaM2&&BaselineWater.Indices==Water.Indices&&BaselineWater.SourceFaces==Water.SourceFaces&&BaselineWater.Vertices.size()==Water.Vertices.size()&&BaselineRapids.RapidFaceCount==Rapids.RapidFaceCount,"baseline actual adaptive hydraulic geometry unchanged");
     for(std::size_t I=0;I<Water.Vertices.size();++I){const auto& U=BaselineWater.Vertices[I];const auto& V=Water.Vertices[I];
         Check(U.X==V.X&&U.Y==V.Y&&U.Z==V.Z&&U.Depth==V.Depth&&U.NX==V.NX&&U.NY==V.NY&&U.NZ==V.NZ,"exact water vertex stage, depth, geometry and normal");}}
    double Contact=0.;for(const auto& P:Water.Vertices){const auto Q=Mesh.Query(P.X,P.Y);Check(Q.Valid,"actual native-source water support");Contact=std::max(Contact,std::abs((P.Z-Q.HeightM)-P.Depth));}
    Check(Water.Faces>1000&&Water.AreaM2>7000.&&Contact<.002&&Rapids.Faces.size()==Water.Faces&&Rapids.RapidFaceCount>0&&Rapids.UnsupportedSteepAreaM2<=.01,"actual adaptive water geometry and supported rapid contact");
    const auto MeshSample=[&](double X,double Y){const auto Q=Mesh.Query(X,Y);auto V=After.SurfaceSample(X,Y);V.Valid=Q.Valid;V.HeightM=Q.HeightM;V.WaterSurfaceM=Q.WaterM;V.WaterDepthM=Q.DepthM;V.Wet=Q.Wet;V.Channel=V.Channel&&Q.Wet;V.Pond=V.Pond&&Q.Wet;V.NormalZ=Q.NZ;V.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;return V;};
    double ActualCoreGrade=0.;unsigned ActualCore=0;
    for(int J=0;J<N;++J)for(int I=0;I<N;++I){const auto P=B.World(M.X+2.*(I-40),M.Y+2.*(J-40));const auto L=B.Local(P.X,P.Y);
        if(Rosewater::WideMeadowWeight(B,L.X,L.Y)>.90){const auto V=MeshSample(P.X,P.Y);Check(V.Valid&&!V.Wet&&V.WaterDepthM<=.001,"actual adaptive core dry");ActualCoreGrade=std::max(ActualCoreGrade,V.Slope);++ActualCore;}}
    std::printf("WIDE_MEADOW_ADAPTIVE_CORE area=%u grade=%.6f\n",ActualCore*4,ActualCoreGrade);
    Check(ActualCore*4>=2000&&ActualCoreGrade<=.35,"actual adaptive core broad and gently graded");
    const auto ActualWalk=Rosewater::FindWalk(B,MeshSample);
    Check(ActualWalk.Found&&ActualWalk.MeadowFound,"same actual dry crossing and new adaptive meadow");
    std::printf("WIDE_MEADOW_FULL faces=%zu water_faces=%u area=%.3f rapids=%u unsupported=%.8f contact=%.8f\n",Mesh.Indices().size()/3,Water.Faces,Water.AreaM2,Rapids.RapidFaceCount,Rapids.UnsupportedSteepAreaM2,Contact);
}
int main(int argc,char** argv){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const bool Full=argc==2&&std::string_view(argv[1])=="--full-mesh";
    Validate(UINT64_C(0x48414e414d493031),Full);Validate(UINT64_C(0x48414e414d493032),Full);
}
