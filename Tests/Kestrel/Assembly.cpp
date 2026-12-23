#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/FlightState.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto a=Example(Archetype::Sparrow),b=Example(Archetype::Albatross),c=Example(Archetype::Peregrine);
    auto x=Derive(a),y=Derive(b),z=Derive(c);
    Check(x.Valid&&y.Valid&&z.Valid,"valid archetypes");
    Check(y.R.SpanM>x.R.SpanM&&y.R.AreaM2>x.R.AreaM2,"span and fabric determine dimensions");
    Check(z.R.MassKg>x.R.MassKg&&z.RatingN>x.RatingN,"reinforced configuration mass and rating");
    auto invalid=a;invalid.Parts[0].SpanM*=1.2;
    Check(!Derive(invalid).Valid,"incompatible cloth and spar not magically stretch");
    auto p=ComparePolar(x.R,1.2),q=ComparePolar(y.R,1.2),r=ComparePolar(z.R,1.2);
    Check(p.Valid&&q.Valid&&r.Valid&&q.BestRatio>p.BestRatio,"aspect ratio comparison");
    Check(p.MinSinkMs<=p.BestSinkMs&&p.StallSpeedMs< p.BestSpeedMs,"range vs minimum sink");
    const auto shortTurn=Control(x.R,{},{12,0,-2},{},{0,1,1},.1);
    const auto longTurn=Control(y.R,{},{12,0,-2},{},{0,1,1},.1);
    Check(longTurn.Bank<shortTurn.Bank,"long-span inertia slows the same bank command");
    const auto sample=PolarAt(x.R,1.2,.14);
    Check(sample.Valid&&sample.SpeedMs>0&&sample.SinkMs>0&&sample.Ratio>0,"one polar sample from actual curve");
    Check(!PolarAt(x.R,1.2,NAN).Valid,"invalid trim point");
    auto payload=x.R;payload.MassKg*=1.21;
    auto heavy=ComparePolar(payload,1.2);
    Check(heavy.Valid&&std::abs(heavy.StallSpeedMs/p.StallSpeedMs-1.1)<1e-6,"mass speed sqrt");
    Check(LoadMargin(x,2000).Valid&&!LoadMargin(x,1e9).Valid,"bounded structural estimate");
    std::printf("PASS Kestrel assembly and polars: best L/D %.2f / %.2f / %.2f, min sink %.2f / %.2f / %.2f m/s\n",p.BestRatio,q.BestRatio,r.BestRatio,p.MinSinkMs,q.MinSinkMs,r.MinSinkMs);
}
