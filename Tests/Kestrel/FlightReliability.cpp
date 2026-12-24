#include "../../Source/UnwrittenLands/Kestrel/FlightReliability.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool v,const char* why){if(!v){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
    for(double frame:{1./30,1./60,1./120,1./165,.125,.249,.25,.251,.5}){
        auto b=FlightBudget(frame);Check(b.Valid&&!b.Paused&&b.SimulationSeconds<=.125&&b.ForceScale<=1.,"recoverable frame budget");
        Check(std::abs(frame*b.ForceScale-b.SimulationSeconds)<1e-12,"force impulse counted once");
    }
    Check(FlightBudget(0).Paused&&!FlightBudget(-.01).Valid&&!FlightBudget(NAN).Valid&&!FlightBudget(1.01).Valid,"pause and extreme discontinuity");
    auto flat=LandingResponse({10,0,-.024},{},{0,0,1});Check(flat.Valid&&flat.Gentle,"gentle flat touchdown");
    auto steep=LandingResponse({10,0,-.024},{},{-.633,0,.774});Check(steep.Valid&&!steep.Gentle&&steep.NormalImpactMs>6.,"normal impact on uphill terrain even with flat vertical speed");
    auto moving=LandingResponse({10,0,-1},{0,0,-1},{0,0,1});Check(moving.Valid&&moving.NormalImpactMs==0&&moving.TangentialMs==10.,"relative to moving support");
    Check(!LandingResponse({},{},{0,0,0}).Valid,"invalid contact normal");
    std::puts("PASS bounded hitch and surface-relative landing");
}
