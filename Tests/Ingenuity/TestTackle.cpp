#include "Tackle.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity::Rigging;

namespace
{
constexpr double G=9.80665, Dt=1./60.;
void Require(bool Ok,int Line)
{
    if (Ok) return;
    std::fprintf(stderr,"Tackle check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Require((X),__LINE__)
bool Near(double X,double Y) { return std::abs(X-Y)<1.e-7; }

void Fit(Rig& R,double Kg,bool Guide,bool Block,double Side=1.)
{
    R.MassKg=Kg;
    CHECK(R.Place(Kind::Drum,Guide ? -90.*Side : 0.,220.));
    if (Guide) CHECK(R.Place(Kind::Guide,0.,220.));
    if (Block) CHECK(R.Place(Kind::Block,20.*Side,60.));
    CHECK(R.Place(Kind::Load,(Block ? 20. : 10.)*Side,30.));
    if (Block) CHECK(R.Place(Kind::Anchor,30.*Side,220.));
    CHECK(!R.Drive(1));
    CHECK(R.Reeve() && R.Falls==(Block ? 2 : 1));
    const double Top=Guide ? 90.+5.*std::numbers::pi : 0.;
    const double Drop=Block ? 320.+10.*std::numbers::pi : 170.;
    CHECK(Near(R.LengthCm,Top+Drop) && R.Direction==Side && R.RiseCm>=90.);
    CHECK(!R.LiftCm && !R.SlackCm && !R.TravelCm && !R.InputJ && !R.HeatJ);
}

void Step(Rig& R,int Steps,double Seconds=Dt)
{
    const double Weight=(R.MassKg+(R.Falls==2 ? 2. : 0.))*G;
    for (int N=0;N<Steps;++N)
    {
        const double Input=R.InputJ,Heat=R.HeatJ;
        CHECK(R.Advance(Seconds));
        CHECK(R.LiftCm>=0. && R.SlackCm>=0. && R.SlackCm<=20.);
        CHECK(Near(R.TravelCm,R.Falls*R.LiftCm-R.SlackCm));
        CHECK(R.InputJ>=Input && R.HeatJ>=Heat && R.TensionN>=0.);
        CHECK(R.FallN>=0. && R.ReturnN>=0. && R.SupportN>=0.);
        CHECK(std::abs(R.SpeedMs)<=.30 && R.KineticJ()>=0.);
        CHECK(Near(R.Balance(),0.) && Near(R.InputJ-R.HeatJ,Weight*R.LiftCm*.01+R.KineticJ()));
        const double Accel=R.LiftCm>0. ? R.AccelMs2/R.Falls : 0.;
        CHECK(Near(R.FallN+R.ReturnN+R.SupportN,Weight+R.GrossKg()*Accel));
        CHECK(Near(R.GuideN,R.Get(Kind::Guide).Id ? std::hypot(R.FallN,R.TensionN) : 0.));
        if (R.SlackCm>0.) CHECK(!R.LiftCm && !R.TensionN && Near(R.SupportN,Weight));
    }
}

void Cycle(bool Guide,bool Block,double Side)
{
    Rig R;
    Fit(R,Block ? 16. : 8.,Guide,Block,Side);
    const double Efficiency=(Guide ? .94 : 1.)*(Block ? .94 : 1.);
    const double Weight=(Block ? 18. : 8.)*G;
    const double Pull=Weight/(R.Falls*Efficiency);
    CHECK(R.Drive(1));
    Step(R,1);
    CHECK(Near(R.SpeedMs,1.2*Dt) && R.AccelMs2>0. && R.TensionN>Pull);
    Step(R,59);
    // 0.25 s uniform acceleration, then 0.75 s at 30 cm/s.
    CHECK(Near(R.TravelCm,26.25) && Near(R.LiftCm,26.25/R.Falls));
    const double Effective=2.5+(Guide ? .35 : 0.)+(R.GrossKg()+(Block ? .30 : 0.))/(R.Falls*R.Falls);
    CHECK(Near(R.KineticJ(),.5*Effective*.30*.30));
    CHECK(Near(R.TensionN,Pull) && Pull<=125. && Near(R.InputJ,Pull*.2625+R.KineticJ()));
    if (Block) CHECK(R.FallN>R.ReturnN);
    CHECK(!R.Place(Kind::Anchor,100.,220.));
    CHECK(!R.Remove(Kind::Load) && !R.Reeve());
    CHECK(R.Drive(0));
    CHECK(!R.Release() && R.NeedsStep() && !R.Motion);
    const double Start=R.LiftCm,Work=R.InputJ;
    Step(R,1,Dt*.5);
    CHECK(R.LiftCm>Start && R.SpeedMs>0. && R.SpeedMs<.30);
    Step(R,20);
    CHECK(!R.NeedsStep() && !R.SpeedMs && Near(R.TensionN,Weight/R.Falls));
    CHECK(Near(R.InputJ,Work) && Near(R.LiftCm-Start,100.*.5*Effective*.09/(Pull*R.Falls)));
    const double Held=R.LiftCm;
    Step(R,90);
    CHECK(R.LiftCm==Held && Near(R.InputJ,Work));

    // At least 90 cm of lift, regardless of mechanical advantage.
    CHECK(R.Drive(1));
    Step(R,180*R.Falls);
    CHECK(R.LiftCm>90. && R.SpeedMs>0.);
    const double Paid=R.InputJ;
    CHECK(R.Drive(-1));
    Step(R,1);
    CHECK(R.SpeedMs>0. && R.SpeedMs<.30); // reversal brakes first
    Step(R,35);
    CHECK(R.SpeedMs<0. && Near(R.InputJ,Paid));
    if (Block) CHECK(R.FallN<R.ReturnN);
    CHECK(R.Drive(0));
    const double BrakeAt=R.TravelCm,BeforeHeat=R.HeatJ,Speed=R.SpeedMs;
    Step(R,30);
    CHECK(!R.NeedsStep() && Near(BrakeAt-R.TravelCm,100.*Speed*Speed/(2.*1.8)));
    CHECK(R.HeatJ>BeforeHeat && Near(Paid,R.InputJ));
    CHECK(R.Drive(-1));
    Step(R,360*R.Falls);
    CHECK(Near(R.SlackCm,20.) && !R.TensionN && Near(R.InputJ,R.HeatJ));
    CHECK(!R.NeedsStep() && !R.Drive(-1));
    CHECK(R.Drive(1));
    Step(R,30);
    CHECK(R.SlackCm>0. && !R.TensionN && !R.LiftCm && R.KineticJ()>0.);
    Step(R,40);
    CHECK(R.TravelCm>0. && R.LiftCm>0. && R.TensionN>0.);
    std::printf("Guide %d falls %d side %+.0f pull %.6f N, pre-reversal input %.9f J\n",
                int(Guide),R.Falls,Side,Pull,Paid);
}

void Overloaded(double Kg,bool Block)
{
    Rig R;
    Fit(R,Kg,true,Block);
    CHECK(!R.Drive(1));
    Step(R,90);
    CHECK(!R.LiftCm && !R.InputJ && !R.HeatJ && R.Stalled && Near(R.TensionN,125.));
    CHECK(R.SupportN>0. && R.SupportN<R.GrossKg()*G && !R.NeedsStep());
    CHECK(R.Drive(-1));
    Step(R,10);
    CHECK(R.SlackCm>0. && !R.TensionN && !R.Stalled && R.KineticJ()>0.);
    CHECK(R.Drive(1)); // free take-up until the loaded line goes taut
    Step(R,60);
    CHECK(!R.SlackCm && !R.LiftCm && R.Stalled && Near(R.InputJ,R.HeatJ));
    CHECK(R.Drive(0) && !R.Stalled && !R.TensionN && Near(R.SupportN,R.GrossKg()*G));
}

void BadRoute(double GuideZ,double LoadY,bool Block,double AnchorY)
{
    Rig R;
    R.MassKg=8.;
    CHECK(R.Place(Kind::Drum,-90.,220.));
    // Invalid geometry can be blocked at placement or at reeving.
    if (!R.Place(Kind::Guide,0.,GuideZ)) return;
    if (Block && !R.Place(Kind::Block,20.,60.)) return;
    if (!R.Place(Kind::Load,LoadY,30.)) return;
    if (Block && AnchorY!=0. && !R.Place(Kind::Anchor,AnchorY,220.)) return;
    CHECK(!R.Reeve() && !R.Drive(1) && !R.InputJ);
}
}

int main()
{
    Rig Bare;
    CHECK(Bare.Place(Kind::Drum,0.,220.));
    CHECK(!Bare.Place(Kind::Guide,0.,220.) && !Bare.Reeve());
    BadRoute(190.,10.,false,0.); // no common horizontal run
    BadRoute(220.,40.,false,0.); // line misses load
    BadRoute(220.,20.,true,0.);  // no dead end
    BadRoute(220.,20.,true,60.); // anchor misses the moving block tangent
    BadRoute(220.,50.,true,30.); // load not under block
    Overloaded(16.,false);
    Overloaded(32.,false);
    Overloaded(32.,true);
    Cycle(false,false,1.);
    for (double Side : {-1.,1.})
    {
        Cycle(true,false,Side);
        Cycle(true,true,Side);
    }

    Rig A,B,C;
    for (Rig* R : {&A,&B,&C})
    {
        Fit(*R,16.,true,true);
        CHECK(R->Drive(1));
    }
    Step(A,90);
    Step(B,180,Dt*.5);
    Step(C,45,Dt*2.);
    for (Rig* R : {&B,&C})
        CHECK(Near(A.LiftCm,R->LiftCm) && Near(A.TravelCm,R->TravelCm) && Near(A.TensionN,R->TensionN) &&
              Near(A.InputJ,R->InputJ) && Near(A.HeatJ,R->HeatJ));
    CHECK(Near(A.TravelCm,41.25) && Near(A.LiftCm,20.625));

    const double Before=A.InputJ;
    CHECK(!A.Advance(-Dt) && !A.Advance(std::numeric_limits<double>::infinity()));
    A.MassKg=8.;
    CHECK(!A.Advance(Dt) && A.InputJ==Before && Near(A.LiftCm,20.625));
    A.MassKg=16.;
    Step(A,1,15.); // crossing the upper stop charges only the actual travel
    CHECK(!A.Motion && !A.Drive(1) && Near(A.LiftCm,A.RiseCm));
    const double Ideal=18.*G*A.RiseCm*.01/(.94*.94);
    CHECK(A.InputJ>=Ideal-1.e-7 && A.InputJ<Ideal+.1 && !A.KineticJ());
    CHECK(A.Drive(-1));
    Step(A,1,15.);
    CHECK(!A.Motion && Near(A.SlackCm,20.) && Near(A.InputJ,A.HeatJ));
    CHECK(A.Release() && !A.Line && A.Remove(Kind::Anchor));

    Rig Heavy;
    Fit(Heavy,11.9,true,false);
    CHECK(Heavy.Drive(1));
    Step(Heavy,12);
    CHECK(Heavy.AccelMs2>0. && Heavy.AccelMs2<1.2 && Heavy.SpeedMs<.12);
    CHECK(Near(Heavy.TensionN+2.5*Heavy.AccelMs2,125.));
}
