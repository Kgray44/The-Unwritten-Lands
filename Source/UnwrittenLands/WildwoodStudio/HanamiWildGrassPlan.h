#pragma once
#include "AuthoredGrassFamily.h"
namespace WildwoodStudio::HanamiWildGrass {
namespace A=ForestArt;namespace G=Ecology::AuthoredGrassFamily;namespace O=Ecology::BermudaOrganicBeds;
inline constexpr unsigned MaxUnits=1280,MaxRoots=32000,MaxFallback=1200000,MaxSource=12000000,PerTileUnits=128,PerTileRoots=3555,PerTileFallback=100000,PerTileSource=1250000;
// Native Nanite assets have independently read source and render fallback
// counts. Neither is a claim of actual submitted visible GPU triangles.
inline constexpr double MinBurial=.003,MaxBurial=.033,MinEmergence=.006,Seam=.005;
struct Source{G::Source Data;std::vector<G::Root> Emergence;unsigned Fallback=0;};
struct Budget{unsigned Units=0,Roots=0,Fallback=0,Source=0;};
struct Seat {G::Seat Pose;unsigned SourceIndex=0;};
struct Plan{std::vector<Seat> Seats;Budget Cost;unsigned Considered=0,HabitatRejected=0,Obstacles=0,FitRejected=0,SpacingRejected=0,BudgetRejected=0,EligibleCells=0;double SourceProjection=0.,EligibleM2=0.;};
inline bool Valid(const Source& S){if(!G::TrialEligible(S.Data)||S.Data.NativeHeightM<.35||S.Data.NativeHeightM>.66||S.Emergence.size()!=S.Data.Roots.size()||!S.Fallback||S.Fallback>S.Data.NativeTriangles)return false;for(std::size_t I=0;I<S.Emergence.size();++I){const auto& B=S.Data.Roots[I];const auto& E=S.Emergence[I];if(!G::FiniteRoot(E)||std::abs(E.Z-B.Z-.055)>.00001)return false;}return true;}
inline bool Spend(Budget& Used,const Budget& Limit,const Source& S){if(Used.Units>=Limit.Units||Used.Roots>Limit.Roots||Used.Fallback>Limit.Fallback||Used.Source>Limit.Source||S.Data.Roots.size()>Limit.Roots-Used.Roots||S.Fallback>Limit.Fallback-Used.Fallback||S.Data.NativeTriangles>Limit.Source-Used.Source)return false;++Used.Units;Used.Roots+=unsigned(S.Data.Roots.size());Used.Fallback+=S.Fallback;Used.Source+=S.Data.NativeTriangles;return true;}
inline double Density(const A::Site& H,double Light,double Slow){
 if(!H.Valid||H.Wet||H.Channel||!H.Biome.Active||H.WaterDepthM>.001||H.Slope>.40||H.NormalZ<.92||H.Moisture<.15||H.Moisture>.95||H.RockPotential>=.56||H.DrainageDistanceM<1.4||!std::isfinite(Light+Slow+H.Biome.Grass))return 0.;
 const auto S=[](double V){return A::Smooth(std::clamp(V,0.,1.));};
 const double Open=S((Light-.32)/.37),Mapped=S(H.Biome.Grass/.60),Rock=1.-.65*S((H.RockPotential-.28)/.28);
 return std::clamp(Open*Mapped*Rock*(.84+.16*std::clamp(Slow,0.,1.)),0.,1.);
}
struct Basis{double UX=0.,UY=0.,UZ=0.,VX=0.,VY=0.,VZ=0.,NX=0.,NY=0.,NZ=1.;bool Valid=false;};
inline Basis Frame(const A::Site& H,double Yaw){const double L=std::sqrt(H.NormalX*H.NormalX+H.NormalY*H.NormalY+H.NormalZ*H.NormalZ);if(!std::isfinite(L)||L<.99||L>1.01)return {};Basis B;B.NX=H.NormalX/L;B.NY=H.NormalY/L;B.NZ=H.NormalZ/L;const double C=std::cos(Yaw),S=std::sin(Yaw),D=C*B.NX+S*B.NY,U=std::sqrt((C-D*B.NX)*(C-D*B.NX)+(S-D*B.NY)*(S-D*B.NY)+D*D*B.NZ*B.NZ);if(U<.9)return {};B.UX=(C-D*B.NX)/U;B.UY=(S-D*B.NY)/U;B.UZ=-D*B.NZ/U;B.VX=B.NY*B.UZ-B.NZ*B.UY;B.VY=B.NZ*B.UX-B.NX*B.UZ;B.VZ=B.NX*B.UY-B.NY*B.UX;B.Valid=true;return B;}
inline G::Root Offset(const Basis& B,const G::Root& R){return {B.UX*R.X+B.VX*R.Y+B.NX*R.Z,B.UY*R.X+B.VY*R.Y+B.NY*R.Z,B.UZ*R.X+B.VZ*R.Y+B.NZ*R.Z};}
template<class Sample,class Light,class Foot,class Heel>
Plan Build(int TX,int TY,std::uint64_t Seed,const std::vector<Source>& Sources,Budget Limit,const Sample& Query,const Light& Sun,const Foot& Clear,const Heel& RootClear){
 Plan Out;if(Sources.size()!=6)return Out;for(const auto& S:Sources)if(!Valid(S))return Out;
 const double X0=TX*A::TileM,Y0=TY*A::TileM;O::RootIndex Across;
 // Per-metre cells distribute the budget throughout eligible ground first,
 // then infill in a second offset pass. No selected rectangular sod patches.
 struct C{std::uint64_t Id;double X,Y,Yaw;unsigned Pass;};std::vector<C> Sites;Sites.reserve(1024);
 for(unsigned Pass=0;Pass<3;++Pass)for(int Y=0;Y<16;++Y)for(int X=0;X<16;++X){
  const auto K=A::Key(TX*16+X,TY*16+Y,Seed,0x83ba6210ull+Pass);const double DX=(Pass==0?.20:Pass==1?.72:.48)+.39*(A::Unit(K^1ull)-.5),DY=(Pass==0?.25:Pass==1?.74:.49)+.39*(A::Unit(K^2ull)-.5);
  Sites.push_back({K?K:1ull,X0+X+DX,Y0+Y+DY,2.*A::Pi*A::Unit(K^3ull),Pass});
 }
 std::sort(Sites.begin(),Sites.end(),[](const C& L,const C& R){return L.Pass!=R.Pass?L.Pass<R.Pass:L.Id<R.Id;});
 for(const auto& C0:Sites){
  if(Out.Cost.Units>=Limit.Units)break;++Out.Considered;const auto H=Query(C0.X,C0.Y);const double Light0=Sun(C0.X,C0.Y,H),Slow=A::Region(C0.X,C0.Y,12.,Seed,0x83ba6211ull),Weight=Density(H,Light0,Slow);
  if(C0.Pass==0&&Weight>0.){++Out.EligibleCells;Out.EligibleM2+=Weight;}
  if(Weight<=0.||A::Unit(C0.Id^4ull)>Weight*(C0.Pass==0?1.:C0.Pass==1?.82:.55)){++Out.HabitatRejected;continue;}
  const auto B=Frame(H,C0.Yaw);if(!B.Valid){++Out.FitRejected;continue;}
  std::array<unsigned,6> Order{{0,1,2,3,4,5}};
  // Height varies gradually with light. All six original forms remain at
  // exact authored scale, no noise-tint, no crop, no synthesized geometry.
  const double Target=.35+.28*A::Smooth(std::clamp((Light0-.38)/.50,0.,1.));
  std::sort(Order.begin(),Order.end(),[&](unsigned L,unsigned R){const auto Score=[&](unsigned I){return std::abs(Sources[I].Data.NativeHeightM-Target)+.13*A::Unit(C0.Id^A::Mix(I));};return Score(L)!=Score(R)?Score(L)<Score(R):L<R;});
  for(unsigned I:Order){const auto& S=Sources[I];if(!G::Suitable(S.Data,H,Light0,Slow))continue;Budget Next=Out.Cost;if(!Spend(Next,Limit,S)){++Out.BudgetRejected;continue;}
   if(!Clear(C0.X,C0.Y,S.Data.NativeRadiusM)){++Out.Obstacles;continue;}
   double Low=-1.e20,High=1.e20;bool Fits=true;std::vector<O::Point> Roots;Roots.reserve(S.Data.Roots.size());
   for(std::size_t J=0;J<S.Data.Roots.size();++J){const auto R=Offset(B,S.Data.Roots[J]),E=Offset(B,S.Emergence[J]);const double X=C0.X+R.X,Y=C0.Y+R.Y,EX=C0.X+E.X,EY=C0.Y+E.Y;
    // Only true roots have signed tile ownership, so blades may naturally
    // overhang the seam. The 10mm combined root margins avoid duplication.
    if(X<X0+Seam||X>X0+A::TileM-Seam||Y<Y0+Seam||Y>Y0+A::TileM-Seam||!RootClear(X,Y,.004)){Fits=false;break;}
    const auto Q=Query(X,Y),U=Query(EX,EY);const double QL=Sun(X,Y,Q),QP=A::Region(X,Y,12.,Seed,0x83ba6211ull);
    if(!G::Suitable(S.Data,Q,QL,QP)||!Q.Biome.Active||Q.Biome.Grass<=0.||!U.Valid||U.Wet||U.Channel||U.WaterDepthM>.001){Fits=false;break;}
    Low=std::max({Low,Q.HeightM-R.Z-MaxBurial,U.HeightM-E.Z+MinEmergence});High=std::min(High,Q.HeightM-R.Z-MinBurial);if(Low>High){Fits=false;break;}
    Roots.push_back({X,Y});
   }
   if(!Fits||!std::isfinite(Low+High)||Low>High){++Out.FitRejected;continue;}
   if(!Across.Clears(Roots)){++Out.SpacingRejected;continue;}
   Across.Add(Roots);Out.Cost=Next;Out.SourceProjection+=S.Data.ProjectedUnionM2;
   Out.Seats.push_back({{C0.Id,S.Data.Id,C0.X,C0.Y,(Low+High)*.5,C0.Yaw,0.,S.Data.ProjectedUnionM2,S.Data.NativeTriangles,unsigned(Roots.size()),B.NX,B.NY,B.NZ},I});break;
  }
 }
 return Out;
}
// Strip only old grass after canonical non-grass planning so every other
// retained source ID, pose, contact, shrub/fern/moss/dry branch is untouched.
inline void ReplaceLegacy(A::TilePlan& P){
 for(const auto& I:P.Items)if(I.Kind==A::Role::Grass&&I.HabitatRecoveryTriangles){if(!P.HabitatRecoveryRoots||!P.HabitatRecoveryGuilds[0]||P.HabitatRecoveryTriangles<I.HabitatRecoveryTriangles||(I.HabitatLushRoot&&(!P.HabitatLushRoots||P.HabitatLushTriangles<I.HabitatRecoveryTriangles))){++P.Truncated;return;}--P.HabitatRecoveryRoots;--P.HabitatRecoveryGuilds[0];P.HabitatRecoveryTriangles-=I.HabitatRecoveryTriangles;if(I.HabitatLushRoot){--P.HabitatLushRoots;P.HabitatLushTriangles-=I.HabitatRecoveryTriangles;}}
 P.Items.erase(std::remove_if(P.Items.begin(),P.Items.end(),[](const A::Placement& I){return I.Kind==A::Role::Grass;}),P.Items.end());
 P.GrassSwardTier=P.GrassSwardTarget=P.GrassSwardRequested=P.GrassSwardAccepted=P.GrassSwardParents=0;P.GrassSwardAreaM2=P.GrassSwardEnvelopeM2=0.;
 P.HanamiV9Patches=P.HanamiV9ReachedEnvelopeGoal=P.HanamiV9CResearch=P.HanamiV9BaselineRoots=P.HanamiV9AdditivePatches=P.HanamiV9AdditiveRoots=0;P.HanamiV9AdditiveAreaM2=0.;
 P.HanamiFieldPatches=P.HanamiFieldRoots=P.HanamiFieldNearTriangles=P.HanamiFieldTallTriangles=0;P.HanamiFieldEligibleM2=P.HanamiFieldSourceProjectionM2=0.;
}
}
