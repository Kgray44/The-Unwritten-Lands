#include "../../Source/UnwrittenLands/Kestrel/PilotCarrier.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    for(double pitch:{-.9,-.3,0.,.3,.9})for(double yaw:{-Pi,-2.,-.1,0.,.7,2.,Pi})for(double bank:{-.75,-.2,0.,.2,.75})for(double open:{0.,.3,1.}){
        const auto p=Carrier({yaw,pitch,bank},open,80.);
        Check(p.Valid&&p.Visual.Yaw==yaw,"exact flight heading");
        const double Expected=std::clamp(pitch*(pitch<0.?.50:.32),-22.*Pi/180.,8.*Pi/180.)*open;
        Check(std::abs(p.Visual.Pitch-Expected)<1e-12,"bounded signed pitch follows solver and deployment");
        Check(std::abs(p.Visual.Bank-bank*open)<1e-12,"body and wing share visible bank");
        Check(std::abs(p.Axes.Chord.Dot(p.Axes.Normal))<1e-12&&std::abs(p.Axes.Span.Dot(p.Axes.Normal))<1e-12,"pilot up perpendicular to wing");
        Check(std::abs(p.Root.Dot(p.Axes.Chord)+20.)<1e-9&&std::abs(p.Root.Dot(p.Axes.Normal)-140.)<1e-9&&std::abs(p.Root.Dot(p.Axes.Span))<1e-9,"pivot preserves harness attachment in all attitudes");
    }
    Check(!Carrier({0,0,0},-1,0).Valid,"invalid opening rejected");
    std::puts("PASS signed bounded pitch, shared pilot/wing heading and perpendicular bank; anchor preserved");
}
