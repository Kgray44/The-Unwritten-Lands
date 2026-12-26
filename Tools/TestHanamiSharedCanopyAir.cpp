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
 // Exact actual registered source rows from the debe failed native capture.
 const Crown Alder[]={
 {UINT64_C(0x1d716f1e2e7fd53d),-10.487646,-86.565758,1.301215,1.526295,.979590,1,0,.48,true},
 {UINT64_C(0xb86c59974eae32f0),10.314464,-94.296671,.893420,.780867,.982100,1,0,.48,true},
 {UINT64_C(0xf4f91b6bdcd93349),-35.730148,73.852520,1.277005,1.497897,.961364,1,0,.48,true}};
 const double Roots[][2]={{-10.481459,-86.503792},{10.334699,-94.245884},{-35.710525,73.794641}};
 for(unsigned i=0;i<3;++i){const auto& c=Alder[i];assert(Valid(c)&&RootReach(c,Roots[i][0],Roots[i][1]));auto FalseClass=c;FalseClass.ExactShortYoung=false;assert(!Valid(FalseClass));auto FalseHeight=c;FalseHeight.Height=.49;assert(!Valid(FalseHeight));
  Accum Local;Local.Add(c,c.X,c.Y);const auto S=Local.Finish(true,1,1);assert(S.Known&&S.Crowns==1&&std::abs(S.Shade-.48)<1.e-8&&std::abs(S.MeasuredHeightM-c.Height)<1.e-12&&S.HeightM==1.);assert(!Local.Finish(false,1,1).Known);
  Accum Distant;Distant.Add(c,c.X+20,c.Y);const auto Clear=Distant.Finish(true,1,1);assert(Clear.Known&&Clear.Crowns==0&&Clear.Shade==0.&&Clear.MeasuredHeightM==0.);
  std::printf("SHARED_CANOPY_AIR_ACTUAL_SHORT_YOUNG id=%llx actual_height_m=%.6f effective_atmosphere_height_m=%.6f exact_native_source_witness=1 unknown_halo_rejected=1 optical=0 native=0\n",(unsigned long long)c.Id,S.MeasuredHeightM,S.HeightM);
 }

 const auto H=[](double,double)->std::optional<double>{return 100.;};const auto Heat=[](double,double){return 1.;};
 Atmosphere::Query Q;Q.Id={1,2,3,1};Q.Seed=43;Q.Seconds=50;Q.Horizontal={5,0,0};Q.Prevailing=Q.Horizontal;Q.Position={0,0,101};Q.Gust=.5;
 const auto Old=Atmosphere::Sample(Q,H,Heat);assert(Old.Valid&&!Old.CanopyAvailable);
 const auto Apply=[&](Sample S){auto P=Q;P.CanopyKnown=S.Known;P.CanopyShade=S.Shade;P.CanopyHeightM=S.HeightM;return Atmosphere::Sample(P,H,Heat);};
 Accum NativeShort;NativeShort.Add(Alder[0],Alder[0].X,Alder[0].Y);const auto Short=NativeShort.Finish(true,1,1);const auto ShortAir=Apply(Short);assert(ShortAir.Valid&&ShortAir.CanopyAvailable&&ShortAir.CanopyExposure<1.&&Short.HeightM==1.&&Short.MeasuredHeightM<1.);
 const auto OpenAir=Apply(Open),ShadeAir=Apply(Shade),ClosedAir=Apply(Closed);assert(OpenAir.CanopyAvailable&&OpenAir.CanopyExposure==1&&OpenAir.Wind.x==Old.Wind.x&&ShadeAir.CanopyAvailable&&ShadeAir.CanopyExposure<1&&ClosedAir.CanopyExposure<ShadeAir.CanopyExposure&&ShadeAir.Wind.x<OpenAir.Wind.x&&ClosedAir.Wind.x<ShadeAir.Wind.x);
 auto Aloft=Q;Aloft.Position.z=160;Aloft.CanopyKnown=true;Aloft.CanopyShade=Closed.Shade;Aloft.CanopyHeightM=Closed.HeightM;assert(Atmosphere::Sample(Aloft,H,Heat).CanopyExposure==1);
 Q.Heat=1.;bool SawThermal=false;for(int I=1;I<1200;I+=11){Q.Seconds=double(I);auto Sun=Atmosphere::ThermalSources(Q,H,Heat);auto Sheltered=Atmosphere::ThermalSources(Q,H,[&](double,double){return 1.-.8*Shade.Shade;});assert(Sun.Count==Sheltered.Count);for(std::size_t J=0;J<Sun.Count;++J){assert(Sun.Values[J].Id==Sheltered.Values[J].Id&&std::abs(Sheltered.Values[J].PeakMs/Sun.Values[J].PeakMs-(1.-.8*Shade.Shade))<1e-9);SawThermal=true;}}
 assert(SawThermal);std::printf("SHARED_CANOPY_AIR_PASS known_open=1 unknown=1 native=0 physical_envelope_proxy=1 shared_thermal=1\n");
}
