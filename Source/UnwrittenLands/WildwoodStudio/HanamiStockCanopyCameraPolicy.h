#pragma once
#include <algorithm>
#include <cmath>
#include <array>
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
// Future shoulder candidate, only after a complete source-observed lower
// wood obstruction rejected the original elevated arm. Never reduce .8m.
inline constexpr std::array<double,4> ShoulderOffsetsCm={25.,-25.,45.,-45.};
inline constexpr double ShoulderReleaseSeconds=.24,ShoulderSpeedCmPerSecond=220.;
inline bool ShoulderRequested(double PitchDegrees,bool Complete,bool Hit,bool StartsInside,bool Eligible,bool BodyRejected){
 return std::isfinite(PitchDegrees)&&PitchDegrees<=-35.&&Complete&&Hit&&!StartsInside&&Eligible&&BodyRejected;
}
inline unsigned ShoulderNext(unsigned Previous,unsigned Attempt){
 // Stable previous side, then same-side larger shoulder; other side only
 // when the prior direction no longer offers a physically valid ray.
 constexpr std::array<std::array<unsigned,4>,4> Order={{{0,2,1,3},{1,3,0,2},{2,0,3,1},{3,1,2,0}}};
 return Order[Previous%4][Attempt%4];
}
inline double ShoulderStep(double Dt){return std::clamp(Dt,0.,.05)*ShoulderSpeedCmPerSecond;}
}
