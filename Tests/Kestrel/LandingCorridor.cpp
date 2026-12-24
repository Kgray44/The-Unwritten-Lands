#include "../../Source/UnwrittenLands/Kestrel/LandingCorridor.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool c,const char* s){if(!c){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static_assert(Kestrel::SwoopCorridor(false).Checkpoints>=55);
static_assert(Kestrel::SwoopCorridor(false).LandingFirst<=48&&Kestrel::SwoopCorridor(false).LandingLast>=50);
static_assert(Kestrel::SwoopCorridor(false).LaunchDeckCm==8000.);
static_assert(Kestrel::SwoopCorridor(true).LaunchDeckCm==25500.);
static_assert(Kestrel::SwoopCorridor(true).Checkpoints>=60);
static_assert(Kestrel::SwoopCorridor(true).LaunchDeckCm-15000.-Kestrel::SwoopCorridor(true).PreTriggerRiseMaxCm>=8500.);
static_assert(Kestrel::SwoopCorridor(false).DryShoulderCm>=600.);
static_assert(Kestrel::SwoopCorridor(true).Checkpoints>40);
static_assert(Kestrel::SwoopCorridor(true).PostRecoveryTrimDeg<-10.);
static_assert(Kestrel::SwoopCorridor(true).LandingLast<=Kestrel::SwoopCorridor(true).Checkpoints);
int main(){
 LandingScreen a; a.HeadwindMs=4.;a.CrosswindMs=1.;a.ClearanceM=12.;a.MeanSinkMs=.3;a.Dry=true;a.RisingCount=20;a.MeanRisingMs=.25;a.PeakRisingMs=.7;a.LandingCount=30;a.GentleSites=22;a.PeakUphill=.15;a.PeakSideSlope=.18;a.MeanUphill=.04;
 auto good=ScreenFlare(a);Check(good==FlareReject::None,"qualified dry aligned terrain");
 auto bad=a;bad.CrosswindMs=5.;Check(ScreenFlare(bad)==FlareReject::Crosswind,"strong drift excluded");
 bad=a;bad.PeakSideSlope=.55;Check(ScreenFlare(bad)==FlareReject::SideSlope,"wing clearance side slope");
 bad=a;bad.Dry=false;Check(ScreenFlare(bad)==FlareReject::DryRunout,"insufficient dry corridor");
 bad=a;bad.MeanRisingMs=1.8;Check(ScreenFlare(bad)==FlareReject::RisingAir,"soaring path not a controlled landing lane");
 bad=a;bad.GentleSites=2;Check(ScreenFlare(bad)==FlareReject::LandingCoverage,"insufficient gentle landing sample coverage");
 bad=a;bad.Calm=true;bad.HeadwindMs=0;bad.CrosswindMs=0;Check(ScreenFlare(bad)==FlareReject::None,"measured calm dry terrain is a valid private landing fixture");
 bad.Calm=false;Check(ScreenFlare(bad)==FlareReject::Headwind,"natural headwind screening stays unchanged");
 bad.Calm=true;bad.CrosswindMs=1;Check(ScreenFlare(bad)==FlareReject::Invalid,"calm fixture cannot claim nonzero wind");
 // Build331 selected almost perpendicular to wind and landed dry, but only
 // 1.62m along the lane; its real geometry cannot certify a forward glide.
 Check(ScreenCruiseAlignment(4.12,4.78)==FlareReject::Crosswind,"actual 331 crosswind route excluded");
 Check(ScreenCruiseAlignment(5.8,2.2)==FlareReject::None,"moderate aligned actual weather allowed without calm override");
 Check(ScreenCruiseAlignment(7.,0.)==FlareReject::Headwind,"excessive opposed wind excluded");
 Check(CruiseAlignmentPenalty(5.8,2.2)>CruiseAlignmentPenalty(6.1,.7),"favor directional route margin over slight headwind preference");
 Check(DriftPredictionCm(120.,2.)==1000.,"expected half-crosswind displacement at 12 m/s");
 std::puts("PASS aligned physical landing corridor screen reasons and bounded drift prediction");
}
