#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <map>
namespace A=WildwoodStudio::ForestArt;
namespace Y=WildwoodStudio::YoshinoBC;
int main(){
 assert(Y::Exact(Y::B,Y::MeasuredB)&&Y::Exact(Y::C,Y::MeasuredC)&&!Y::Exact(3u,Y::MeasuredC));
 assert(Y::InteriorCohort(Y::B,.10,.45,1.,1.)&&Y::InteriorCohort(Y::C,.218,.61,1.,1.));
 assert(!Y::InteriorCohort(Y::B,.10,.68,1.,1.)&&!Y::InteriorCohort(Y::B,0.,.45,1.,1.)&&!Y::InteriorCohort(Y::C,.10,.50,.60,1.)&&!Y::InteriorCohort(Y::C,.10,.50,1.,.50));
 assert(!Y::LineageHabitat(Y::C,.10,.50,.20,.20));
 auto Bad=Y::MeasuredC;Bad.RadiusM=.03;assert(!Y::Exact(Y::C,Bad));double X=0.,Z=0.;
 assert(Y::Rotated(Y::MeasuredC,A::Pi*.5,X,Z)&&std::abs(X+Y::MeasuredC.OffsetY)<1.e-12&&std::abs(Z-Y::MeasuredC.OffsetX)<1.e-12);
 A::CrownMetrics Base{{8.,6.,4.},{5.,3.,2.}};Base.SpatialLayers=true;Base.Yoshino=true;Base.YoshinoProxyRadiusM=.15;Base.YoshinoProxyHalfHeightM=.40;Base.YoshinoProxyEmbedM=.08;
 Base.Scans[unsigned(A::Role::Yoshino)][0]={13.68,13.85,8.46};Base.Scans[unsigned(A::Role::Yoshino)][1]={9.69494018,9.00286988,7.31862915};Base.Scans[unsigned(A::Role::Yoshino)][2]={3.93316498,4.19836120,3.82792664};
 Base.Scans[unsigned(A::Role::AspenYoung)][0]={2.,2.,3.};Base.Scans[unsigned(A::Role::SpruceYoung)][0]={2.,2.,3.};
 auto Trial=Base;Trial.YoshinoBC=true;
 auto Sample=[](double,double){A::Site H;H.Valid=true;H.HeightM=10.;H.NormalZ=1.;H.Slope=.02;H.Moisture=.65;H.Exposure=.52;H.CanopyPotential=.64;H.FernPotential=.65;H.RockPotential=.12;H.DrainageDistanceM=9.;
 H.Biome.Active=true;H.Biome.Conifer=.08;H.Biome.Pioneer=.45;H.Biome.Hardwood=.55;H.Biome.YoshinoShare=.50;H.Biome.Density=.75;H.Biome.Closure=.65;H.Biome.Age=.50;H.Biome.SignatureCore=.15;H.Biome.SignatureDistrictInterior=.10;return H;};
 unsigned B=0,C=0,AStock=0;
 for(int TY=-4;TY<=4;++TY)for(int TX=-4;TX<=4;++TX){
  const auto Before=A::PlanTile(92461,TX,TY,Sample,A::NoExtraClearance{},&Base,false,true,true,true);
  const auto After=A::PlanTile(92461,TX,TY,Sample,A::NoExtraClearance{},&Trial,false,true,true,true);
  assert(After.Items==A::PlanTile(92461,TX,TY,Sample,A::NoExtraClearance{},&Trial,false,true,true,true).Items);
  std::map<std::uint64_t,A::Placement> Old;for(const auto& P:Before.Items)if(A::FarLayer(P))assert(Old.emplace(P.Id,P).second);
  unsigned Count=0;for(const auto& P:After.Items)if(A::FarLayer(P)){++Count;assert(Old.contains(P.Id));const auto& O=Old.at(P.Id);assert(P.X==O.X&&P.Y==O.Y&&P.Yaw==O.Yaw&&P.Group==O.Group);
   if(P.Kind!=A::Role::Yoshino||!Y::Variant(P.Variant)){assert(P==O);if(P.Kind==A::Role::Yoshino)++AStock;continue;}
   assert(P.Scale==1.&&P.Interaction==A::Contact::Trunk&&P.OriginalVisualRole==O.Kind&&P.OriginalVisualVariant==O.Variant&&P.OriginalVisualScale==O.Scale&&P.Z+P.EmbedM==O.Z+O.EmbedM);
   const Y::Physical F{P.YoshinoProxyRadiusM,P.YoshinoProxyHalfHeightM,P.EmbedM,.35,P.YoshinoBCOffsetX,P.YoshinoBCOffsetY};assert(Y::Exact(P.Variant,F));
   if(P.Variant==Y::B){assert(O.Kind==A::Role::Yoshino&&O.Variant==0&&P.Group==A::Assembly::Canopy);++B;}else{assert(O.Kind==A::Role::AspenYoung&&P.Group==A::Assembly::Midstory);++C;}
  }assert(Count==Old.size());
 }
 assert(B>0&&C>0&&AStock>B);
 const auto Steep=[&](double x,double y){auto H=Sample(x,y);H.Slope=.20;H.NormalZ=.98;return H;};
 for(int TY=-2;TY<=2;++TY)for(int TX=-2;TX<=2;++TX)
  for(const auto& P:A::PlanTile(92461,TX,TY,Steep,A::NoExtraClearance{},&Trial,false,true,true,true).Items)assert(P.Kind!=A::Role::Yoshino||!Y::Variant(P.Variant));
}
