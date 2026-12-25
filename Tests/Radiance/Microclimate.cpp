#include "../../Source/UnwrittenLands/Radiance/Microclimate.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Radiance::Microclimate;
int main()
{
 const auto valley=[](double x,double y){return Ground{true,std::abs(x)<=1.1,.12*std::hypot(x,y),1.,std::abs(x)<=1.1?1.:0.,.90,.80};};
 const auto ridge=[](double x,double y){return Ground{true,false,30.-.12*std::hypot(x,y),0.,0.,.65,.25};};
 const auto dry=[](double,double){return Ground{true,false,4.,0.,0.,.18,.6};};
 const auto missing=[](double,double){return Ground{};};
 const auto S=Candidate(0,0,valley);assert(S.Id&&S.WaterObserved&&S.WetAnchor&&S.WaterDistanceM==0.&&S.ConcavityM>.8);
 assert(!Candidate(0,0,ridge).Id&&!Candidate(0,0,dry).Id&&!Candidate(0,0,missing).Id);
 Weather Dawn;Dawn.Valid=true;Dawn.TemperatureKnown=Dawn.HumidityKnown=Dawn.CanopyKnown=true;Dawn.TemperatureC=9.;Dawn.RelativeHumidity=.99;Dawn.CanopyShelter=.8;Dawn.Wetness=.8;Dawn.SunElevationDeg=3.;Dawn.SolarHeating=.03;Dawn.WindX=.2;
 const auto T=Evaluate(S,Dawn);assert(T.Valid&&T.ObservedHumidity&&T.ObservedTemperature&&T.ObservedCanopy&&T.Strength>.4&&T.DriftX==0.);
 auto Noon=Dawn;Noon.SunElevationDeg=60.;Noon.SolarHeating=.9;Noon.TemperatureC=21.;Noon.RelativeHumidity=.55;
 assert(Evaluate(S,Noon).Strength<T.Strength*.15);
 auto Blow=Dawn;Blow.WindX=6.;const auto Gust=Evaluate(S,Blow);assert(Gust.Strength<T.Strength*.3&&Gust.DriftX>1.5&&std::abs(Gust.DriftY)<.001);
 Blow.WindX=-6.;assert(Evaluate(S,Blow).DriftX< -1.5);
 auto Rain=Dawn;Rain.Rain=.95;assert(Evaluate(S,Rain).Strength<T.Strength);
 auto Clearing=Dawn;Clearing.Rain=0.;Clearing.Wetness=.95;auto DryGround=Clearing;DryGround.Wetness=0.;
 assert(Evaluate(S,Clearing).Strength>Evaluate(S,DryGround).Strength);
 auto Proxy=Dawn;Proxy.HumidityKnown=false;Proxy.TemperatureKnown=false;Proxy.CanopyKnown=false;
 const auto U=Evaluate(S,Proxy);assert(U.Valid&&!U.ObservedHumidity&&!U.ObservedTemperature&&!U.ObservedCanopy&&U.Strength<=.46);
 auto Cascade=Proxy;Cascade.WaterfallKnown=true;Cascade.WaterfallDistanceM=2.;const auto Waterfall=Evaluate(S,Cascade);assert(Waterfall.ObservedWaterfall&&Waterfall.Strength>=U.Strength);
 auto Bad=Proxy;Bad.WindX=std::numeric_limits<double>::quiet_NaN();assert(!Evaluate(S,Bad).Valid);
 State A,B;assert(A.Advance(T,0.)&&B.Advance(T,0.));assert(A.Advance(T,5.));for(int i=1;i<=10;++i)assert(B.Advance(T,.5*i));assert(std::abs(A.Strength-B.Strength)<1.e-12);
 const auto Before=A.Strength;assert(A.Advance(Evaluate(S,Noon),6.)&&A.Strength<Before&&A.Strength>Evaluate(S,Noon).Strength);
 assert(!A.Advance(T,5.));const auto O=Controls(S,A);assert(O.Height<=.070&&O.Radial<=.012&&O.Falloff>=3.8&&O.Offset==-.95);
 // Real existing seed terrain source, not invented sample geography or
 // native visual qualification. Same fixed canonical grid produces stable
 // order independent of traversal; no camera participates.
 for(std::uint32_t Version:{WildwoodStudio::TerrainVersion,WildwoodStudio::RosewaterTerrainVersion}){
   WildwoodStudio::TerrainRecipe R;R.HalfExtentM=256.;R.CellM=4.;R.Version=Version;
   if(Version==WildwoodStudio::RosewaterTerrainVersion)R.Seed=0x48414e414d493031ull;
   WildwoodStudio::TerrainField Field;assert(Field.Build(R));
   const auto Sample=[&](double x,double y){const auto Q=Field.Sample(x,y);return Ground{Q.Valid,Q.Wet,Q.HeightM,Q.WaterSurfaceM,Q.WaterDepthM,Q.Moisture,Q.CanopyPotential};};
   std::vector<Site> C;for(int y=-10;y<=10;++y)for(int x=-10;x<=10;++x){auto V=Candidate(x,y,Sample);if(V.Id)C.push_back(V);}
   const auto Sites=Select(C);std::reverse(C.begin(),C.end());const auto Again=Select(C);
   assert(!Sites.empty()&&Sites.size()<=MaxVolumes&&Sites.size()==Again.size());
   for(std::size_t i=0;i<Sites.size();++i){assert(Sites[i].Id==Again[i].Id);assert(Sites[i].WaterObserved||Sites[i].ConcavityM>0.);
     for(std::size_t k=0;k<i;++k)assert(std::hypot(Sites[i].X-Sites[k].X,Sites[i].Y-Sites[k].Y)>=Sites[i].RadiusM+Sites[k].RadiusM+2.*MaxDriftM+1.);}
   std::cout<<"actual terrain source version "<<Version<<" fixed selected sites "<<Sites.size()<<" candidate count "<<C.size()<<std::endl;
 }
 std::cout<<"shared owner dawn/noon, wetness/rain, wind reversal, missing facts and stable world anchored response pass"<<std::endl;
}
