#pragma once
#include <cmath>
namespace WildwoodStudio::YoshinoBC {
struct Physical {
 double RadiusM=0.,HalfM=0.,EmbedM=0.,SeatM=0.,OffsetX=0.,OffsetY=0.;
 bool Valid() const {
  return std::isfinite(RadiusM+HalfM+EmbedM+SeatM+OffsetX+OffsetY)&&RadiusM>=.04&&RadiusM<=.48&&HalfM>=RadiusM&&HalfM<=.45&&EmbedM>=.04&&EmbedM<=.20&&SeatM>=.35&&SeatM<=1.50&&std::hypot(OffsetX,OffsetY)+RadiusM<=SeatM;
 }
 bool operator==(const Physical&)const=default;
};
inline constexpr unsigned B=1u,C=2u;
inline bool Variant(unsigned V){return V==B||V==C;}
inline constexpr Physical MeasuredB{.08,.12,.04,.35,0.,0.};
inline constexpr Physical MeasuredC{.04,.06,.04,.35,-.0035853985105705356,-.007351758224568366};
inline bool Exact(unsigned V,const Physical& P){return P.Valid()&&(V==B?P==MeasuredB:V==C&&P==MeasuredC);}
inline bool Rotated(const Physical& P,double Yaw,double& X,double& Y){
 if(!P.Valid()||!std::isfinite(Yaw))return false;
 X=P.OffsetX*std::cos(Yaw)-P.OffsetY*std::sin(Yaw);Y=P.OffsetX*std::sin(Yaw)+P.OffsetY*std::cos(Yaw);return std::isfinite(X+Y);
}
}
