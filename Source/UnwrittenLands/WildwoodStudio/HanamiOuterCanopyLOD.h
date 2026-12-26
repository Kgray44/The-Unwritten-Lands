#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::HanamiOuterCanopyLOD {
// Native-source geometry screening only. The fallback mesh is NOT presumed to
// contain Nanite assembly branches, genuine moving shadows, or actual foliage.
struct LOD{unsigned Index=0,Triangles=0,Vertices=0,SourceSlots=0,CoveredSlots=0;
 std::array<double,3> SourceSpan{},FallbackSpan{};
 bool CPUPositions=false,ExactSections=false;};
inline bool GeometryCandidate(const LOD& L){
 if(!L.Triangles||!L.Vertices||!L.SourceSlots||L.CoveredSlots!=L.SourceSlots||!L.CPUPositions||!L.ExactSections)return false;
 for(unsigned I=0;I<3;++I){const auto A=L.SourceSpan[I],B=L.FallbackSpan[I];
   if(!std::isfinite(A+B)||A<=0.||B<A*(I==2?.95:.90)||B>A*1.10)return false;}
 return true;
}
// Same source fallback may only replace a real OUTER canopy representation
// after independent fixed-pose, material, wind and actual HWRT evidence.
struct Proof{bool SameAsset=false,SameCanonicalIDs=false,SameTransforms=false,SameProvider=false,
 ActualClassicProxy=false,ActualLOD=false,FoliageSilhouette=false,PhysicalScale=false,
 RealBranchMotion=false,RayVisibility=false,RayShadow=false,ActualGPUCost=false;};
inline bool Qualified(const LOD& L,const Proof& P){
 return GeometryCandidate(L)&&P.SameAsset&&P.SameCanonicalIDs&&P.SameTransforms&&P.SameProvider&&
 P.ActualClassicProxy&&P.ActualLOD&&P.FoliageSilhouette&&P.PhysicalScale&&P.RealBranchMotion&&P.RayVisibility&&P.RayShadow&&P.ActualGPUCost;
}
}
