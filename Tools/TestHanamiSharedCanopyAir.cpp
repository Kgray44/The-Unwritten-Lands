#include "../Source/UnwrittenLands/WildwoodStudio/HanamiSharedCanopyAir.h"
#include "../Source/UnwrittenLands/Atmosphere/LivingField.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::SharedCanopyAir;
int main(){
 Crown C{1,0,0,8,6,7,1,0,.70};assert(Valid(C)&&RootReach(C,0,0)&&!RootReach(C,100,0));
 Accum A;auto Unknown=A.Finish(false,1,1),Open=A.Finish(true,1,1);assert(!Unknown.Known&&Open.Known&&Open.Shade==0&&Open.HeightM==1&&Open.Crowns==0);
 A.Add(C,0,0);auto Shade=A.Finish(true,1,1);assert(Shade.Known&&Shade.Crowns==1&&std::abs(Shade.Shade-.70)<1e-8&&Shade.HeightM==7);
 A.Add(Crown{2,0,0,8,6,14,1,0,.48},0,0);auto Closed=A.Finish(true,1,1);assert(Closed.Shade>Shade.Shade&&Closed.HeightM>7&&Closed.HeightM<14&&Closed.Crowns==2);
 Accum Edge;Edge.Add(C,4,0);auto Partial=Edge.Finish(true,1,1);assert(Partial.Shade>0&&Partial.Shade<Shade.Shade);Accum Far;Far.Add(C,20,0);assert(Far.Finish(true,1,1).Shade==0);
 Accum Bad;Bad.Add(Crown{},0,0);assert(!Bad.Finish(true,1,1).Known);
 const auto H=[](double,double)->std::optional<double>{return 100.;};const auto Heat=[](double,double){return 1.;};
 Atmosphere::Query Q;Q.Id={1,2,3,1};Q.Seed=43;Q.Seconds=50;Q.Horizontal={5,0,0};Q.Prevailing=Q.Horizontal;Q.Position={0,0,101};Q.Gust=.5;
 const auto Old=Atmosphere::Sample(Q,H,Heat);assert(Old.Valid&&!Old.CanopyAvailable);
 const auto Apply=[&](Sample S){auto P=Q;P.CanopyKnown=S.Known;P.CanopyShade=S.Shade;P.CanopyHeightM=S.HeightM;return Atmosphere::Sample(P,H,Heat);};
 const auto OpenAir=Apply(Open),ShadeAir=Apply(Shade),ClosedAir=Apply(Closed);assert(OpenAir.CanopyAvailable&&OpenAir.CanopyExposure==1&&OpenAir.Wind.x==Old.Wind.x&&ShadeAir.CanopyAvailable&&ShadeAir.CanopyExposure<1&&ClosedAir.CanopyExposure<ShadeAir.CanopyExposure&&ShadeAir.Wind.x<OpenAir.Wind.x&&ClosedAir.Wind.x<ShadeAir.Wind.x);
 auto Aloft=Q;Aloft.Position.z=160;Aloft.CanopyKnown=true;Aloft.CanopyShade=Closed.Shade;Aloft.CanopyHeightM=Closed.HeightM;assert(Atmosphere::Sample(Aloft,H,Heat).CanopyExposure==1);
 Q.Heat=1.;bool SawThermal=false;for(int I=1;I<1200;I+=11){Q.Seconds=double(I);auto Sun=Atmosphere::ThermalSources(Q,H,Heat);auto Sheltered=Atmosphere::ThermalSources(Q,H,[&](double,double){return 1.-.8*Shade.Shade;});assert(Sun.Count==Sheltered.Count);for(std::size_t J=0;J<Sun.Count;++J){assert(Sun.Values[J].Id==Sheltered.Values[J].Id&&std::abs(Sheltered.Values[J].PeakMs/Sun.Values[J].PeakMs-(1.-.8*Shade.Shade))<1e-9);SawThermal=true;}}
 assert(SawThermal);std::printf("SHARED_CANOPY_AIR_PASS known_open=1 unknown=1 native=0 physical_envelope_proxy=1 shared_thermal=1\n");
}
