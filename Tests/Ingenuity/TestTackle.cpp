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
        CHECK(Near(R.Balance(),0.) && Near(R.InputJ-R.HeatJ,Weight*R.LiftCm*.01));
        if (R.SlackCm>0.) CHECK(!R.LiftCm && !R.TensionN && R.InputJ==Input);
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
    Step(R,60);
    CHECK(Near(R.TravelCm,30.) && Near(R.LiftCm,30./R.Falls));
    CHECK(Near(R.TensionN,Pull) && Pull<=125. && Near(R.InputJ,Pull*.30));
    CHECK(!R.Place(Kind::Anchor,100.,220.));
    CHECK(!R.Remove(Kind::Load) && !R.Reeve());
    CHECK(R.Drive(0));
    CHECK(!R.Release() && Near(R.TensionN,Weight/R.Falls));
    const double Held=R.LiftCm,Work=R.InputJ;
    Step(R,90);
    CHECK(R.LiftCm==Held && R.InputJ==Work);

    // At least 90 cm of lift, regardless of mechanical advantage.
    CHECK(R.Drive(1));
    Step(R,180*R.Falls-60);
    CHECK(Near(R.LiftCm,90.) && Near(R.InputJ,.90*Weight/Efficiency));
    const double Paid=R.InputJ;
    CHECK(R.Drive(-1));
    Step(R,180*R.Falls);
    CHECK(Near(R.LiftCm,0.) && Near(R.SlackCm,0.) && Near(R.HeatJ,Paid));
    CHECK(R.Drive(-1));
    Step(R,70);
    CHECK(Near(R.SlackCm,20.) && !R.TensionN && Near(R.InputJ,Paid));
    CHECK(!R.Motion && !R.Drive(-1));
    CHECK(R.Drive(1));
    Step(R,40);
    CHECK(Near(R.SlackCm,0.) && Near(R.LiftCm,0.) && Near(R.InputJ,Paid));
    Step(R,1);
    CHECK(Near(R.TravelCm,.5) && Near(R.InputJ-Paid,.005*Pull));
    std::printf("Guide %d falls %d side %+.0f pull %.6f N, 90 cm input %.9f J\n",
                int(Guide),R.Falls,Side,Pull,Paid);
}

void Overloaded(double Kg,bool Block)
{
    Rig R;
    Fit(R,Kg,true,Block);
    CHECK(!R.Drive(1));
    Step(R,90);
    CHECK(!R.LiftCm && !R.InputJ && !R.HeatJ && !R.TensionN);
    CHECK(R.Drive(-1));
    Step(R,10);
    CHECK(Near(R.SlackCm,5.) && !R.TensionN && !R.InputJ);
    CHECK(!R.Drive(1) && !R.Motion);
    Step(R,20);
    CHECK(Near(R.SlackCm,5.) && !R.TensionN && !R.InputJ);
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
    CHECK(Near(A.TravelCm,45.) && Near(A.LiftCm,22.5));

    const double Before=A.InputJ;
    CHECK(!A.Advance(-Dt) && !A.Advance(std::numeric_limits<double>::infinity()));
    A.MassKg=8.;
    CHECK(!A.Advance(Dt) && A.InputJ==Before && Near(A.LiftCm,22.5));
    A.MassKg=16.;
    Step(A,1,15.); // crossing the upper stop charges only the actual travel
    CHECK(!A.Motion && !A.Drive(1) && Near(A.LiftCm,A.RiseCm));
    CHECK(Near(A.InputJ,18.*G*A.RiseCm*.01/(.94*.94)));
    CHECK(A.Drive(-1));
    Step(A,1,15.);
    CHECK(!A.Motion && Near(A.SlackCm,20.) && Near(A.InputJ,A.HeatJ));
    CHECK(A.Release() && !A.Line && A.Remove(Kind::Anchor));
}
