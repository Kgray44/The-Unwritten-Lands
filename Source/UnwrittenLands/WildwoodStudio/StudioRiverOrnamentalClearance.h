#pragma once
#include "ForestArt.h"
namespace WildwoodStudio::RiverSuccession {
// Only soft, low, independently rooted decorative foliage can coexist with an
// open, nonphysical gravel veneer. This is not a change to any original root.
inline bool ShoreOrnamentalPlan(const ForestArt::Placement& P){
 using namespace ForestArt;
 const bool RoleOK=P.Kind==Role::Grass||P.Kind==Role::Flower||P.Kind==Role::GroundTuft||P.Kind==Role::GroundCelandine||P.Kind==Role::Fern;
 return P.Id&&RoleOK&&P.Interaction==Contact::Rooted&&std::isfinite(P.Scale+P.HeelRadiusM+P.HalfLengthM+P.HalfWidthM)&&P.Scale>0.&&P.HeelRadiusM>0.&&P.HeelRadiusM<=.25&&P.HalfLengthM==0.&&P.HalfWidthM==0.;
}
// The actually visible plant remains at least 75% above the maximum gravel
// crest; source dimensions and physical seating must be native readbacks.
inline double ShoreOrnamentalCrestLimitM(double WidthM,double DepthM,double HeightAboveGroundM,bool RootSupported,bool Nonphysical){
 if(!RootSupported||!Nonphysical||!std::isfinite(WidthM+DepthM+HeightAboveGroundM)||WidthM<=0.||DepthM<=0.||WidthM>.95||DepthM>.95||HeightAboveGroundM<.12||HeightAboveGroundM>.65)return 0.;
 return std::min(.05,.25*HeightAboveGroundM);
}
inline bool ShoreOrnamentalCrestFits(double LimitM,double CrestM){
 return std::isfinite(LimitM+CrestM)&&LimitM>0.&&CrestM>=0.&&CrestM<=LimitM;
}
}
