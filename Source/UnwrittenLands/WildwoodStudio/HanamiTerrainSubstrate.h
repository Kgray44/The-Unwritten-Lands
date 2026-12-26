#pragma once
#include <algorithm>
#include <cmath>
// Soil/surface PBR roles, never discrete plant/capsule/root admission.
namespace WildwoodStudio::HanamiTerrainSubstrate {
struct Site{bool Dry=false,Mapped=false;double Moisture=0.,Rock=0.,NormalZ=1.,Slope=0.,DrainageM=0.,Canopy=0.,Grass=0.,Litter=0.;};
struct Roles{bool Valid=false;double Meadow=0.,Woodland=0.;};
inline double Smooth(double a,double b,double x){const double t=std::clamp((x-a)/(b-a),0.,1.);return t*t*(3.-2.*t);}
inline Roles Evaluate(const Site& x){
 if(!x.Dry)return {true,0.,0.};
 for(double v:{x.Moisture,x.Rock,x.NormalZ,x.Canopy,x.Grass,x.Litter})if(!std::isfinite(v)||v<0.||v>1.)return {};
 if(!std::isfinite(x.Slope)||!std::isfinite(x.DrainageM)||x.Slope<0.||x.DrainageM<0.)return {};
 if(!x.Dry)return {true,0.,0.};
 // Soil retaining moderate grades can support continuous surface vegetation
 // even where an individual root/capsule/mesh cannot seat. Hard bare rock and
 // cliff remain protected. No claim of real roots or measured live coverage.
 const double Soil=(1.-Smooth(.48,.90,x.Rock))*Smooth(.62,.85,x.NormalZ)*(1.-Smooth(.65,1.18,x.Slope));
 const double WaterEdge=.28+.72*Smooth(.25,2.4,x.DrainageM);
 const double Humid=Smooth(.09,.36,x.Moisture);
 const double Open=1.-Smooth(.25,.72,x.Canopy),Wood=Smooth(.20,.68,x.Canopy);
 // Map grass is a model prior, not coverage; only physically eligible mapped
 // or physically dry open soil can use the surface role. Existing source
 // Grass001 supplies true base/normal/roughness; exposed rock remains exact.
 const double Meadow=Soil*WaterEdge*Humid*Open*std::max(x.Mapped?Smooth(.12,.52,x.Grass):0.,.82*Open);
 const double Woodland=Soil*WaterEdge*Wood*(.52+.48*Humid)*std::max(x.Mapped?Smooth(.12,.55,x.Litter):0.,.78*Wood);
 return {true,std::clamp(Meadow,0.,1.),std::clamp(Woodland,0.,1.)};
}
}
