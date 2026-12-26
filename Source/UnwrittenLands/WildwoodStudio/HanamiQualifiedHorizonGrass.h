#pragma once
#include "HanamiHorizonEcology.h"
namespace WildwoodStudio::HanamiQualifiedHorizonGrass {
namespace A=ForestArt;namespace H=HanamiHorizonEcology;
// Metadata from actual owned Project Nature native source audit. Opaque XY
// union is a measured upper bound, NOT the alpha-masked or optical result.
struct Form{std::string_view Mesh;unsigned Triangles,Groups;double Width,Depth,Height,OpaqueUpperM2;};
inline constexpr std::array<Form,2> Forms{{
 {"/Game/PN_FoliageCollection/Meshes/grassMesh/grass_12_01_mesh",68,6,.221932449,.418152428,.18329537,.007472},
 {"/Game/PN_FoliageCollection/Meshes/grassMesh/lowGrass_01_01_SM",356,70,.408275813,.407574365,.2239597,.024812}
}};
struct HeelPoint{double X=0.,Y=0.,Z=0.;};
struct RootSupport{
 double X=0.,Y=0.,Z=0.,PivotU=0.,PivotV=0.,HeelRadiusM=.004;
 std::vector<HeelPoint> ActualBottom;
};
struct QualifiedSource{
 unsigned Variant=0,SourceTriangles=0;
 double ExactAlphaProjectionM2=0.;
 std::vector<RootSupport> ActualRoots;
 // No synthetic/metadata-only enable path: original native geometry and
 // decoded PIV/VEC, effective opacity and owner wind must be real.
 bool ExactNativeClosure=false,ExactSourceCornerOwner=false,AlphaMeasured=false,NativePivotDecoded=false,ActualOwnerWindVerified=false,NativeMotionVerified=false;
};
inline bool Valid(const QualifiedSource& S){
 if(S.Variant>=Forms.size())return false;const auto& D=Forms[S.Variant];
 if(!S.ExactNativeClosure||!S.ExactSourceCornerOwner||!S.AlphaMeasured||!S.NativePivotDecoded||!S.ActualOwnerWindVerified||!S.NativeMotionVerified||
    S.SourceTriangles!=D.Triangles||S.ActualRoots.size()!=D.Groups||!(S.ExactAlphaProjectionM2>0.)||S.ExactAlphaProjectionM2>D.OpaqueUpperM2+.00002)return false;
 std::set<std::pair<double,double>> Keys;
 for(const auto& R:S.ActualRoots){
  if(!std::isfinite(R.X+R.Y+R.Z+R.PivotU+R.PivotV+R.HeelRadiusM)||std::abs(R.X)>D.Width||std::abs(R.Y)>D.Depth||std::abs(R.Z)>.02||R.HeelRadiusM<.004||R.HeelRadiusM>.05||R.PivotU<=0.||R.PivotU>=1.||R.PivotV<=0.||R.PivotV>=1.||!Keys.emplace(R.PivotU,R.PivotV).second||
     R.ActualBottom.size()<2||R.ActualBottom.size()>16)return false;
  for(const auto& B:R.ActualBottom)if(!std::isfinite(B.X+B.Y+B.Z)||std::hypot(B.X-R.X,B.Y-R.Y)>R.HeelRadiusM+1.e-8||std::abs(B.Z-R.Z)>.0040001)return false;
 }
 return true;
}
inline bool ValidAt(const std::array<QualifiedSource,2>& Sources,unsigned V){return V<Sources.size()&&Sources[V].Variant==V&&Valid(Sources[V]);}
inline constexpr unsigned MaxChunks=H::MaxChunks,MaxClumpsPerChunk=H::MaxRootsPerChunk,MaxSupportRaysPerChunk=4096;
inline constexpr double MidStartM=38.,FarEndM=160.,PhysicalBottomResidualM=.015,RootRadiusM=.004;
struct ChunkChoice{H::Chunk Tile;double DistanceM=0.;unsigned Band=0;};
inline double WorldEntry(std::uint64_t Id){return MidStartM+10.*A::Unit(A::Mix(Id^0xc7a910ull));}
inline double WorldExit(std::uint64_t Id){return FarEndM-12.*A::Unit(A::Mix(Id^0xc7a911ull));}
// Camera yaw-independent signed spatial residency. World IDs and habitat
// remain unchanged, while a bounded owner can move detail to the next field.
// A mix of mid/outer chunks and octants avoids all capacity clustering into
// one favorite hillside. Existing full source cost is charged, not fallback.
inline std::vector<ChunkChoice> Select(std::vector<H::Chunk> Rows,double X,double Y,H::Budget Limit,const std::set<std::uint64_t>& Resident={}){
 if(!std::isfinite(X+Y)||!Limit.Roots||Limit.Triangles<Forms[0].Triangles)return {};
 struct Ranked{ChunkChoice C;unsigned Sector=0;double Priority=0.;};std::vector<Ranked> Q;
 for(const auto& C:Rows){
  const double DX=(C.X+.5)*A::TileM-X,DY=(C.Y+.5)*A::TileM-Y,D=std::hypot(DX,DY);const bool Prior=Resident.count(C.Id)!=0;
  if(!C.Id||C.Score<=0.||D<WorldEntry(C.Id)-(Prior?3.:0.)||D>WorldExit(C.Id)+(Prior?3.:0.))continue;
  const unsigned Band=D<80.?0u:D<120.?1u:2u;
  const unsigned Sector=unsigned(std::min(7.,std::floor((std::atan2(DY,DX)+A::Pi)/(2.*A::Pi)*8.)));
  Q.push_back({{C,D,Band},Sector,C.Score*(Prior?1.08:1.)});
 }
 std::sort(Q.begin(),Q.end(),[](const Ranked& L,const Ranked& R){return L.Priority!=R.Priority?L.Priority>R.Priority:L.C.Tile.Id<R.C.Tile.Id;});
 std::array<unsigned,24> PerRegion{};std::set<std::pair<int,int>> Seen;
 std::vector<ChunkChoice> Out;
 // Each pass allows at most one additional real tile per distance/sector
 // bucket; vacant buckets donate capacity, never invent grass on bare rock.
 const unsigned Cap=std::min(MaxChunks,std::min(Limit.Roots,Limit.Triangles/Forms[0].Triangles));
 for(unsigned Pass=1;Pass<=Cap&&Out.size()<Cap;++Pass)for(const auto& R:Q){
  const auto Key=std::pair<int,int>{R.C.Tile.X,R.C.Tile.Y};auto& Count=PerRegion[8*R.C.Band+R.Sector];
  if(Count>=Pass||Seen.count(Key))continue;Seen.insert(Key);++Count;Out.push_back(R.C);if(Out.size()>=Cap)break;
 }
 return Out;
}
struct Stock{unsigned Clumps=0,SourceTriangles=0,SupportRays=0;double MaskedSourceProjectionSumM2=0.;};
inline unsigned SupportCount(const QualifiedSource& S){unsigned N=0;for(const auto& R:S.ActualRoots)N+=unsigned(R.ActualBottom.size());return N;}
inline bool Spend(Stock& Used,const QualifiedSource& S,H::Budget Limit,unsigned SupportLimit=MaxSupportRaysPerChunk){
 if(!Valid(S)||Used.Clumps>=Limit.Roots||Used.SourceTriangles>Limit.Triangles||Used.SupportRays>SupportLimit||S.SourceTriangles>Limit.Triangles-Used.SourceTriangles||SupportCount(S)>SupportLimit-Used.SupportRays)return false;
 ++Used.Clumps;Used.SourceTriangles+=S.SourceTriangles;Used.SupportRays+=SupportCount(S);Used.MaskedSourceProjectionSumM2+=S.ExactAlphaProjectionM2;return true;
}
struct Seat{std::uint64_t Id=0;unsigned Variant=0;double X=0.,Y=0.,Z=0.,Yaw=0.,NX=0.,NY=0.,NZ=1.,MaxRootResidualM=0.;};
template<class Sampler,class LightAt,class ClearRoot>
bool SeatSource(const QualifiedSource& S,Seat& P,const Sampler& Sample,const LightAt& Light,const ClearRoot& Clear){
 if(!Valid(S)||P.Variant!=S.Variant||!P.Id)return false;
 const auto Center=Sample(P.X,P.Y);
 if(!A::Safe(Center,.50,1.4)||!Center.Biome.Active||Center.Biome.Grass<=0.||Center.Wet||Center.Channel||Center.WaterDepthM>.001||Center.NormalZ<.89||Center.RockPotential>=.60||Light(P.X,P.Y,Center)<.56)return false;
 const double NormalLength=std::sqrt(Center.NormalX*Center.NormalX+Center.NormalY*Center.NormalY+Center.NormalZ*Center.NormalZ);
 if(std::abs(NormalLength-1.)>.001)return false;
 // Orthogonal native-scale frame: project authored yaw onto actual tangent.
 const std::array<double,3> N{Center.NormalX,Center.NormalY,Center.NormalZ};
 const std::array<double,3> Yaw{std::cos(P.Yaw),std::sin(P.Yaw),0.};
 const double Dot=Yaw[0]*N[0]+Yaw[1]*N[1];std::array<double,3> U{Yaw[0]-Dot*N[0],Yaw[1]-Dot*N[1],-Dot*N[2]};
 const double Len=std::sqrt(U[0]*U[0]+U[1]*U[1]+U[2]*U[2]);if(Len<=0.)return false;for(auto& K:U)K/=Len;
 const std::array<double,3> V{N[1]*U[2]-N[2]*U[1],N[2]*U[0]-N[0]*U[2],N[0]*U[1]-N[1]*U[0]};
 double Lowest=1.e9,Highest=-1.e9;
 for(const auto& R:S.ActualRoots)for(const auto& B:R.ActualBottom){
  const double X=P.X+B.X*U[0]+B.Y*V[0]+B.Z*N[0],Y=P.Y+B.X*U[1]+B.Y*V[1]+B.Z*N[1];
  const auto Site=Sample(X,Y);
  if(!A::Safe(Site,.50,1.4)||!Site.Biome.Active||Site.Biome.Grass<=0.||Site.Wet||Site.Channel||Site.WaterDepthM>.001||Site.NormalZ<.89||Site.RockPotential>=.60||Light(X,Y,Site)<.56||!Clear(X,Y,std::max(RootRadiusM,R.HeelRadiusM)))return false;
  const double Required=Site.HeightM-(B.X*U[2]+B.Y*V[2]+B.Z*N[2]);Lowest=std::min(Lowest,Required);Highest=std::max(Highest,Required);
 }
 // One rigid model, native size, bounded contact deviation for every
 // original source bottom. No stretching, fake root, or blanket seat.
 const double Z=.5*(Lowest+Highest),Error=.5*(Highest-Lowest);
 if(!std::isfinite(Z+Error)||Error>PhysicalBottomResidualM)return false;
 P.Z=Z;P.NX=N[0];P.NY=N[1];P.NZ=N[2];P.MaxRootResidualM=Error;return true;
}
struct PatchPlan{H::Chunk Cell;std::vector<Seat> Seats;Stock Used;unsigned Considered=0,HabitatRejected=0,SourceRejected=0,ClearanceRejected=0,SeatRejected=0,BudgetRejected=0;};
template<class Sampler,class ClearRoot>
PatchPlan Build(const H::Chunk& Chunk,std::uint64_t Seed,H::Budget Limit,const std::array<QualifiedSource,2>& Sources,const Sampler& Sample,const ClearRoot& Clear,
    const A::CrownMetrics& Metrics,const A::TilePlan& CanonicalNear,const std::vector<A::Placement>& Crowns,const std::vector<A::Placement>& Midstory){
 PatchPlan Out;Out.Cell=Chunk;
 if(!Chunk.Id||Chunk.Score<=0.||CanonicalNear.X!=Chunk.X||CanonicalNear.Y!=Chunk.Y||(!ValidAt(Sources,0)&&!ValidAt(Sources,1)))return Out;
 Limit.Roots=std::min(Limit.Roots,MaxClumpsPerChunk);
 struct Candidate{Seat Pose;double Weight=0.;};std::vector<Candidate> Candidates;
 const double MinX=Chunk.X*A::TileM,MinY=Chunk.Y*A::TileM;
 constexpr double Pitch=.46;
 const auto Light=[&](double X,double Y,const A::Site& Site){return A::GroundLightAt(X,Y,Site,Metrics,Crowns,Midstory);};
 for(int J=int(std::floor(MinY/Pitch));J<=int(std::ceil((MinY+A::TileM)/Pitch));++J)
 for(int I=int(std::floor(MinX/Pitch));I<=int(std::ceil((MinX+A::TileM)/Pitch));++I){
  const auto K=A::Key(I,J,Seed,0xc7a912ull);
  const double X=(I+.5)*Pitch+.30*(A::Unit(K^1ull)-.5),Y=(J+.5)*Pitch+.30*(A::Unit(K^2ull)-.5);
  if(X<MinX+.23||Y<MinY+.23||X>=MinX+A::TileM-.23||Y>=MinY+A::TileM-.23)continue;
  ++Out.Considered;
  const auto O=H::At(Seed,X,Y,Sample,Metrics,Crowns,Midstory);
  // Preserve coherent mapped habitat rather than independent speckles.
  constexpr double PatchPitch=3.7;
  const auto PK=A::Key(int(std::floor(X/PatchPitch)),int(std::floor(Y/PatchPitch)),Seed,0xc7a913ull);
  if(O.Total()<=0.||A::Unit(PK^3ull)>O.Total()){++Out.HabitatRejected;continue;}
  unsigned V=O.Open>=O.Edge&&A::Unit(K^4ull)<.68?1u:0u;
  if(!ValidAt(Sources,V))V=1u-V;
  if(!ValidAt(Sources,V)){++Out.SourceRejected;continue;}
  Seat P{A::Mix(K^0xc7a914ull),V,X,Y,0.,2.*A::Pi*A::Unit(K^5ull)};Candidates.push_back({P,O.Total()});
 }
 std::sort(Candidates.begin(),Candidates.end(),[](const Candidate& L,const Candidate& R){return L.Weight!=R.Weight?L.Weight>R.Weight:L.Pose.Id<R.Pose.Id;});
 for(auto C:Candidates){
  const auto& S=Sources[C.Pose.Variant];const auto& D=Forms[C.Pose.Variant];
  Stock Tentative=Out.Used;if(!Spend(Tentative,S,Limit)){++Out.BudgetRejected;continue;}
  // Existing near/canonical roots retain authority; source AABB-sized
  // conservative heel disk avoids placing a different model through them.
  const auto Site=Sample(C.Pose.X,C.Pose.Y);
  A::Placement Candidate{C.Pose.Id,Chunk.Id,A::Assembly::GroundMass,A::Role::Grass,0,C.Pose.X,C.Pose.Y,Site.HeightM,Site.NormalX,Site.NormalY,Site.NormalZ,C.Pose.Yaw,1.,0.,.5*std::hypot(D.Width,D.Depth),.01,A::Contact::Rooted};
  bool Conflict=false;for(const auto& Q:CanonicalNear.Items)if(H::Conflict(Candidate,Q)){Conflict=true;break;}
  if(Conflict){++Out.ClearanceRejected;continue;}
  for(const auto& Q:Out.Seats){const auto& Other=Forms[Q.Variant];if(std::hypot(C.Pose.X-Q.X,C.Pose.Y-Q.Y)<.5*(std::hypot(D.Width,D.Depth)+std::hypot(Other.Width,Other.Depth))){Conflict=true;break;}}
  if(Conflict){++Out.ClearanceRejected;continue;}
  if(!SeatSource(S,C.Pose,Sample,Light,Clear)){++Out.SeatRejected;continue;}
  Out.Used=Tentative;Out.Seats.push_back(C.Pose);
 }
 return Out;
}
// Native consumer must emit real per-source support rays, actual native
// transforms, exact original texture/motion bindings and noncolliding batches.
// This source-only planner has no API for making unqualified geometry visible.

}
