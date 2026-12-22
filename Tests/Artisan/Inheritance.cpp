#include "../../Source/UnwrittenLands/Artisan/Inheritance.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool v,const char* why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    HarpString a{1,1,80,.002,.001,1.2};
    auto f=Fundamental(a);
    auto b=a;b.LengthM=2;
    Check(f>0&&std::abs(f/Fundamental(b)-2)<1e-8,"doubling string halves pitch");
    HarpState state{};
    auto wind=AdvanceHarp(a,state,{5,0,1},.1);
    Check(wind.Valid&&wind.Amplitude[0]>=0&&wind.Energy()>0,"wind excites bounded harmonics");
    auto calm=AdvanceHarp(a,wind,{0,0,1},.1);
    Check(calm.Valid&&calm.Energy()<wind.Energy(),"calm decays");
    Check(!AdvanceHarp(a,wind,{NAN,0,1},.1).Valid,"nonfinite air rejected");
    auto pattern=MakerPattern{4,2,1,300,25,3,99,88,77};
    auto shared=SharePattern(pattern,true);
    Check(shared.Valid&&shared.Id==4&&shared.Revision==2&&!SharePattern(pattern,false).Valid,"consent and pattern identity");
    History h{1,20,0,0,false,{},0};
    auto p=Remember(h,{1,20,1,HistoryEvent::Made,10},true);
    Check(p.Valid&&p.State.Count==1&&p.State.Id==20,"stable object history");
    auto again=Remember(p.State,{1,20,1,HistoryEvent::Made,10},true);
    Check(again.Replay&&again.State.Count==1,"no duplicate history");
    auto heirloom=p.State;heirloom.Protected=true;
    Check(!Remember(heirloom,{1,20,2,HistoryEvent::Consumed,0},true).Valid,"protected memory forbids destructive operation");
    std::puts("PASS Artisan AT07: wind-harp pitch, excitation/decay, consent and bounded lineage history");
}
