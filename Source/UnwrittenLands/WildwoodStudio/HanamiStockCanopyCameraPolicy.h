#pragma once
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::HanamiStockCamera {
// Conservative close-follow presentation for an actual registered crown
// envelope. Not a triangle/leaf collision claim, or a change to tree stock.
struct Compression{bool Valid=false;double Fraction=1.;};
inline Compression ElevatedCrownCompression(double GroundM,double PivotM,double DesiredM,double RayM,bool InsideActualEnvelope){
 if(!InsideActualEnvelope||!std::isfinite(GroundM+PivotM+DesiredM+RayM)||RayM<=0.||RayM>12.)return {};
 const double Cap=GroundM+1.65; // near-eye follow, not raised camera
 if(DesiredM<=GroundM+2.10||PivotM>=Cap||DesiredM<=PivotM)return {};
 const double T=std::clamp((Cap-PivotM)/(DesiredM-PivotM),0.,1.);
 if(T*RayM<.80||T>=1.)return {}; // never force camera into body
 return {true,T};
}
}
