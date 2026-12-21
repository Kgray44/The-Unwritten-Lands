#include "LineDrive.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace Ingenuity::LineV1;
constexpr double G=9.80665,Kg=80.,Dt=MaxStepS;
constexpr Point Flat{0.,0.,1.},GradeNormal{-.28,0.,.96},Uphill{.96,0.,.28};
constexpr Profile Winch{.05,110.,60.,1500.,.8,3200.,450.,2.4,1.,.1,.003};
#define PLANE(C) do { if (!(C)) { std::fprintf(stderr,"ground %d %s\n",__LINE__,#C);std::exit(1); } } while(false)
struct Pull
{
    Line Rope;
    Drive Motor;
    Frame F;
    Pull(Point Axis,Point Normal,double Paid=4.)
    {
        F.A.Mount={1,1,1,{},{}};
        F.A.Motion=Mobility::Free;
        F.A.AccelerationMs2={0.,0.,-G};
        F.A.InverseKg=1./Kg;
        F.B.Mount={2,2,1,{},Axis*400.};
        F.B.Motion=Mobility::Fixed;
        Sample S{{{98,65,3,2,7},1,1},F.A.Mount,F.B.Mount,Paid};
        PLANE(Rope.Create(S,30.).Ok);
        ++S.Tag.Step;
        ++S.Tag.Route;
        ++S.B.Component;
        F.B.Mount=S.B;
        PLANE(Rope.Latch(S).Ok && Motor.Attach(Rope,Winch).Ok);
        F.Tag=S.Tag;
        ++F.Tag.Step;
        F.GroundNormal=Normal;
        F.PathClear=true;
        F.Intent=Command::Wind;
        F.Seconds=Dt;
        F.AvailableJ=100.;
    }
    Point After(const Proposal& P) const
    {
        return F.A.VelocityMs+F.A.AccelerationMs2*P.Seconds+(P.A.ImpulseNs+P.A.GroundNs)*F.A.InverseKg;
    }
    Proposal Step()
    {
        const auto P=Motor.Propose(Rope,F);
        PLANE(P.Ticket && !P.EndsLine() && !P.GroundLifted && P.Seconds==Dt);
        const auto N=F.GroundNormal;
        const auto V=After(P);
        PLANE(std::abs(P.A.TravelM.Dot(N))<1.e-10 && std::abs(V.Dot(N))<1.e-8);
        PLANE(P.A.GroundNs.Dot(N)>=0. && P.B.GroundNs==Point{});
        PLANE((P.A.ImpulseNs+P.B.ImpulseNs).Size()<1.e-10);
        const auto Old=F.A.VelocityMs;
        const double Body=.5*Kg*(V.Dot(V)-Old.Dot(Old))+Kg*G*P.A.TravelM.Z;
        PLANE(std::abs(Body-P.BodyJ)<1.e-7 && P.InputJ<=F.AvailableJ);
        Acceptance R{P.Tag,P.Ticket,P.A,P.B,P.InputJ};
        R.A.GroundNs.Z+=.1;
        PLANE(!Motor.Commit(Rope,R).Ok);
        R.A=P.A;
        PLANE(Motor.Commit(Rope,R).Ok && !Motor.Commit(Rope,R).Ok);
        PLANE(std::abs(Motor.Read().BalanceJ())<1.e-8);
        F.A.Mount=Rope.Read().Current.A;
        F.A.VelocityMs=V;
        F.AvailableJ-=P.InputJ;
        ++F.Tag.Step;
        return P;
    }
    void Separate()
    {
        const auto Before=Rope.Read().Current.Tag;
        const auto No=Motor.Propose(Rope,F);
        PLANE(!No.Ticket && No.GroundLifted && No.Status==Response::Unavailable);
        PLANE(Before==Rope.Read().Current.Tag && !Motor.Read().InputJ);
        F.GroundNormal={};
        const auto Free=Motor.Propose(Rope,F);
        PLANE(Free.Ticket && !Free.EndsLine() && Free.A.GroundNs==Point{} && Free.A.TravelM.Z>0.);
        PLANE(Motor.Cancel(Free.Tag,Free.Ticket).Ok && !Motor.Read().InputJ);
    }
};
}

