#pragma once
#include "HanamiQualifiedHorizonGrass.h"
namespace WildwoodStudio::HanamiQualifiedNearGapGrass {
namespace G=HanamiQualifiedHorizonGrass;namespace H=HanamiHorizonEcology;namespace A=ForestArt;
// Alternative use of the existing horizon residual stock. No independent
// capacity multiplier and no replacement of existing rooted grass.
inline constexpr unsigned NearChunks=4,NearClumps=NearChunks*G::MaxClumpsPerChunk;
struct Split{H::Budget Near,Far;unsigned FarChunks=0;};
inline Split Allocate(H::Budget Residual,bool NearGapEnabled){
 if(!NearGapEnabled)return {{},Residual,G::MaxChunks};
 if(Residual.Roots>H::ExistingRootBudget||Residual.Triangles>H::ExistingTallBudget)return {};
 const unsigned N=std::min({Residual.Roots,NearClumps,Residual.Triangles/G::Forms[0].Triangles});
 return {{N,N*G::Forms[0].Triangles},{Residual.Roots-N,Residual.Triangles-N*G::Forms[0].Triangles},G::MaxChunks-NearChunks};
}
// World footprint of an actual retained or pending sward cell, already
// measured from its source and authoritative pose. A bounding disc is
// intentionally conservative; unknown source/pose must HOLD, not zero.
struct Reservation{std::uint64_t Id=0;double X=0.,Y=0.,Radius=0.;bool ExactSourceEnvelope=false;};
inline bool Valid(const std::vector<Reservation>& Reservations){
 std::set<std::uint64_t> Ids;
 for(const auto& R:Reservations)if(!R.Id||!Ids.insert(R.Id).second||!R.ExactSourceEnvelope||
    !std::isfinite(R.X+R.Y+R.Radius)||R.Radius<=0.||R.Radius>4.)return false;
 return true;
}
inline bool Vacant(double X,double Y,const std::vector<Reservation>& Reservations){
 // Native support rectangle's half-diagonal plus actual 4mm separation.
 const double Foot=.5*std::hypot(G::Forms[0].Width,G::Forms[0].Depth)+.004;
 for(const auto& R:Reservations)if(std::hypot(X-R.X,Y-R.Y)<R.Radius+Foot)return false;
 return true;
}
inline double SourceProjectionUpper(const G::PatchPlan& P){return P.Used.MaskedSourceProjectionSumM2;}
// Nominal interior lattice fraction, not a finite-disk packing bound.
inline double NominalGridFraction(double Pitch,double PerClump){
 if(!std::isfinite(Pitch+PerClump)||Pitch<=0.||PerClump<=0.)return 0.;
 return std::min(1.,PerClump/(Pitch*Pitch));
}
// Only a complete actual near/halo snapshot may authorize a supplemental
// patch. Existing source evaluator still performs all true heel checks,
// full canonical conflict, mapped grass, light, dry and rock rejection.
template<class Sampler,class Clear>
G::PatchPlan Build(const H::Chunk& Chunk,std::uint64_t Seed,H::Budget Limit,const G::QualifiedSource& Source,
 const Sampler& Sample,const Clear& ClearRoot,const A::CrownMetrics& Crown,const A::TilePlan& Canonical,
 const std::vector<A::Placement>& Crowns,const std::vector<A::Placement>& Midstory,
 const std::vector<Reservation>& ActualAndPendingSward,bool CompletePhysicalRootStock){
 G::PatchPlan None;None.Cell=Chunk;
 if(!CompletePhysicalRootStock||!Valid(ActualAndPendingSward)||Source.Variant!=0||!G::Valid(Source))return None;
 const auto GapSample=[&](double X,double Y){auto Site=Sample(X,Y);if(!Vacant(X,Y,ActualAndPendingSward))Site.Valid=false;return Site;};
 return G::Build(Chunk,Seed,Limit,{Source,{}},GapSample,ClearRoot,Crown,Canonical,Crowns,Midstory);
}
// Same world IDs as the far planner. The caller must use single residency
// ownership and never queue a chunk in both stock classes simultaneously.
// Root and source-alpha sum are not a visual union or a carpet assertion.
}
