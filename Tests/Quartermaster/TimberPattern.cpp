#include "../../Source/UnwrittenLands/Quartermaster/TimberPattern.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const std::array<PatternSection,3> pattern{{{{0,0,0},50},{{100,0,0},55},{{100,100,0},50}}};
    std::array<TimberSection,3> branch{{{{0,0,0},75,true},{{100,0,0},75,true},{{100,100,0},75,true}}};
    Check(AssessTimberPattern(pattern,branch,10,120,30,true).Status==PatternFit::FitsSampled,"natural bend fits");
    branch[1].SoundRadiusMm=60;
    auto tooThin=AssessTimberPattern(pattern,branch,10,120,30,true);
    Check(tooThin.Status==PatternFit::TooThin&&tooThin.Section==1,"too thin at elbow");
    branch[1].SoundRadiusMm=100;branch[1].CenterMm={100,30,0};
    Check(AssessTimberPattern(pattern,branch,10,120,10,true).Status==PatternFit::GrainMismatch,"grain alignment distinct from section");
    branch[1].CenterMm={100,0,0};branch[1].InteriorKnown=false;
    Check(AssessTimberPattern(pattern,branch,10,120,30,true).Status==PatternFit::InteriorUnknown,"unknown cannot certify soundness");
    Check(AssessTimberPattern(pattern,branch,10,50,30,true).Status==PatternFit::InsufficientSamples,"sparse geometry not proven");
    Check(AssessTimberPattern(pattern,branch,10,120,30,false).Status==PatternFit::Denied,"not local authorized geometry");
    std::puts("PASS Quartermaster TimberPattern: sampled geometry, cutting allowance, grain and uncertainty");
}
