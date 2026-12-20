// C++20. A measured join is a host precondition. This exercises only
// the drive contract on a synthetic pair with Bower-like gradients.
#include "LineDrive.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace Ingenuity::LineV1;
#define JOIN_OK(...) do { if (!(__VA_ARGS__)) { std::fprintf(stderr,"join failed %d\n",__LINE__); std::exit(1); } } while(false)
constexpr double Mass=100.,G=9.8;
constexpr Profile Gear{.05,110.,60.,1500.,.8,3200.,450.,2.4,1.,.1,.003};
Point Unit(Point P) {return P*(1./P.Size());}

struct Rolling
{
    Line Cable;
    Drive Motor;
    Frame F;
    Rolling(double Slack,double H,double T,Command Cmd)
    {
        const Point N=Unit({.11,-.025,1.});
        F.GroundNormal=N;
        F.GroundJoin={Unit({.11,.007,1.}),T};
        F.Intent=Cmd;
        F.Seconds=H;
        F.AvailableJ=10.;
        F.PathClear=true;
        F.A.Mount={91,3,1,{},{}};
        F.B.Mount={92,4,1,{},{0.,-80.,60.}};
        F.A.Motion=Mobility::Free;
        F.B.Motion=Mobility::Fixed;
        F.A.InverseKg=1./Mass;
        F.A.VelocityMs=Unit({.6,-1.,-.091})*1.2559959;
        F.A.AccelerationMs2={0.,0.,-G};
        F.A.OffsetM={.105,-.61595,.72723};
        Sample S{{{1,2,3,4,5},195,1},F.A.Mount,F.B.Mount,1.+Slack};
        JOIN_OK(Cable.Create(S,12.).Ok);
        ++S.Tag.Step;
        JOIN_OK(Cable.Latch(S).Ok && Motor.Attach(Cable,Gear).Ok);
        F.Tag=S.Tag;
        ++F.Tag.Step;
    }
    void Denied(const Frame& Bad)
    {
        const auto Before=Cable.Read();
        const auto P=Motor.Propose(Cable,Bad);
        JOIN_OK(!P.Ticket && !P.GroundLifted && !P.InputJ && !P.Seconds);
        JOIN_OK(Cable.Read()==Before && Motor.Read().Tag==Before.Current.Tag && !Motor.Read().InputJ);
    }
    void Cross()
    {
        const auto Original=Cable.Read();
        Frame Flat=F;
        Flat.GroundJoin={};
        const auto One=Motor.Propose(Cable,Flat);
        JOIN_OK(One.Ticket && !One.A.JoinImpactNs.Size() && Motor.Cancel(One.Tag,One.Ticket).Ok);
        const auto P=Motor.Propose(Cable,F);
        JOIN_OK(P.Ticket && P.Seconds==F.Seconds && !P.GroundLifted && P.Ticket!=One.Ticket);
        JOIN_OK(P.PaidM==One.PaidM && P.InputJ==One.InputJ && P.RotorJ==One.RotorJ);
        JOIN_OK(P.A.ImpulseNs==Point{} && P.A.CatchNs==Point{} && P.B.ImpulseNs==Point{} && !P.TensionN);
        const auto N=F.GroundNormal,M=F.GroundJoin.Normal;
        const double T=F.GroundJoin.Seconds,U=F.Seconds-T;
        const auto V=F.A.VelocityMs,Gv=F.A.AccelerationMs2;
        const auto Incoming=V+(Gv-N*Gv.Dot(N))*T;
        const double Hit=-Incoming.Dot(M);
        const double Loss=.5*Mass*Hit*Hit;
        JOIN_OK(Hit>0. && (P.A.JoinImpactNs-M*(Mass*Hit)).Size()<1.e-9);
        JOIN_OK(std::abs(P.A.JoinTravelM.Dot(N))<1.e-10 && std::abs((P.A.TravelM-P.A.JoinTravelM).Dot(M))<1.e-10);
        const auto Final=V+Gv*F.Seconds+P.A.GroundNs*(1./Mass);
        JOIN_OK(std::abs(Final.Dot(M))<1.e-9 && std::abs(P.ImpactJ-Loss)<1.e-9);
        JOIN_OK((P.A.JoinTravelM-(V+Incoming)*(.5*T)).Size()<1.e-10);
        JOIN_OK((P.A.TravelM-P.A.JoinTravelM-(Incoming+M*Hit+Final)*(.5*U)).Size()<1.e-10);
        const double Body=Mass*(.5*(Final.Dot(Final)-V.Dot(V))+G*P.A.TravelM.Z);
        JOIN_OK(std::abs(Body+Loss)<1.e-8 && std::abs(P.BodyJ-Body)<1.e-8);
        JOIN_OK(std::abs(P.HeatJ-One.HeatJ-Loss)<1.e-9);
        Acceptance R{P.Tag,P.Ticket,P.A,P.B,P.InputJ};
        R.A.JoinTravelM.Z+=.0001;
        JOIN_OK(!Motor.Commit(Cable,R).Ok && Cable.Read()==Original);
        R.A=P.A;
        R.A.JoinImpactNs={};
        JOIN_OK(!Motor.Commit(Cable,R).Ok && Cable.Read()==Original);
        R.A=P.A;
        JOIN_OK(Motor.Commit(Cable,R).Ok && !Motor.Commit(Cable,R).Ok);
        JOIN_OK(Cable.Read().SlackM>0. && std::abs(Motor.Read().BalanceJ())<1.e-8);
        JOIN_OK((Cable.Read().Current.A.WorldCm-P.A.TravelM*100.).Size()<1.e-8);
        // Continue on the measured second face without replaying impact.
        F.A.Mount=Cable.Read().Current.A;
        F.A.VelocityMs=Final;
        F.GroundNormal=M;
        F.GroundJoin={};
        F.AvailableJ-=R.DebitJ;
        ++F.Tag.Step;
        const auto Next=Motor.Propose(Cable,F);
        JOIN_OK(Next.Ticket && !Next.ImpactJ && Next.A.JoinImpactNs==Point{} && Next.A.GroundNs.Dot(M)>0.);
    }
};
}
int main()
{
    for (double H:{MaxStepS,1./144.,.002})
        for (double Part:{0.,.25,.5,1.})
            for (auto Cmd:{Command::Brake,Command::Wind,Command::PayOut})
                Rolling(.291162559,H,Part*H,Cmd).Cross();
    for (double Slack:{0.,.001,.020})
    {
        Rolling Tight(Slack,MaxStepS,.002,Command::Wind);
        Tight.Denied(Tight.F);
    }
    Rolling R(.29,MaxStepS,.002,Command::Brake);
    auto F=R.F;
    F.GroundJoin.Normal=Unit({.11,-.05,1.}); R.Denied(F); // departure
    F.GroundJoin.Normal=Unit({.11,.15,1.}); R.Denied(F); // excessive turn
    F.GroundJoin.Normal={}; R.Denied(F);
    F=R.F; F.GroundJoin.Seconds=-.001; R.Denied(F);
    F=R.F; F.GroundJoin.Seconds=.01; R.Denied(F);
    F=R.F; F.GroundNormal={}; R.Denied(F);
    F=R.F; F.B.Motion=Mobility::Free; F.B.InverseKg=.01; R.Denied(F);
    F=R.F; F.A.AccelerationMs2.Z=G; R.Denied(F);
    R.Cross();
    // Obstruction terminates the line before a stale join can be used.
    Rolling Wall(.29,MaxStepS,.002,Command::Wind);
    Wall.F.PathClear=false;
    const auto Hit=Wall.Motor.Propose(Wall.Cable,Wall.F);
    JOIN_OK(Hit.Ticket && Hit.Status==Response::Obstructed && !Hit.InputJ && !Hit.Seconds);
    JOIN_OK(Wall.Motor.Commit(Wall.Cable,{Hit.Tag,Hit.Ticket,Hit.A,Hit.B,0.}).Ok);
    JOIN_OK(!Wall.Cable.Read().Live() && !Wall.Motor.Read().InputJ);
    std::puts("ground join travel, passive impact, drum work and atomic receipt OK");
}
