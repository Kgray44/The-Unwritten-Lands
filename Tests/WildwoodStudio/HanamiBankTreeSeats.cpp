#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiBankTreeSeats.h"
#include <cassert>
#include <limits>
using namespace WildwoodStudio::HanamiBankTreeSeats;
struct Site {bool Valid=true,Wet=false,Channel=false;double HeightM=2,WaterDepthM=0,NormalX=0,NormalY=0,NormalZ=1,Slope=0,Moisture=.55,RockPotential=.20;};
struct Bank {double Edge=0.;Site operator()(double X,double)const {Site s;if(X<Edge){s.Wet=true;s.Channel=true;s.WaterDepthM=.25;s.HeightM=1.75;}return s;}};
int main(){
 Bank b;const auto positive=Admit(.85,0.,b(.85,0),Species::Aspen,.60,1.,8.,7.,12.,b);
 assert(positive.Valid&&positive.RootRadiusM==.70&&positive.WetProbeM>positive.RootRadiusM&&positive.WetProbeM<=positive.EnvelopeRadiusM);
 assert(!Admit(.4,0.,b(.4,0),Species::Aspen,.60,1.,8.,7.,12.,b).Valid);
 assert(!Admit(-.2,0.,b(-.2,0),Species::Aspen,.60,1.,8.,7.,12.,b).Valid);
 assert(!Admit(8.,0.,b(8.,0),Species::Aspen,.60,1.,8.,7.,12.,b).Valid);
 assert(!Admit(.85,0.,b(.85,0),Species::Aspen,.60,1.,1.,1.,12.,b).Valid);
 Site s=b(.85,0);s.Moisture=.96;assert(!Admit(.85,0.,s,Species::Aspen,.60,1.,8.,7.,12.,b).Valid);
 s=b(.85,0);s.RockPotential=.90;assert(!Admit(.85,0.,s,Species::Aspen,.60,1.,8.,7.,12.,b).Valid);
 auto drop=[&](double x,double y){auto q=b(x,y);if(x<.55)q.HeightM-=.2;return q;};
 assert(!Admit(.85,0.,b(.85,0),Species::Aspen,.60,1.,8.,7.,12.,drop).Valid);
 auto wet=[&](double x,double y){auto q=b(x,y);if(!q.Wet)q.Moisture=.82;return q;};
 assert(Admit(.85,0.,wet(.85,0),Species::Aspen,.6,1.,8.,7.,12.,wet).Valid);
 assert(!Admit(.85,0.,wet(.85,0),Species::Spruce,.6,1.,8.,7.,12.,wet).Valid);
 assert(ExistingWetEnvelope(.85,0.,.60,3.5,b)>.60);
 assert(ExistingWetEnvelope(8.,0.,.60,3.5,b)==0.);
 for(unsigned i=0;i<100;++i) assert(positive==Admit(.85,0.,b(.85,0),Species::Aspen,.60,1.,8.,7.,12.,b));
}
