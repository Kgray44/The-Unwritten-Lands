#pragma once
#include "AuthoredGrassFamily.h"
#include <cstddef>
namespace WildwoodStudio::HanamiWildGrass {
namespace A=ForestArt;namespace G=Ecology::AuthoredGrassFamily;namespace O=Ecology::BermudaOrganicBeds;
inline constexpr unsigned MaxUnits=1280,MaxRoots=32000,MaxFallback=1200000,MaxSource=12000000,PerTileUnits=128,PerTileRoots=3555,PerTileFallback=100000,PerTileSource=1250000;
// Native Nanite assets have independently read source and render fallback
// counts. Neither is a claim of actual submitted visible GPU triangles.
inline constexpr double MinBurial=.003,MaxBurial=.033,MinEmergence=.006,Seam=.005;
struct Source{G::Source Data;std::vector<G::Root> Emergence;unsigned Fallback=0;bool Low=false;};
struct Budget{unsigned Units=0,Roots=0,Fallback=0,Source=0;};
inline constexpr Budget StableNear{96,2000,95000,850000},StableMedium{24,850,19000,240000};
inline constexpr unsigned DenseAnchorMax=8,DensePerAnchor=12;
inline constexpr double DenseRadiusM=1.1;
// Additional source projection SUM per actually open meadow cell; this is
// a design target, NOT visible raster coverage or a closed geometric union.
inline constexpr double OpenAreaGoal=.15;
inline constexpr Budget HighNearSelection{240,8400,200000,2400000};
inline constexpr unsigned NearHighRootReserve=20000,NearHighFallbackReserve=630000,NearHighSourceReserve=7800000;
inline constexpr unsigned NearBaselineRoots=600,NearBaselineFallback=35000,NearBaselineSource=400000;
// Mandatory primary HISM instance reserve, separate from PN endpoints and
// existing global cap. Medium's exact root budget bounds the number of
// eligible tall source units independently of any artistic density target.
inline unsigned PrimaryMediumReserve(unsigned RootBudget,unsigned MinimumSourceRoots){
 return MinimumSourceRoots?std::min(StableMedium.Units,RootBudget/MinimumSourceRoots):StableMedium.Units;
}
inline unsigned PrimaryAvailable(unsigned Used,unsigned OtherMandatoryReserve){
 return Used>=MaxUnits||OtherMandatoryReserve>=MaxUnits-Used?0u:MaxUnits-Used-OtherMandatoryReserve;
}
inline unsigned RequiredPrimaryRebalance(unsigned Used,unsigned MissingReserve){
 return Used>=MaxUnits?MissingReserve+(Used-MaxUnits):MissingReserve>MaxUnits-Used?MissingReserve-(MaxUnits-Used):0u;
}
inline unsigned RebalancedNearLimit(unsigned Existing,unsigned Deficit){
 if(Existing<=StableNear.Units)return Existing;
 return Existing-std::min(Deficit,Existing-StableNear.Units);
}

struct Seat {G::Seat Pose;unsigned SourceIndex=0;};
struct Plan{std::vector<Seat> Seats;Budget Cost;unsigned Considered=0,HabitatRejected=0,Obstacles=0,FitRejected=0,SpacingRejected=0,BudgetRejected=0,EligibleCells=0;double SourceProjection=0.,EligibleM2=0.;unsigned DenseAnchors=0,DenseUnits=0;double DenseProjection=0.;unsigned OpenAreaEligibleCells=0,OpenAreaAddedUnits=0,LowUnits=0,TallAccentUnits=0;double LowProjection=0.,TallAccentProjection=0.;unsigned TallOpenRequests=0,TallOpenAccepted=0,TallOpenLowFallback=0;double TallOpenProjection=0.;double OpenAreaGoalM2=0.,OpenAreaAddedProjection=0.;std::array<double,256> OpenAreaCellGoals{};};
inline bool Valid(const Source& S){if(!G::TrialEligible(S.Data)||(S.Low?(S.Data.NativeHeightM<.10||S.Data.NativeHeightM>.30):(S.Data.NativeHeightM<.35||S.Data.NativeHeightM>.66))||S.Emergence.size()!=S.Data.Roots.size()||!S.Fallback||S.Fallback>S.Data.NativeTriangles)return false;for(std::size_t I=0;I<S.Emergence.size();++I){const auto& B=S.Data.Roots[I];const auto& E=S.Emergence[I];if(!G::FiniteRoot(E)||std::abs(E.Z-B.Z-.055)>.00001)return false;}return true;}
inline bool WideLowSourceGain(const Source& Candidate,const Source& Control){
 if(!Valid(Candidate)||!Valid(Control)||!Candidate.Low||!Control.Low||Candidate.Data.Kind!=G::Family::ClovirenNanite||Control.Data.Kind!=G::Family::ClovirenNanite||Candidate.Data.Mode!=Control.Data.Mode||Candidate.Data.NativeWidthM<=Control.Data.NativeWidthM||Candidate.Data.NativeDepthM<=Control.Data.NativeDepthM)return false;
 const double Cost=std::max({1.,double(Candidate.Data.Roots.size())/Control.Data.Roots.size(),double(Candidate.Fallback)/Control.Fallback,double(Candidate.Data.NativeTriangles)/Control.Data.NativeTriangles});
 return Candidate.Data.ProjectedUnionM2>=1.15*Cost*Control.Data.ProjectedUnionM2;
}
inline bool Spend(Budget& Used,const Budget& Limit,const Source& S){if(Used.Units>=Limit.Units||Used.Roots>Limit.Roots||Used.Fallback>Limit.Fallback||Used.Source>Limit.Source||S.Data.Roots.size()>Limit.Roots-Used.Roots||S.Fallback>Limit.Fallback-Used.Fallback||S.Data.NativeTriangles>Limit.Source-Used.Source)return false;++Used.Units;Used.Roots+=unsigned(S.Data.Roots.size());Used.Fallback+=S.Fallback;Used.Source+=S.Data.NativeTriangles;return true;}
inline double Density(const A::Site& H,double Light,double Slow){
 if(!H.Valid||H.Wet||H.Channel||!H.Biome.Active||H.WaterDepthM>.001||H.Slope>.40||H.NormalZ<.92||H.Moisture<.15||H.Moisture>.95||H.RockPotential>=.56||H.DrainageDistanceM<1.4||!std::isfinite(Light+Slow+H.Biome.Grass))return 0.;
 const auto S=[](double V){return A::Smooth(std::clamp(V,0.,1.));};
 const double Open=S((Light-.32)/.37),Mapped=S(H.Biome.Grass/.60),Rock=1.-.65*S((H.RockPotential-.28)/.28);
 return std::clamp(Open*Mapped*Rock*(.84+.16*std::clamp(Slow,0.,1.)),0.,1.);
}
inline double LowSwardCoverageGoal(const A::Site& H,double Light,double Slow){
 const double W0=Density(H,Light,Slow);if(W0<=0.||Light<=.46||H.Exposure<=.34)return 0.;
 // Do not multiply openness and exposure twice: mapped density already
 // carries a canopy response. Actual source area targets not promises.
 return .20*W0;
}
inline double OpenCoverageGoal(const A::Site& H,double Light,double Slow){
 const double Weight=Density(H,Light,Slow);
 if(Weight<=0.||Light<=.46||H.Exposure<=.34)return 0.;
 const double Open=A::Smooth(std::clamp((Light-.46)/.34,0.,1.));
 const double Exposed=A::Smooth(std::clamp((H.Exposure-.34)/.40,0.,1.));
 return OpenAreaGoal*Weight*Open*Exposed;
}
// Optional native-scale tall stock in genuinely open sun pockets. A continuous
// light/exposure transition keeps shaded and thinning-canopy low sward prior.
// This selects only existing measured geometry, not a new density multiplier.
inline double TallOpenWeight(const A::Site& H,double Light,double Slow){
 const double D=Density(H,Light,Slow);if(D<=0.)return 0.;
 return A::Smooth(std::clamp((Light-.56)/.26,0.,1.))*A::Smooth(std::clamp((H.Exposure-.38)/.35,0.,1.))*A::Smooth(std::clamp((D-.35)/.35,0.,1.));
}
struct Basis{double UX=0.,UY=0.,UZ=0.,VX=0.,VY=0.,VZ=0.,NX=0.,NY=0.,NZ=1.;bool Valid=false;};
inline Basis Frame(const A::Site& H,double Yaw){const double L=std::sqrt(H.NormalX*H.NormalX+H.NormalY*H.NormalY+H.NormalZ*H.NormalZ);if(!std::isfinite(L)||L<.99||L>1.01)return {};Basis B;B.NX=H.NormalX/L;B.NY=H.NormalY/L;B.NZ=H.NormalZ/L;const double C=std::cos(Yaw),S=std::sin(Yaw),D=C*B.NX+S*B.NY,U=std::sqrt((C-D*B.NX)*(C-D*B.NX)+(S-D*B.NY)*(S-D*B.NY)+D*D*B.NZ*B.NZ);if(U<.9)return {};B.UX=(C-D*B.NX)/U;B.UY=(S-D*B.NY)/U;B.UZ=-D*B.NZ/U;B.VX=B.NY*B.UZ-B.NZ*B.UY;B.VY=B.NZ*B.UX-B.NX*B.UZ;B.VZ=B.NX*B.UY-B.NY*B.UX;B.Valid=true;return B;}
inline G::Root Offset(const Basis& B,const G::Root& R){return {B.UX*R.X+B.VX*R.Y+B.NX*R.Z,B.UY*R.X+B.VY*R.Y+B.NY*R.Z,B.UZ*R.X+B.VZ*R.Y+B.NZ*R.Z};}
template<class Sample,class Light,class Foot,class Heel>
Plan Build(int TX,int TY,std::uint64_t Seed,const std::vector<Source>& Sources,Budget Limit,const Sample& Query,const Light& Sun,const Foot& Clear,const Heel& RootClear,bool StablePrefix=false,bool HighArea=false,bool FarOnly=false,bool LowSward=false,bool TallOpenStock=false,bool WideLow=false){
 Plan Out;if(WideLow?Sources.size()!=12:(Sources.size()!=6&&Sources.size()!=10))return Out;if(LowSward&&((Sources.size()!=10&& !WideLow)||FarOnly))return Out;
 if(WideLow&&(!StablePrefix||!WideLowSourceGain(Sources[10],Sources[6])||!WideLowSourceGain(Sources[11],Sources[8])))return Out;if(TallOpenStock&&(!LowSward||!HighArea||FarOnly))return Out;for(std::size_t I=0;I<Sources.size();++I)if(!Valid(Sources[I])||Sources[I].Low!=(I>=6))return Out;
 const double X0=TX*A::TileM,Y0=TY*A::TileM;O::RootIndex Across;
 // Per-metre cells distribute the budget throughout eligible ground first,
 // then infill in a second offset pass. No selected rectangular sod patches.
 struct C{std::uint64_t Id;double X,Y,Yaw;unsigned Pass;unsigned Cell=0;};
 struct Anchor{C At;double Weight;};
 std::vector<C> Sites;Sites.reserve(HighArea?2048:1024);std::vector<Anchor> Anchors;bool InfillBuilt=false;
 std::array<double,256> CellGoal{},CellProjection{};
 if(HighArea)for(int Y=0;Y<16;++Y)for(int X=0;X<16;++X){
  const double MX=X0+X+.5,MY=Y0+Y+.5;const auto H=Query(MX,MY);
  const double Goal=LowSward?LowSwardCoverageGoal(H,Sun(MX,MY,H),A::Region(MX,MY,12.,Seed,0x83ba6211ull)):OpenCoverageGoal(H,Sun(MX,MY,H),A::Region(MX,MY,12.,Seed,0x83ba6211ull));
  CellGoal[unsigned(Y*16+X)]=Goal;Out.OpenAreaCellGoals[unsigned(Y*16+X)]=Goal;if(Goal>0.){++Out.OpenAreaEligibleCells;Out.OpenAreaGoalM2+=Goal;}
 }
 if(HighArea&&!Out.OpenAreaEligibleCells){
  HighArea=false;
  Limit.Units=std::min(Limit.Units,96u);Limit.Roots=std::min(Limit.Roots,1300u);
  Limit.Fallback=std::min(Limit.Fallback,95000u);Limit.Source=std::min(Limit.Source,850000u);
 }
 for(unsigned Pass=0;Pass<3;++Pass)for(int Y=0;Y<16;++Y)for(int X=0;X<16;++X){
  const auto K=A::Key(TX*16+X,TY*16+Y,Seed,0x83ba6210ull+Pass);const double DX=(Pass==0?.20:Pass==1?.72:.48)+.39*(A::Unit(K^1ull)-.5),DY=(Pass==0?.25:Pass==1?.74:.49)+.39*(A::Unit(K^2ull)-.5);
  Sites.push_back({K?K:1ull,X0+X+DX,Y0+Y+DY,2.*A::Pi*A::Unit(K^3ull),Pass,unsigned(Y*16+X)});
 }
 if(HighArea)for(unsigned Pass=4;Pass<10;++Pass)for(int Y=0;Y<16;++Y)for(int X=0;X<16;++X){
  const unsigned Cell=unsigned(Y*16+X);if(CellGoal[Cell]<=0.)continue;
  const auto K=A::Key(TX*16+X,TY*16+Y,Seed,0x83ba62a0ull+Pass);
  // Fixed world cells and blue-noise-like offset permutation, independent
  // of camera/arrival direction; no relocated or synthetic grass.
  const unsigned J=(Pass*7+unsigned(A::Mix(K^9ull)%16))%16;
  const double DX=(double(J%4)+.5+.48*(A::Unit(K^1ull)-.5))*.25;
  const double DY=(double(J/4)+.5+.48*(A::Unit(K^2ull)-.5))*.25;
  Sites.push_back({K?K:1ull,X0+X+DX,Y0+Y+DY,2.*A::Pi*A::Unit(K^3ull),Pass,Cell});
 }
 std::sort(Sites.begin(),Sites.end(),[](const C& L,const C& R){return L.Pass!=R.Pass?L.Pass<R.Pass:L.Id<R.Id;});
 for(std::size_t Cursor=0;Cursor<Sites.size();++Cursor){
  if(Out.Cost.Units>=Limit.Units)break;
  // The first 24 accepted wide seats are a fixed world-stable prefix. Only
  // then prioritize natural infill around genuinely high-weight open anchors.
  // Medium and near use identical source selection, not budget-dependent variants.
  if(StablePrefix&&!HighArea&&!InfillBuilt&&(Out.Cost.Units>=StableMedium.Units||Sites[Cursor].Pass!=0)){
   InfillBuilt=true;
   std::sort(Anchors.begin(),Anchors.end(),[](const Anchor& L,const Anchor& R){return L.Weight!=R.Weight?L.Weight>R.Weight:L.At.Id<R.At.Id;});
   if(Anchors.size()>DenseAnchorMax)Anchors.resize(DenseAnchorMax);Out.DenseAnchors=unsigned(Anchors.size());
   std::vector<C> Dense;Dense.reserve(Anchors.size()*DensePerAnchor);
   // Interleave world-fixed rings across anchors; nonrectangular, native size,
   // no duplicate physics, height or source scale changes. Every point still
   // passes the original habitat, clearances, exact blade root and emergence.
   for(unsigned J=0;J<DensePerAnchor;++J)for(const auto& A0:Anchors){
    const auto K=A::Mix(A0.At.Id^A::Mix(0x83ba6220ull+J));
    const double Theta=A0.At.Yaw+2.399963229728653*J+.32*(A::Unit(K^7ull)-.5);
    const double Rad=.28+(DenseRadiusM-.28)*std::sqrt(double(J+1)/DensePerAnchor);
    const double X=A0.At.X+Rad*std::cos(Theta),Y=A0.At.Y+Rad*std::sin(Theta);
    if(X>=X0&&X<X0+A::TileM&&Y>=Y0&&Y<Y0+A::TileM)Dense.push_back({K?K:1ull,X,Y,2.*A::Pi*A::Unit(K^3ull),3});
   }
   Sites.insert(Sites.begin()+static_cast<std::ptrdiff_t>(Cursor),Dense.begin(),Dense.end());
  }
  const C C0=Sites[Cursor];
  const bool OpenExtra=HighArea&&Out.Cost.Units>=StableMedium.Units&&CellGoal[C0.Cell]>0.;
  if(HighArea&&Out.Cost.Units>=StableMedium.Units&&(!OpenExtra||CellProjection[C0.Cell]>=CellGoal[C0.Cell]))continue;
  ++Out.Considered;const auto H=Query(C0.X,C0.Y);const double Light0=Sun(C0.X,C0.Y,H),Slow=A::Region(C0.X,C0.Y,12.,Seed,0x83ba6211ull),Weight=Density(H,Light0,Slow);
  if(C0.Pass==0&&Weight>0.){++Out.EligibleCells;Out.EligibleM2+=Weight;}
  if(Weight<=0.||(FarOnly&&(Light0<.56||H.Exposure<=.34))||(OpenExtra&&(LowSward?LowSwardCoverageGoal(H,Light0,Slow):OpenCoverageGoal(H,Light0,Slow))<=0.)||A::Unit(C0.Id^4ull)>Weight*(C0.Pass==0?1.:C0.Pass==1?.82:C0.Pass==3||C0.Pass>=4?1.:.55)){++Out.HabitatRejected;continue;}
  const auto B=Frame(H,C0.Yaw);if(!B.Valid){++Out.FitRejected;continue;}
  std::vector<unsigned> Order;
  const bool PreferredTall=(WideLow||(TallOpenStock&&HighArea))&&A::Unit(C0.Id^0x54414c4c4f50454eull)<TallOpenWeight(H,Light0,Slow);
  if(PreferredTall)++Out.TallOpenRequests;
  const bool Accent=!WideLow&&LowSward&&!PreferredTall&&Out.LowUnits>=5&&Out.TallAccentUnits*5<Out.LowUnits&&Weight>.55&&C0.Pass<3&&A::Unit(C0.Id^0x4c4f57414343ull)<.20;
  if(PreferredTall){for(unsigned I=0;I<(WideLow?12u:10u);++I)Order.push_back(I);} // low real fallback only if tall cannot seat/spend
  else if((LowSward||WideLow)&&!Accent){for(unsigned I=6;I<(WideLow?12u:10u);++I)Order.push_back(I);}else{for(unsigned I=0;I<6;++I)Order.push_back(I);}

  // Height varies gradually with light. All six original forms remain at
  // exact authored scale, no noise-tint, no crop, no synthesized geometry.
  const double Target=LowSward&&!Accent&&!PreferredTall?.145+.14*A::Smooth(std::clamp((Light0-.38)/.50,0.,1.)):.35+.28*A::Smooth(std::clamp((Light0-.38)/.50,0.,1.));
  std::sort(Order.begin(),Order.end(),[&](unsigned L,unsigned R){if(PreferredTall&&(L<6)!=(R<6))return L<6;const auto Score=[&](unsigned I){const auto& S=Sources[I].Data;
    if(WideLow){
     // Same signed world cell order and ecological height across near/medium/far.
     // Actual root/triangle costs and projection, never nominal bounds.
     const auto& Src=Sources[I];const double HeightTarget=Src.Low?.145+.14*A::Smooth(std::clamp((Light0-.38)/.50,0.,1.)):.35+.28*A::Smooth(std::clamp((Light0-.38)/.50,0.,1.));
     const auto& Ref=Sources[Src.Low?(S.NativeHeightM<.19?6u:8u):3u];
     const double Cost=std::max({1.,double(S.Roots.size())/Ref.Data.Roots.size(),double(Src.Fallback)/Ref.Fallback,double(S.NativeTriangles)/Ref.Data.NativeTriangles});
     return -4.*S.ProjectedUnionM2/Cost+.15*std::abs(S.NativeHeightM-HeightTarget)+.009*A::Unit(C0.Id^A::Mix(I));
    }
    if(LowSward&&!Accent&&(!PreferredTall||I>=6)){const double AreaPerRoot=S.ProjectedUnionM2/double(S.Roots.size());const double LowTarget=PreferredTall?.145+.14*A::Smooth(std::clamp((Light0-.38)/.50,0.,1.)):Target;return -45.*AreaPerRoot+.18*std::abs(S.NativeHeightM-LowTarget)+.009*A::Unit(C0.Id^A::Mix(I));}
    if(OpenExtra||PreferredTall){const double AreaPerRoot=S.ProjectedUnionM2/double(S.Roots.size());return -350.*AreaPerRoot+.10*std::abs(S.NativeHeightM-Target)+.012*A::Unit(C0.Id^A::Mix(I));}
    return std::abs(S.NativeHeightM-Target)+.13*A::Unit(C0.Id^A::Mix(I));};return Score(L)!=Score(R)?Score(L)<Score(R):L<R;});
  for(unsigned I:Order){const auto& S=Sources[I];if(!G::Suitable(S.Data,H,Light0,Slow))continue;Budget Next=Out.Cost;if(!WideLow&&!Spend(Next,StablePrefix?(HighArea?HighNearSelection:StableNear):Limit,S)){++Out.BudgetRejected;continue;}
   if(!Clear(C0.X,C0.Y,S.Data.NativeRadiusM)){++Out.Obstacles;continue;}
   double Low=-1.e20,High=1.e20;bool Fits=true;std::vector<O::Point> Roots;Roots.reserve(S.Data.Roots.size());
   for(std::size_t J=0;J<S.Data.Roots.size();++J){const auto R=Offset(B,S.Data.Roots[J]),E=Offset(B,S.Emergence[J]);const double X=C0.X+R.X,Y=C0.Y+R.Y,EX=C0.X+E.X,EY=C0.Y+E.Y;
    // Only true roots have signed tile ownership, so blades may naturally
    // overhang the seam. The 10mm combined root margins avoid duplication.
    if(X<X0+Seam||X>X0+A::TileM-Seam||Y<Y0+Seam||Y>Y0+A::TileM-Seam||!RootClear(X,Y,.004)){Fits=false;break;}
    const auto Q=Query(X,Y),U=Query(EX,EY);const double QL=Sun(X,Y,Q),QP=A::Region(X,Y,12.,Seed,0x83ba6211ull);
    if(!G::Suitable(S.Data,Q,QL,QP)||(PreferredTall&&!S.Low&&TallOpenWeight(Q,QL,QP)<=0.)||(FarOnly&&(QL<.56||Q.Exposure<=.34))||(OpenExtra&&(LowSward?LowSwardCoverageGoal(Q,QL,QP):OpenCoverageGoal(Q,QL,QP))<=0.)||!Q.Biome.Active||Q.Biome.Grass<=0.||!U.Valid||U.Wet||U.Channel||U.WaterDepthM>.001){Fits=false;break;}
    Low=std::max({Low,Q.HeightM-R.Z-MaxBurial,U.HeightM-E.Z+MinEmergence});High=std::min(High,Q.HeightM-R.Z-MinBurial);if(Low>High){Fits=false;break;}
    Roots.push_back({X,Y});
   }
   if(!Fits||!std::isfinite(Low+High)||Low>High){++Out.FitRejected;continue;}
   if(!Across.Clears(Roots)){++Out.SpacingRejected;continue;}
   if(WideLow&&!Spend(Next,StablePrefix?(HighArea?HighNearSelection:StableNear):Limit,S)){++Out.BudgetRejected;return Out;}
   if(StablePrefix){Budget Actual=Out.Cost;if(!Spend(Actual,Limit,S)){if(PreferredTall&&!WideLow){++Out.BudgetRejected;continue;}return Out;}}
   Across.Add(Roots);Out.Cost=Next;Out.SourceProjection+=S.Data.ProjectedUnionM2;if(S.Low){++Out.LowUnits;Out.LowProjection+=S.Data.ProjectedUnionM2;if(PreferredTall)++Out.TallOpenLowFallback;}else if(PreferredTall){++Out.TallOpenAccepted;Out.TallOpenProjection+=S.Data.ProjectedUnionM2;}else if(LowSward){++Out.TallAccentUnits;Out.TallAccentProjection+=S.Data.ProjectedUnionM2;}
   if(HighArea){CellProjection[C0.Cell]+=S.Data.ProjectedUnionM2;if(OpenExtra){++Out.OpenAreaAddedUnits;Out.OpenAreaAddedProjection+=S.Data.ProjectedUnionM2;}}
   if(C0.Pass==3){++Out.DenseUnits;Out.DenseProjection+=S.Data.ProjectedUnionM2;}
   if(StablePrefix&&!HighArea&&!InfillBuilt&&C0.Pass==0&&Weight>=.60)Anchors.push_back({C0,Weight});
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