int main()
{
    Pull Grade(Uphill,GradeNormal);
    const auto First=Grade.Step();
    PLANE(std::abs(First.TensionN-Kg*(.28*G+2.4))<1.e-5);
    PLANE(std::abs(First.A.GroundNs.Dot(GradeNormal)-Kg*.96*G*Dt)<1.e-7);
    for (int I=0;I<23;++I) Grade.Step();
    PLANE(Grade.F.A.Mount.WorldCm.Z>1.);
    Pull Rest(Uphill,GradeNormal);
    Rest.F.Intent=Command::Brake;
    const auto Held=Rest.Step();
    PLANE(std::abs(Held.TensionN-Kg*.28*G)<1.e-5 && !Held.InputJ && Held.A.TravelM.Size()<1.e-10);
    Pull Slack(Uphill,GradeNormal,5.);
    Slack.F.Intent=Command::Brake;
    const auto Loose=Slack.Step();
    PLANE(!Loose.TensionN && Loose.A.TravelM.Dot(Uphill)<0. && !Loose.InputJ);
    Pull Vertical(Flat,Flat);
    Vertical.Separate();
    // The catch pulls upward even when the later gravity impulse could
    // hide it in a whole-step sum. Retry from the exact same tag.
    Pull Catch({.6,0.,.8},Flat);
    Catch.F.Intent=Command::Brake;
    Catch.F.A.VelocityMs={-.05,0.,0.};
    Catch.Separate();
    // Isolate winding overspeed from a genuine separating-body catch.
    // A approaches a stationary upper anchor while a short slack tail
    // winds in. Only the supported case may brake out the upward kick.
    for (bool Supported:{true,false})
    {
        Pull Tail({.8,0.,.6},Flat,4.00003);
        Tail.F.A.VelocityMs={.001,0.,0.};
        const auto End=Tail.Motor.Propose(Tail.Rope,Tail.F);
        PLANE(End.Ticket && End.Seconds>0. && End.Seconds<Dt && !End.TensionN);
        PLANE(End.A.ImpulseNs==Point{} && End.RateMs>.005 && End.RotorJ>0.);
        const auto V=Tail.After(End);
        PLANE(Tail.Motor.Commit(Tail.Rope,{End.Tag,End.Ticket,End.A,End.B,End.InputJ}).Ok);
        PLANE(Tail.Rope.Read().SlackM<=1.e-9);
        Tail.F.A.Mount=Tail.Rope.Read().Current.A;
        Tail.F.A.VelocityMs=V;
        Tail.F.AvailableJ-=End.InputJ;
        ++Tail.F.Tag.Step;
        if (!Supported) Tail.F.GroundNormal={};
        const auto Span=Tail.F.B.Mount.WorldCm-Tail.F.A.Mount.WorldCm;
        const double Closing=(Span*(1./Span.Size())).Dot(V);
        PLANE(Closing>0. && Closing<End.RateMs);
        if (Supported)
        {
            const auto Restart=Tail.Step();
            const double Ratio=Closing/End.RateMs;
            const double Lost=End.RotorJ*(1.-Ratio*Ratio);
            PLANE(Restart.A.CatchNs==Point{} && Restart.TensionN>0. && Restart.A.GroundNs.Z>0.);
            PLANE(std::abs(Restart.RateMs-Closing-Winch.AccelMs2*Dt)<1.e-10);
            PLANE(std::abs(Restart.HeatJ-Lost-Restart.BodyJ*(1./Winch.Efficiency-1.))<1.e-9);
            PLANE(Restart.InputJ>Restart.BodyJ && Tail.Motor.Read().ImpactJ==0.);
            for (int I=0;I<8;++I) Tail.Step();
        }
        else
        {
            const auto Flight=Tail.Motor.Propose(Tail.Rope,Tail.F);
            PLANE(Flight.Ticket && Flight.A.CatchNs.Z>0. && Flight.ImpactJ>0.);
            PLANE(Flight.A.GroundNs==Point{} && Flight.A.TravelM.Z<0.);
            PLANE(Tail.Motor.Cancel(Flight.Tag,Flight.Ticket).Ok);
        }
    }
    Pull Bad(Uphill,GradeNormal);
    auto Invalid=Bad.F;
    Invalid.GroundNormal=GradeNormal*2.;
    PLANE(!Bad.Motor.Propose(Bad.Rope,Invalid).Ticket);
    Invalid=Bad.F;
    Invalid.A.VelocityMs=GradeNormal*.01;
    PLANE(!Bad.Motor.Propose(Bad.Rope,Invalid).Ticket);
    Invalid=Bad.F;
    Invalid.A.InvPrincipal.Z=.1;
    PLANE(!Bad.Motor.Propose(Bad.Rope,Invalid).Ticket);
    std::printf("ground grade first N=%.8f held N=%.8f rise cm=%.8f input J=%.8f balance J=%.3g\n",
        First.TensionN,Held.TensionN,Grade.F.A.Mount.WorldCm.Z,Grade.Motor.Read().InputJ,Grade.Motor.Read().BalanceJ());
}
