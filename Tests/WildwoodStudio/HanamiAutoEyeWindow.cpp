#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiAutoEyeWindow.h"
#include <cstdio>
#include <cstdlib>
using namespace WildwoodStudio::AutoEye;
static void Check(bool ok,const char* reason){if(!ok){std::fprintf(stderr,"%s\n",reason);std::exit(1);}}
int main(){
 Window w;Result r;
 Check(!w.Settled(.78,1.,r),"no inferred exposure");
 for(unsigned i=0;i<12;++i)Check(w.Add({100u+i*3u,98u+i*3u,.16*double(i),24.5,.04,.1}),"fresh actual sample");
 Check(w.Settled(.78,1.,r)&&std::abs(r.EV-std::log2(1./24.5))<1.e-12,"measured lens equivalence");
 Check(!w.Add({133,131,1.76,24.5,.04,.1}),"no repeated frame");
 Check(!w.Add({200,100,3.,24.5,.04,.1}),"no stale scene");
 Check(!w.Settled(0.,1.,r)&&!w.Settled(.78,2.,r),"no invented lens");
 w.Reset();
 for(unsigned i=0;i<12;++i)Check(w.Add({200u+i*3u,198u+i*3u,.16*double(i),double(i+1),.04,.1}),"changing history");
 Check(!w.Settled(.78,1.,r),"reject adapting eye");
 for(unsigned i=0;i<12;++i)Check(w.Add({300u+i*3u,298u+i*3u,2.+.16*double(i),4.,.04,.1}),"rolling fresh history");
 Check(w.Settled(.78,1.,r)&&std::abs(r.EV+2.)<1.e-12,"settle with actual later samples");
 std::puts("PASS real sample window policy; synthetic fixture, no native eye claim");
}
