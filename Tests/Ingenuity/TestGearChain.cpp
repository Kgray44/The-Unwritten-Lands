#include "WorkshopDrive.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define STACK_OK(X) do { if (!(X)) { std::fprintf(stderr,"gear stack %d: %s\n",__LINE__,#X); std::exit(1); } } while (false)

static void Exercise(int Teeth)
{
    const Grant G{173,51,Access::Edit};
    const auto Host=std::make_unique<Workbench>();
    auto& W=*Host;
    W.Refresh(G);
    const auto& L=W.View.Installed;
    auto Fit=[&](Request Q)
    {
        const auto Offer=W.Preview(G,W.View.Seen,Q);
        if (Offer.State.Status!=Result::Preview)
            std::fprintf(stderr,"after %d parts and %d wires: %s\n",L.Count,L.Wires,Offer.State.Detail);
        STACK_OK(Offer.State.Status==Result::Preview && Offer.Key.Sequence);
        STACK_OK(W.Submit(G,Offer.Key).Status==Result::Committed);
        return Offer.Item;
    };
    auto Put=[&](Kind K,double Y,double X,int Count=20,double PhaseRad=0.)
    {
        Part P=Make(K,Count);
        P.Pos={X,Y,142.};
        P.Spin=PhaseRad;
        return Fit(Placement{P});
    };
    auto PartAt=[&](Id Key)
    {
        const int I=L.Index(Key);
        STACK_OK(I>=0);
        return L.Parts[I];
    };
    const double A=-80.,B=A+Teeth+20.,C=B+80.;
    for (double Y:{A,B,C})
    {
        Put(Kind::Bearing,Y,35.);
        Put(Kind::Shaft,Y,0.);
    }
    const Id Crank=Put(Kind::Crank,A,-27.);
    const Id Driver=Put(Kind::Gear,A,0.,Teeth);
    const Id Follower=Put(Kind::Gear,B,0.,20,Tau/40.);
    const auto Contact=Compare(PartAt(Driver),PartAt(Follower));
    const double Ratio=-double(Teeth)/20.;
    STACK_OK(Contact.Status==State::Good && Contact.Ratio==Ratio && Contact.Contact.Overlap==8.);
    auto Clash=PartAt(Follower);
    Clash.Spin=0.;
    STACK_OK(Compare(PartAt(Driver),Clash).Status==State::Block);
    auto Rim=Make(Kind::Sprocket);
    Rim.Pos={0.,B,142.};
    const auto Blocked=W.Preview(G,W.View.Seen,Placement{Rim});
    STACK_OK(!Blocked.Key.Sequence && Blocked.State.Why==Reason::Collision && L.Count==9);
    const Id In=Put(Kind::Sprocket,B,-14.),Out=Put(Kind::Sprocket,C,-14.);
    const Id Chain=Fit(Loop{0,2,{In,Out}});
    const auto Path=L.EvaluatePath(L.Paths[0]);
    STACK_OK(LoopOn(L,In)==Chain && LoopOn(L,Out)==Chain && Path.Valid && Path.Engaged);
    STACK_OK(Path.Links==60 && Path.Rest==240. && Path.SlackCm<1.e-7);
    const Id Gen=Put(Kind::Generator,C,-27.),Lamp=Put(Kind::Lamp,165.,33.);
    Fit(Wire{0,Gen,Lamp,0,0});
    Fit(Wire{0,Lamp,Gen,1,1});
    auto Act=[&](Operation Op,Id Key=0)
    {
        const auto ResultOfAct=W.Act(G,W.View.Seen,Op,Key);
        STACK_OK(ResultOfAct.Status==Result::Committed);
    };
    auto Step=[&](){ for (int I=0;I<240;++I) W.Advance(G,1./120.); };
    auto Run=[&](bool Coupled)
    {
        const double Before=W.C.Power.LightJ;
        Act(Operation::Crank);
        Step();
        auto Speed=[&](Id Key){return W.View.Inspect(Key).Measures.RadPerSec;};
        const auto Input=Speed(Crank),Mid=Speed(In),End=Speed(Gen);
        const auto Watt=W.View.Inspect(Lamp).Measures.LampW;
        STACK_OK(Input && *Input>0. && Mid && std::abs(*Mid / *Input-Ratio)<1.e-8);
        STACK_OK(!W.View.Overload && Watt && Compare(PartAt(Driver),PartAt(Follower)).Connected());
        if (Coupled)
        {
            STACK_OK(End && std::abs(*End / *Input-Ratio)<1.e-8 && *Watt>0. && W.C.Power.LightJ>Before);
            STACK_OK(W.View.TractionN[0] && std::abs(*W.View.TractionN[0])>1.e-6);
        }
        else STACK_OK(!End && *Watt==0. && Before==W.C.Power.LightJ);
        std::printf("%d:20 centre=%.2f chain=%d inlet=%.6f outlet=%.6f rad/s load=%.6f W residual=%.9g J\n",
            Teeth,Contact.Radial,L.Routes,*Input,End.value_or(0.),*Watt,W.C.Power.Balance(W.C.Network));
        Act(Operation::Crank);
        Step();
        STACK_OK(!W.C.Power.Turning && !W.C.Power.Trip && std::abs(W.C.Power.Balance(W.C.Network))<1.e-7);
    };
    Run(true);
    Act(Operation::Remove,Chain);
    STACK_OK(!L.Routes && L.Wires==2);
    Run(false);
    Act(Operation::Undo);
    STACK_OK(LoopOn(L,Out)==Chain);
    Run(true);
}

int main()
{
    Exercise(20);
    Exercise(40);
}
