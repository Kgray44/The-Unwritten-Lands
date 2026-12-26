#pragma once
#include "HanamiTravelGrassStock.h"
// Source union allocation policy for a genuinely eligible medium meadow bed.
// No new source meshes, no scaling, no synthetic alpha, no owner activation.
namespace WildwoodStudio::HanamiMediumGrassAssembly {
namespace A=ForestArt;namespace B=HanamiBroadField;
inline constexpr double CoverageCellM=.02,MinRootSpacingM=.18,HeelMarginM=.004;
inline constexpr unsigned CandidateLimit=512;
struct Pixel{int X=0,Y=0;bool operator<(const Pixel& R)const{return std::tie(X,Y)<std::tie(R.X,R.Y);} };
using Mask=std::set<Pixel>;
struct Heel{double X=0.,Y=0.,Z=0.,Radius=HeelMarginM;};
struct Centre{double X=0.,Y=0.;};
struct Form{
 unsigned Index=0,Triangles=0,RootGroups=0;
 double Width=0.,Depth=0.,Height=0.,MeasuredSourceAreaM2=0.;
 bool OriginalMaterial=false,ExactNativeSource=false,ActualWindProof=false,ActualAlphaOrOpaqueGeometry=false;
};
inline bool Valid(const Form& F){
 return F.Triangles>0&&F.RootGroups>0&&F.OriginalMaterial&&F.ExactNativeSource&&F.ActualWindProof&&F.ActualAlphaOrOpaqueGeometry&&
 std::isfinite(F.Width+F.Depth+F.Height+F.MeasuredSourceAreaM2)&&F.Width>0.&&F.Depth>0.&&F.Height>0.&&F.Width<=1.&&F.Depth<=1.&&F.Height<=1.&&F.MeasuredSourceAreaM2>0.&&F.MeasuredSourceAreaM2<=F.Width*F.Depth+.001;
}
// A source-projected mask is a world-space raster of actual opaque/alpha
// source triangle samples AFTER actual native-scale pose, not a filled
// bounding box. Exact triangle/UV/alpha source and actual root ray proof
// are caller-owned qualification gates. No claim of optical pixel coverage.
struct Candidate{
 std::uint64_t Id=0,PatchId=0;
 unsigned FormIndex=0;double X=0.,Y=0.,Z=0.,Yaw=0.,Scale=1.,Opportunity=0.;
 bool ActualDrySite=false,ExactRootSeat=false,CompleteClearanceHalo=false,ActualMaskFromSource=false;
 std::vector<Heel> Roots;Mask WorldMask;double ActualPoseMaskAreaM2=0.;
};
struct Occupied{
 std::set<std::uint64_t> Ids;std::vector<Heel> Roots;std::vector<Centre> Centres;
 Mask ExactSourceMask,ConservativeUnknownEnvelope;
 bool CompleteCanonicalAndSupplement=false;
};
struct Stock{unsigned Roots=0,Clumps=0,Triangles=0;double SourceUnionM2=0.;};
struct Plan{std::vector<Candidate> Clumps;Stock Added;Mask AddedSourceMask;unsigned RejectedSource=0,RejectedOverlap=0,RejectedStock=0,RejectedHabitat=0;};
inline bool RootClear(const Candidate& P,const std::vector<Heel>& Taken,const std::vector<Centre>& Centres){
 for(const auto& C:Centres)if(std::hypot(P.X-C.X,P.Y-C.Y)<MinRootSpacingM)return false;
 for(const auto& H:P.Roots){if(!std::isfinite(H.X+H.Y+H.Z+H.Radius)||H.Radius<HeelMarginM||H.Radius>.05)return false;for(const auto& Q:Taken)if(std::hypot(H.X-Q.X,H.Y-Q.Y)<H.Radius+Q.Radius+HeelMarginM)return false;}
 return true;
}
inline Mask Marginal(const Candidate& P,const Mask& Eligible,const Mask& OccupiedExact,const Mask& Unknown,const Mask& Added){
 Mask Out;for(const auto& Q:P.WorldMask)if(Eligible.count(Q)&&!OccupiedExact.count(Q)&&!Unknown.count(Q)&&!Added.count(Q))Out.insert(Q);return Out;
}
// Stable source ID is independent of camera, and bounded world patch/cell
// ordering is coherent (not a rectangular turf tile). Existing committed
// canonical and atlas roots remain authoritative; unknowns are conservative
// excluded not counted as filled. Budget is explicit residual of the
// existing native broad near-triangle and root stock (not another allowance).
inline Plan Assemble(const std::vector<Form>& Forms,std::vector<Candidate> Rows,const Occupied& Base,
 const Mask& FullyEligibleWorldCells,unsigned ResidualClumps,unsigned ResidualSourceTriangles,unsigned ResidualPhysicalRootGroups){
 Plan Out;
 if(!Base.CompleteCanonicalAndSupplement||!ResidualClumps||ResidualClumps>B::RootCap||
    !ResidualSourceTriangles||ResidualSourceTriangles>B::NearTriangleCap||!ResidualPhysicalRootGroups||FullyEligibleWorldCells.empty()||Rows.size()>CandidateLimit)return Out;
 std::map<unsigned,Form> Known;for(const auto& F:Forms)if(Valid(F)&&!Known.emplace(F.Index,F).second)return {};
 std::set<std::uint64_t> Seen=Base.Ids;for(const auto& P:Rows)if(!P.Id||!Seen.insert(P.Id).second)return {};
 std::vector<Heel> Taken=Base.Roots;std::vector<Centre> TakenCentres=Base.Centres;std::map<std::uint64_t,unsigned> PatchCount;
 // Stable greedy marginal union per real triangle, with modest coherent
 // neighbor preference only after first physically eligible assembly.
 while(!Rows.empty()){
  std::size_t Best=Rows.size();double BestScore=-1.;Mask BestMask;
  for(std::size_t I=0;I<Rows.size();++I){const auto& P=Rows[I];const auto It=Known.find(P.FormIndex);
   if(It==Known.end()||P.Scale!=1.||!P.ActualMaskFromSource||P.Roots.size()!=It->second.RootGroups||P.WorldMask.empty()||!P.PatchId)continue;
   const auto& F=It->second;if(Out.Added.Clumps>=ResidualClumps||F.Triangles>ResidualSourceTriangles-Out.Added.Triangles||F.RootGroups>ResidualPhysicalRootGroups-Out.Added.Roots)continue;
   if(!P.ActualDrySite||!P.ExactRootSeat||!P.CompleteClearanceHalo||!std::isfinite(P.X+P.Y+P.Z+P.Yaw+P.Opportunity)||P.Opportunity<=0.||!RootClear(P,Taken,TakenCentres))continue;
   // Source mask is authenticated by source and actual pose, and cannot
   // exceed source-measured area by arbitrary fabricated filled squares.
   if(!std::isfinite(P.ActualPoseMaskAreaM2)||std::abs(double(P.WorldMask.size())*CoverageCellM*CoverageCellM-P.ActualPoseMaskAreaM2)>1.e-8)continue;
   const auto M=Marginal(P,FullyEligibleWorldCells,Base.ExactSourceMask,Base.ConservativeUnknownEnvelope,Out.AddedSourceMask);
   if(M.empty())continue;
   // Count only marginal WORLD source coverage, never total root count.
   if(!PatchCount.count(P.PatchId)&&PatchCount.size()>=B::PatchCap)continue;
   const double C=PatchCount.count(P.PatchId)?1.08:1.;
   const double Score=C*P.Opportunity*double(M.size())/F.Triangles;
   if(Score>BestScore||(Score==BestScore&&Best<Rows.size()&&P.Id<Rows[Best].Id)){Best=I;BestScore=Score;BestMask=M;}
  }
  if(Best==Rows.size())break;
  auto Pick=std::move(Rows[Best]);Rows.erase(Rows.begin()+Best);
  const auto& F=Known.at(Pick.FormIndex);
  Out.AddedSourceMask.insert(BestMask.begin(),BestMask.end());Taken.insert(Taken.end(),Pick.Roots.begin(),Pick.Roots.end());TakenCentres.push_back({Pick.X,Pick.Y});
  ++PatchCount[Pick.PatchId];++Out.Added.Clumps;Out.Added.Roots+=F.RootGroups;Out.Added.Triangles+=F.Triangles;Out.Clumps.push_back(std::move(Pick));
 }
 Out.Added.SourceUnionM2=double(Out.AddedSourceMask.size())*CoverageCellM*CoverageCellM;
 for(const auto& P:Rows){const auto It=Known.find(P.FormIndex);if(It==Known.end()||P.Scale!=1.||!P.ActualMaskFromSource||P.Roots.size()!=It->second.RootGroups||P.WorldMask.empty()||!P.PatchId){++Out.RejectedSource;continue;}
  const auto& F=It->second;if(Out.Added.Clumps>=ResidualClumps||F.Triangles>ResidualSourceTriangles-Out.Added.Triangles||F.RootGroups>ResidualPhysicalRootGroups-Out.Added.Roots){++Out.RejectedStock;continue;}
  if(!P.ActualDrySite||!P.ExactRootSeat||!P.CompleteClearanceHalo||!std::isfinite(P.Opportunity)||P.Opportunity<=0.){++Out.RejectedHabitat;continue;}
  ++Out.RejectedOverlap;
 }
 return Out;
}
}
