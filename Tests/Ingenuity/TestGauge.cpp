#include "WorkshopDrive.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define SIZE_OK(X) do { if (!(X)) {std::fprintf(stderr,"Gauge %d: %s\n",__LINE__,#X);std::exit(1);} } while(false)

int main()
{
    const Grant G{14,15,Access::Edit};
    const auto Ptr=std::make_unique<Workbench>();
    auto& W=*Ptr;
    W.Refresh(G);
    const auto& Seen=W.View.Seen;
    const auto& L=W.View.Installed;
    auto Act=[&](Operation What,Id Item=0)
    {
        SIZE_OK(W.Act(G,Seen,What,Item).Status==Result::Committed);
    };
    auto Fit=[&](Request Q)
    {
        const auto P=W.Preview(G,Seen,Q);
        SIZE_OK(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        return P.Item;
    };
    Act(Operation::Starter);
    auto Switch=Make(Kind::Switch),Bulb=Make(Kind::Lamp);
    Switch.Pos={33.,55.,205.}; Bulb.Pos={33.,125.,145.};
    const auto Gen=L.Parts[7].Id,S=Fit(Placement{Switch}),Lamp=Fit(Placement{Bulb});
    Fit(Wire{0,Gen,S,0,0});
    Fit(Wire{0,S,Lamp,1,0});
    const Id Target=Fit(Wire{0,Lamp,Gen,1,1});
    const auto Stock=L.Cables;
    auto Advance=[&](int Frames){for(int I=0;I<Frames;++I) W.Advance(G,1./60.);};
    Act(Operation::Switch,S);
    Advance(60);
    auto Read=[&](){return MeasureLead(G,W.C,W.Blade,Seen,Target);};
    auto Gauge=[&](int Steps)
    {
        Layout Next;
        const auto Old=Seen;
        SIZE_OK(W.CheckLead(G,Seen,Target,Steps,Next,true).Status==Result::Available);
        SIZE_OK(W.AdjustLead(G,Seen,Target,Steps,true).Status==Result::Committed);
        SIZE_OK(W.AdjustLead(G,Old,Target,Steps,true).Why==Reason::Stale);
        SIZE_OK(L.Cables==Next.Cables);
        auto Same=L.Cables;
        Same[2].Stock=Stock[2].Stock;
        SIZE_OK(Same==Stock);
    };
    auto Measure=[&](double Area,double Jacket)
    {
        const auto Cold=Read();
        SIZE_OK(Cold.AreaMM2==Area && Cold.DiameterMM==Jacket && Cold.CutCm==Stock[2].CutCm);
        SIZE_OK(std::abs(Cold.Ohms-.0172*.01*Cold.CutCm/Area)<1.e-10);
        WireDetail::Lead Route;
        SIZE_OK(Route.Set(L.Parts[L.Index(Lamp)],L.Parts[L.Index(Gen)],Cold.Connection));
        SIZE_OK(Route.JacketCm==Jacket/20.);
        Act(Operation::Crank);
        Advance(300);
        const auto Live=Read();
        SIZE_OK(Live.LossW && Live.DropV && Live.Amps && *Live.LossW>0.);
        SIZE_OK(std::abs(*Live.LossW-(*Live.Amps)*(*Live.DropV))<1.e-9);
        const auto Watt=W.View.Inspect(Lamp).Measures.LampW;
        SIZE_OK(Watt && *Watt>0. && !W.View.Overload);
        SIZE_OK(W.AdjustLead(G,Seen,Target,1,true).Why==Reason::Moving);
        std::printf("gauge %.2f mm2 jacket %.1f mm cut %.4f cm R %.8f ohm I %.7f A loss %.8f W lamp %.6f W\n",
            Area,Jacket,Live.CutCm,Live.Ohms,*Live.Amps,*Live.LossW,*Watt);
        Act(Operation::Crank);
        Advance(120);
        SIZE_OK(!W.C.Power.Turning && std::abs(W.C.Power.Balance(W.C.Network))<1.e-7);
        return *Live.LossW;
    };
    SIZE_OK(W.AdjustLead(G,Seen,Target,0,true).Why==Reason::BadGeometry);
    SIZE_OK(W.AdjustLead({14,15,Access::Inspect},Seen,Target,1,true).Why==Reason::ReadOnly);
    SIZE_OK(Read().Ohms==Copper::LeadOhmPerM*.01*Stock[2].CutCm);
    const auto Legacy=Measure(.86,7.8);
    Gauge(-1);
    SIZE_OK(W.AdjustLead(G,Seen,Target,-1,true).Why==Reason::Limit);
    const auto Fine=Measure(.5,5.6);
    Act(Operation::Undo);
    SIZE_OK(L.Cables==Stock);
    Gauge(1);
    SIZE_OK(W.AdjustLead(G,Seen,Target,1,true).Why==Reason::Limit);
    const auto Heavy=Measure(2.5,10.4);
    SIZE_OK(Fine>Legacy && Legacy>Heavy);
    Act(Operation::Undo);
    SIZE_OK(L.Cables==Stock && std::abs(Measure(.86,7.8)-Legacy)<1.e-8);
    Act(Operation::Redo);
    SIZE_OK(Read().AreaMM2==2.5);
    auto Invalid=L;
    Invalid.Cables[2].Stock=static_cast<Copper::Grade>(250);
    SIZE_OK(!Invalid.WireClear(Invalid.Cables[2]));
}
