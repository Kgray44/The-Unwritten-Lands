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
// V7 reserves existing Yoshino signature roots by district intent/core,
// independent of absolute local admitted lineage mass. A mixed-age source
// variation may reuse an already admitted root, never add new canopy stock.
// Keep the existing age, light and lottery gate; these are ecological
// selection criteria, not biological ages measured from asset geometry.
inline bool InteriorCohort(unsigned V,double Share,double Age,double District,double Core){
 return std::isfinite(Share+Age+District+Core)&&Share>0.&&Share<=1.&&District>=.67&&District<=1.&&Core>=.60&&Core<=1.&&
        (V==B?(Age>=.20&&Age<=.60):V==C&&Age>=0.&&Age<=.72);
}
inline bool LineageHabitat(unsigned V,double Share,double Age,double District,double Core){
 return Share>=.30||InteriorCohort(V,Share,Age,District,Core);
}
inline bool Variant(unsigned V){return V==B||V==C;}
inline constexpr Physical MeasuredB{.08,.12,.04,.35,0.,0.};
inline constexpr Physical MeasuredC{.04,.06,.04,.35,-.0035853985105705356,-.007351758224568366};
inline bool Exact(unsigned V,const Physical& P){return P.Valid()&&(V==B?P==MeasuredB:V==C&&P==MeasuredC);}
inline bool Rotated(const Physical& P,double Yaw,double& X,double& Y){
 if(!P.Valid()||!std::isfinite(Yaw))return false;
 X=P.OffsetX*std::cos(Yaw)-P.OffsetY*std::sin(Yaw);Y=P.OffsetX*std::sin(Yaw)+P.OffsetY*std::cos(Yaw);return std::isfinite(X+Y);
}
}
