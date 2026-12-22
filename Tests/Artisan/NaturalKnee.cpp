#include "../../Source/UnwrittenLands/Artisan/NaturalKnee.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    const std::array<PatternSection,3> pattern{{{{-300,0,0},30},{{0,0,0},35},{{0,300,0},30}}};
    const std::array<TimberSection,3> wood{{{{100,100,0},60,true},{{100,400,0},60,true},{{400,400,0},60,true}}};
    KneeRequest r{1,1000,5,400,10,false};
    auto f=FitKnee(pattern,wood,r,true);
    Check(f.Status!=PatternFit::FitsSampled,"mirrored bend not permitted by plan");
    r.MirrorAllowed=true;
    auto m=FitKnee(pattern,wood,r,true);
    Check(m.Status==PatternFit::FitsSampled&&m.Mirrored&&m.MinimumMarginMm>=20,"actual rotated mirror fit, positive margin");
    auto unknown=wood;unknown[1].InteriorKnown=false;
    Check(FitKnee(pattern,unknown,r,true).Status==PatternFit::InteriorUnknown,"unknown elbow not certified");
    auto narrow=wood;narrow[1].SoundRadiusMm=20;
    Check(FitKnee(pattern,narrow,r,true).Status!=PatternFit::FitsSampled,"thin elbow rejects");
    Check(FitKnee(pattern,wood,r,false).Status==PatternFit::Denied,"only permitted local survey");
    auto invalid=r;invalid.Elbow=~std::size_t(0);
    Check(FitKnee(pattern,wood,invalid,true).Status==PatternFit::Invalid,"oversized elbow rejected before indexing");
    std::puts("PASS Artisan natural knee: actual sampled profile, rotation, mirror and uncertainty");
}
