#include "../../Source/UnwrittenLands/Kestrel/PracticeSurface.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    PracticeSurface S;for(int i=0;i<90;++i)S.Step(-1,20,12,-3,1./60,true);
    Check(S.Command<-.27&&S.Deflection()<-.30&&!S.Flaring,"W raises trailing flaps without negative incidence stall");
    S.Step(1,4,13,-3,1./60,true);Check(!S.Flaring,"early flare held is armed not deployed");
    for(int i=0;i<18;++i)S.Step(1,.5,13,-3,1./60,true);
    Check(S.Flaring&&S.Command>.34&&S.Deflection()>.62,"deliberate near-ground S flare");
    for(int i=0;i<90;++i)S.Step(1,.5,13,-3,1./60,true);
    Check(!S.Flaring&&S.Spent&&std::abs(S.Command)<.001,"held flare does not repeat or balloon");
    S.Step(0,.5,13,-3,1./60,true);S.Step(1,.5,7,-3,1./60,true);
    Check(!S.Flaring,"inadequate airspeed cannot command deep flare");
    for(int i=0;i<90;++i)S.Step(0,2,13,-3,1./60,true);
    Check(!S.Flaring&&std::abs(S.Deflection())<1e-5,"smooth neutral recovery");
    const auto R=Derive(Example(Archetype::Sparrow)).R;
    Scenario Course{8,{13,0,-1.8},{},0,0,true};Course.InitiallyLoaded=true;
    const auto Base=Fly(R,Course,120);
    PracticeSurface F;double FlareAt=-1,Peak=0;
    auto Pilot=[&](double t,Vec x,Vec v,Controls c){
        const double input=x.z<4?1.:0.;
        c.Pitch=F.Step(input,x.z,v.Length(),v.z,1./120,true);
        if(F.Flaring&&FlareAt<0)FlareAt=t;
        Peak=std::max(Peak,F.Deflection());
        return c;
    };
    const auto Flared=Fly(R,Course,120,60,NoTrace{},ConstantAir{},Pilot);
    std::printf("baseline touchdown %.3f m/s, flare touchdown %.3f m/s, flap %.1f degrees, flare moment %.2f s\n",Base.Velocity.z,Flared.Velocity.z,Peak*180/Pi,FlareAt);
    Check(Base.Valid&&Flared.Valid&&Base.Landed&&Flared.Landed&&FlareAt>=0&&Peak>.4&&Flared.MaxEnergyResidualJ<.05,"real force flare without extra energy");
    Check(Flared.Velocity.z>Base.Velocity.z+.5&&Flared.Velocity.z<=0.,"flare materially reduces actual touchdown descent");
}
