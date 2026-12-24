#include "../../Source/UnwrittenLands/Atmosphere/LivingField.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
using namespace Atmosphere;
using Kestrel::Vec;
static void Check(bool v,const char* why){if(!v){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
    Query q; q.Id={11,22,33};q.Seed=31;q.Seconds=100;q.Horizontal={0,6,0};q.Prevailing=q.Horizontal;
    q.Position={0,0,35};q.Heat=0;
    const auto hill=[](double x,double y)->std::optional<double>{return 10+.55*y+0*x;};
    auto ridge=Sample(q,hill);Check(ridge.Valid&&ridge.TerrainAvailable&&ridge.RidgeMs>1.5,"windward ridge");
    auto reversed=q;reversed.Horizontal={0,-6,0};Check(Sample(reversed,hill).RidgeMs< -.5,"leeward sink");
    Check(Sample(reversed,hill).TerrainExposure<1.&&ridge.TerrainExposure==1.,"directional physical lee shelter");
    auto calm=q;calm.Horizontal={};Check(Sample(calm,hill).Wind.Length()==0,"calm is calm at night");
    const auto channel=[](double x,double)->std::optional<double>{return 10.+.028*x*x;};
    auto low=q;low.Position={0,0,13};const auto confined=Sample(low,channel);
    Check(confined.Valid&&confined.ChannelFactor>1.04&&confined.ChannelFactor<=1.1&&confined.Wind.y>6.,"broad opposing shoulders accelerate aligned valley flow modestly");
    low.Position.z=100;Check(Sample(low,channel).ChannelFactor<1.002,"channel acceleration fades aloft");
    low.Position.z=13;low.Horizontal={6,0,0};Check(Sample(low,channel).ChannelFactor==1.,"cross-valley wind is not channeled");
    low.Horizontal={};Check(Sample(low,channel).Wind.Length()==0.,"no calm-wind creation from constriction");
    Check(ridge.ChannelFactor==1.,"ordinary single slope not artificially accelerated");

    auto forest=q;forest.CanopyKnown=true;forest.CanopyShade=1;forest.CanopyHeightM=18;forest.Position.z=11;
    const auto sheltered=Sample(forest,hill);Check(sheltered.Valid&&sheltered.Exposure<.35&&sheltered.Wind.y<2.2,"floor shelter");
    forest.Position.z=70;Check(Sample(forest,hill).Exposure>.99,"above canopy exposure");
    const auto absent=[](double,double)->std::optional<double>{return {};};
    auto fallback=Sample(q,absent);Check(fallback.Valid&&!fallback.TerrainAvailable&&fallback.Wind.y==6&&fallback.Wind.z==0,"explicit horizontal fallback");
    auto bad=q;bad.Horizontal.x=NAN;Check(!Sample(bad,hill).Valid,"reject nonfinite");
    auto heat=q;heat.Heat=1;heat.Position.z=45;heat.Horizontal={};heat.Prevailing={};
    bool found=false;double strongest=0;
    for(int t=0;t<600;t+=10)for(int y=-256;y<=256;y+=32)for(int x=-256;x<=256;x+=32){
        heat.Seconds=t;heat.Position.x=x;heat.Position.y=y;auto s=Sample(heat,hill);
        if(s.Valid&&s.ThermalMs>.5){found=true;strongest=std::max(strongest,s.ThermalMs);auto night=heat;night.Heat=0;Check(Sample(night,hill).ThermalMs==0,"night suppresses thermals");auto n=Sample(heat,hill);Check(n.Wind.z==s.Wind.z&&n.ThermalMs==s.ThermalMs,"deterministic repeat");}
    }
    Check(found,"finite deterministic thermal exists");
    // A core is heated at its origin, not by the forest under its observer.
    // Repeated sampling through arbitrary observed canopy shade must preserve
    // the identical thermal contribution and identity. Source shade scales it.
    const auto bright=[](double,double){return 1.;};
    const auto shaded=[](double,double){return .2;};
    bool coherent=false;
    for(int t=20;t<600&&!coherent;t+=10)for(int y=-256;y<=256&&!coherent;y+=32)for(int x=-256;x<=256&&!coherent;x+=32){
        heat.Seconds=t;heat.Position={double(x),double(y),45.};auto a=Sample(heat,hill,bright);
        if(a.PrimaryThermalContributionMs<.3)continue;
        auto observer=heat;observer.CanopyKnown=true;observer.CanopyShade=1.;observer.CanopyHeightM=18.;
        auto b=Sample(observer,hill,bright),c=Sample(heat,hill,shaded);
        Check(a.PrimaryThermalId==b.PrimaryThermalId&&a.ThermalMs==b.ThermalMs,"source heating independent of observer shade");
        Check(c.PrimaryThermalId==a.PrimaryThermalId&&std::abs(c.ThermalMs-.2*a.ThermalMs)<1e-9,"source shade scales actual same core");coherent=true;
    }
    Check(coherent,"source heating comparison found a core");
    Check(SourceInsolation({0,1,0},0.,-.75)>SourceInsolation({0,1,0},0.,.75),"sun-facing slope receives more direct heating");
    Check(SourceInsolation({0,0,1},0.,0.)==1.,"flat noon reference");

    auto measured=q;measured.TemperatureKnown=true;measured.TemperatureC=15;measured.PressureKnown=true;measured.PressurePa=101325;
    Check(Sample(measured,hill).DensityMeasured&&Sample(measured,hill).Density>1.2,"density derived only with actual inputs");
    Check(!Sample(q,hill).DensityMeasured&&Sample(q,hill).Density==1.2,"absent density uses explicit fallback");
    const auto start=std::chrono::steady_clock::now();double sum=0;for(int i=0;i<100000;++i){heat.Seconds=i*.05;heat.Position.x=double(i%1000)-500.;heat.Position.y=double((i*7)%1000)-500.;sum+=Sample(heat,hill).Wind.z;}
    std::printf("PASS shared Living Air ridge %.3f sink %.3f thermal %.3f; 100k queries %.3f ms checksum %.6f\n",ridge.RidgeMs,Sample(reversed,hill).RidgeMs,strongest,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),sum);
}