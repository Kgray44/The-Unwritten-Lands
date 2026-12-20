#include "WorkshopDrive.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define CHECKED(X) do { if (!(X)) {std::fprintf(stderr,"Cable meter %d: %s\n",__LINE__,#X);std::exit(1);} } while (false)
static bool Close(double A,double B) {return std::abs(A-B)<1.e-8;}

int main()
{
    const Grant G{41,57,Access::Edit};
    auto Host=std::make_unique<Workbench>();
    auto& W=*Host;
    W.Refresh(G);
    auto Act=[&](Operation Op,Id Which=0)
    {
        CHECKED(W.Act(G,W.View.Seen,Op,Which).Status==Result::Committed);
    };
    auto Fit=[&](Request Q)
    {
        const auto P=W.Preview(G,W.View.Seen,Q);
        CHECKED(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        return P.Item;
    };
    auto Meter=[&](Id Item){return MeasureLead(G,W.C,W.Blade,W.View.Seen,Item);};
    Act(Operation::Starter);
    const auto Dynamo=W.View.Installed.Parts[7].Id;
    auto Switch=Make(Kind::Switch);
    Switch.Pos={33.,55.,205.};
    const Id S=Fit(Placement{Switch});
    const Id Feed=Fit(Wire{0,Dynamo,S,0,0});
    auto Load=[&](double Z)
    {
        auto P=Make(Kind::Lamp);
        P.Pos={33.,125.,Z};
        const Id Bulb=Fit(Placement{P});
        const Id Cord=Fit(Wire{0,Bulb,S,0,1}); // reverse probe direction
        Fit(Wire{0,Bulb,Dynamo,1,1});
        return Cord;
    };
    const auto A=Load(145.);
    const auto Idle=Meter(A);
    CHECKED(Idle.State.Status==Result::Available && Idle.Amps && *Idle.Amps==0.);
    CHECKED(Idle.Connection.Id==A && Idle.CutCm>0. && Idle.SlackCm>0. && Idle.SlackCm<5.);
    CHECKED(Close(Idle.Ohms,Idle.CutCm*.01*.02));
    const auto Seen=W.View.Seen;
    int Reads=0;
    auto Live=[&](int Slot,Polyline& Points,double& Slack)->Reply
    {
        ++Reads;
        CHECKED(W.C.Built.Cables[Slot].Id==A);
        Points=Idle.PointsCm;
        Points[8].Z+=.8;
        Slack=Idle.SlackCm;
        return {Result::Available,Reason::None,"Moving cable"};
    };
    const auto Moving=MeasureLeadWith(G,W.C,W.Blade,Seen,A,Live);
    CHECKED(Reads==1 && Close(Moving.PointsCm[8].Z,Idle.PointsCm[8].Z+.8));
    CHECKED(Moving.Ohms==Idle.Ohms && Moving.Amps==Idle.Amps && Moving.SlackCm==Idle.SlackCm);
    const auto Missing=MeasureLeadWith(G,W.C,W.Blade,Seen,A,[](int,Polyline&,double&)->Reply
        {return {Result::Pending,Reason::Busy,"Updating wire"};});
    CHECKED(Missing.State.Status==Result::Pending && !Missing.Item && !Missing.Amps);
    const auto Before=W.View.Installed.Cables;
    CHECKED(W.AdjustLead(G,Seen,A,-1).Why==Reason::Slack);
    CHECKED(W.AdjustLead(G,Seen,A,2).Status==Result::Rejected);
    CHECKED(W.AdjustLead({41,57,Access::Inspect},Seen,A,1).Why==Reason::ReadOnly);
    CHECKED(W.AdjustLead(G,Seen,S,1).Status==Result::Rejected);
    CHECKED(W.View.Installed.Cables==Before && W.View.Seen==Seen);
    CHECKED(W.AdjustLead(G,Seen,A,1).Status==Result::Committed);
    CHECKED(W.AdjustLead(G,Seen,A,1).Why==Reason::Stale);
    CHECKED(MeasureLeadWith(G,W.C,W.Blade,Seen,A,Live).State.Why==Reason::Stale && Reads==1);
    const auto Longer=Meter(A);
    CHECKED(Close(Longer.CutCm,Idle.CutCm+5.) && Close(Longer.SlackCm,Idle.SlackCm+5.));
    CHECKED(Close(Longer.Ohms-Idle.Ohms,.001) && Longer.Item==Idle.Item);
    CHECKED(MeasureLead(G,W.C,W.Blade,Seen,A).State.Why==Reason::Stale);
    Act(Operation::Undo);
    CHECKED(W.View.Installed.Cables==Before);
    Act(Operation::Redo);
    CHECKED(Meter(A).Connection==Longer.Connection);
    CHECKED(W.AdjustLead(G,W.View.Seen,A,-1).Status==Result::Committed);
    CHECKED(Close(Meter(A).CutCm,Idle.CutCm));

    // Two leads at one cursor give two separate stable IDs. One hidden
    // segment must not manufacture another pick.
    LeadPicks Picks;
    const Vec Eye{-590.,0.,163.};
    const auto D=Idle.PointsCm[11]-Eye;
    const auto Add=[&](Id Key,bool Visible)
    {
        Picks.Offer(Key,Idle.PointsCm,Eye,D*(1./D.Norm()),[&](Vec){return Visible;});
    };
    Add(90,false);Add(42,true);Add(16,true);
    CHECKED(Picks.Count==2 && Picks.Pick(0)==16 && Picks.Pick(1)==42 &&
        Picks.Pick(2)==16 && !Picks.Pick(-1));

    const auto B=Load(75.);
    Act(Operation::Switch,S);
    for (int I=0;I<60;++I) W.Advance(G,1./60.);
    Act(Operation::Crank);
    for (int I=0;I<120;++I) W.Advance(G,1./60.);
    const auto Supply=Meter(Feed),First=Meter(A),Second=Meter(B);
    CHECKED(Supply.Amps && First.Amps && Second.Amps && *Supply.Amps>0. && *First.Amps<0. && *Second.Amps<0.);
    CHECKED(Close(*Supply.Amps+*First.Amps+*Second.Amps,0.));
    CHECKED(First.DropV && First.LossW && *First.LossW>0. &&
        Close(*First.DropV,*First.Amps*First.Ohms) && Close(*First.LossW,(*First.DropV)*(*First.Amps)));
    CHECKED(W.AdjustLead(G,W.View.Seen,A,1).Why==Reason::Moving);
    const auto Current=W.View.Inspect(Dynamo).Measures.GeneratorA;
    CHECKED(Current && Close(*Current,*Supply.Amps));
    const auto Speed=W.View.Inspect(Dynamo).Measures.RadPerSec;
    CHECKED(Speed);
    double Watts=(*Current)*(*Current)*(Copper::ArmatureOhm+Copper::SwitchOhm);
    for (int I=0;I<W.C.Built.Wires;++I)
    {
        const auto Branch=Meter(W.C.Built.Cables[I].Id);
        CHECKED(Branch.LossW);
        Watts+=*Branch.LossW;
    }
    for (int I=0;I<W.C.Built.Count;++I) Watts+=W.View.BySlot[I].LampW.value_or(0.);
    CHECKED(Close(Watts,Copper::EmfPerRadS*std::abs(*Speed)*(*Current)));
    std::printf("Parallel branches %.6f = %.6f + %.6f A, closed balance %.8f W\n",
        *Supply.Amps,-*First.Amps,-*Second.Amps,Watts);
    Act(Operation::Crank);
    for (int I=0;I<180;++I) W.Advance(G,1./60.);
    const double Joules=W.C.Power.InputJ;
    Load(220.);
    CHECKED(W.C.Network.Tripped && !Meter(A).Amps && !Meter(B).LossW);
    CHECKED(W.C.Power.InputJ==Joules && std::abs(W.C.Power.Balance(W.C.Network))<1.e-7);
    Act(Operation::Remove,A);
    CHECKED(Meter(A).State.Status==Result::Rejected);
    Act(Operation::Undo);
    CHECKED(Meter(A).Connection.Id==A && W.C.Power.InputJ==Joules);
    std::puts("PASS five cm cuts, KCL, power, polarity, trip, visibility, history and stale controls");
}
