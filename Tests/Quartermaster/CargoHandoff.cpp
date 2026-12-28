#include "../../Source/UnwrittenLands/Quartermaster/CargoHandoff.h"
#include <cassert>
#include <cstdio>
using namespace Quartermaster;
namespace H=Quartermaster::Handoff;

int main()
{
    const PackLimits ample{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    const PackLimits crate{20000,10000,{500,300,200},{500,300,200}};
    PackGraph G{}; G.World=1; G.Revision=1; G.Count=5;
    G.Nodes[0]={1,0,{1000,1000,{100,100,100}},ample,true,false,false};
    G.Nodes[1]={2,0,{1000,1000,{100,100,100}},ample,true,false,false};
    G.Nodes[2]={3,0,{1000,1000,{100,100,100}},ample,true,false,false};
    G.Nodes[3]={4,1,{2000,15000,{500,350,250}},crate,true,false,true};
    G.Nodes[4]={5,4,{4000,5000,{400,250,150}},{},false,false,false};
    const H::Address A{1,8,4,90,91,1,2,3,70,71,72,73,{4,104}};
    const std::vector<ItemRef> Members{{4,104},{5,105}};
    H::Passage P{A,{A,H::End::Release,90,21,31,1,true,true,true,Members},
        {A,H::End::Receive,91,22,32,2,true,true,true,Members},
        {1,8,1,0,1,CargoStep::Lift},{1,8,2,1,2,CargoStep::Land},
        {true,true,true},{true,true,true},Members};
    std::array<ItemHistory,2> Hist{{{1,104,4,60,1,1,74,90},{1,105,5,61,2,1,75,90}}};
    Hist[1].Facts={KnownMass,4000};
    const auto J=PrepareCargo(G,8,4,2,3,true);
    const auto L=std::make_unique<CargoPlan>(AdvanceCargo(J,G,P.Lift,P.RigCheck));
    const auto R=std::make_unique<CargoPlan>(AdvanceCargo(L->Journey,L->Graph,P.Land,P.LandingCheck));
    assert(L->Status==CargoResult::Applied && R->Status==CargoResult::Applied);
    assert(H::Paired(P) && H::Arrived(P,G,R->Graph,Hist));
    assert(!H::Single(P).For.World); // sealed collection is not a bare member waybill
    auto Denied=P; Denied.Accepted.Confirmed=false;
    assert(!H::Paired(Denied) && !H::Arrived(Denied,G,R->Graph,Hist));
    Denied=P; Denied.Accepted.Visit=Denied.Offered.Visit; assert(!H::Paired(Denied));
    Denied=P; Denied.Land.World=2; assert(!H::Paired(Denied));
    Denied=P; Denied.Lift.Journey=999; assert(!H::Paired(Denied));
    Denied=P; Denied.Land.GraphRevision=3; assert(!H::Paired(Denied));
    Denied=P; Denied.Land.Step=CargoStep::Return; assert(!H::Paired(Denied));
    Denied=P; Denied.LandingCheck.SecureAndClear=false; assert(!H::Arrived(Denied,G,R->Graph,Hist));
    Denied=P; Denied.Members[1].History=104;
    Denied.Offered.Manifest=Denied.Accepted.Manifest=Denied.Members; assert(!H::Paired(Denied));
    Denied=P; std::swap(Denied.Members[0],Denied.Members[1]);
    Denied.Offered.Manifest=Denied.Accepted.Manifest=Denied.Members; assert(!H::Paired(Denied));
    auto Changed=R->Graph; ++Changed.Nodes[4].Shell.MassGrams;
    assert(!H::Arrived(P,G,Changed,Hist));
    auto FalseHistory=Hist; FalseHistory[1].Facts.MassGrams=3999; assert(!H::Arrived(P,G,R->Graph,FalseHistory));
    FalseHistory=Hist; FalseHistory[1].Kind=static_cast<HistoryKind>(6); assert(!H::Arrived(P,G,R->Graph,FalseHistory));
    // The old public history type does not admit a private authored-stock kind.
    FalseHistory=Hist; FalseHistory[1].World=2; assert(!H::Arrived(P,G,R->Graph,FalseHistory));
    auto Bare=P; Bare.For.Root={5,105}; Bare.Offered.For=Bare.Accepted.For=Bare.For;
    Bare.Members={{5,105}}; Bare.Offered.Manifest=Bare.Accepted.Manifest=Bare.Members;
    const auto Bill=H::Single(Bare);
    assert(Bill.For==Bare.For && Bill.Lift==Bare.Lift && Bill.Land==Bare.Land);
    // A scoped waybill without graph replay is not proof of actual arrival.
    assert(!H::Arrived(Bare,G,R->Graph,{Hist.data()+1,1}));
    Bare.Land.World=2; assert(!H::Single(Bare).For.World);
    std::puts("PASS two-ended cargo manifest, exact recorded lift/land replay, denied return/stale/order/provenance; bare waybill is not arrival authority");
}
