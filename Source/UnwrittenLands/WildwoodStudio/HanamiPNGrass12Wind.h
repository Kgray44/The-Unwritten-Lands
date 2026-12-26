#pragma once
#include <cmath>
namespace WildwoodStudio::HanamiPNGrass12Wind {
inline constexpr double Tau=6.283185307179586476925286766559;
// The actual PN graph must establish the native parameter angle period,
// zero-axis and orientation. Source inspection does not claim these values.
// Native strength is a visual response gain, not fluid force or m/s.
struct Law{
 bool ExactGraph=false,ExactSource=false,ReviewedQualification=false;
 double NativePeriod=0.,ZeroTurns=0.,DirectionSign=0.;
 double NativeStrengthPerMps=0.,QualifiedMaxMps=0.;
};
inline bool Valid(const Law& L){
 return L.ExactGraph&&L.ExactSource&&L.ReviewedQualification&&
   std::isfinite(L.NativePeriod+L.ZeroTurns+L.DirectionSign+L.NativeStrengthPerMps+L.QualifiedMaxMps)&&
   L.NativePeriod>0.&&(L.DirectionSign==1.||L.DirectionSign==-1.)&&L.NativeStrengthPerMps>0.&&L.QualifiedMaxMps>0.;
}
struct Setting{double Direction=0.,Strength=0.;bool Valid=false;};
inline Setting Map(const Law& L,double EastMps,double NorthMps,double LastDirection){
 if(!Valid(L)||!std::isfinite(EastMps+NorthMps+LastDirection))return {};
 const double Speed=std::hypot(EastMps,NorthMps);
 // Do not extrapolate an unmeasured response into storms. A later native
 // qualification must expand the supported range or explicitly hold it.
 if(!std::isfinite(Speed)||Speed>L.QualifiedMaxMps)return {};
 if(Speed==0.)return {LastDirection,0.,true};
 const double Turns=L.ZeroTurns+L.DirectionSign*std::atan2(NorthMps,EastMps)/Tau;
 return {(Turns-std::floor(Turns))*L.NativePeriod,Speed*L.NativeStrengthPerMps,true};
}
struct MotionEvidence{
 bool ActualNativeGPU=false,AllFourLODsSameHeel=false,TrueOwnerReadback=false;
 bool CalmZero=false,CardinalEast=false,CardinalNorth=false,CalmReturn=false;
 unsigned DistinctMovingRootGroups=0,StableActualHeelEndpoints=0,ActualLODProbes=0;
 double MaxRootDisplacementCm=0.,MinIndependentTipDisplacementCm=0.;
};
inline bool AdmitProduction(const MotionEvidence& M){
 return M.ActualNativeGPU&&M.AllFourLODsSameHeel&&M.TrueOwnerReadback&&M.CalmZero&&M.CardinalEast&&M.CardinalNorth&&M.CalmReturn&&M.DistinctMovingRootGroups>=2&&M.StableActualHeelEndpoints==12&&M.ActualLODProbes==4&&
   std::isfinite(M.MaxRootDisplacementCm+M.MinIndependentTipDisplacementCm)&&
   M.MaxRootDisplacementCm>=0.&&M.MaxRootDisplacementCm<=.2&&M.MinIndependentTipDisplacementCm>.2&&M.MinIndependentTipDisplacementCm>M.MaxRootDisplacementCm;
}
}
