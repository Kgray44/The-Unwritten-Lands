#pragma once

#include "Fixture.h"
#include "Continuum/Camp.h"
#include "Engineering/MachineRecord.h"

namespace Fixture
{
namespace Forge=Ingenuity::Forge;
namespace Shop=Forge::Spatial;
namespace Machine=Forge::MachineRecord;
constexpr Machine::Key Station{Site.World,Site.Owner,Site.Assembly,601};
constexpr Shop::Grant Binding{Site.Assembly,201,Shop::Access::Edit};
constexpr Shop::Grant ReturnBinding{Site.Assembly,202,Shop::Access::Edit};

// Actual Ingenuity station, generator, cell, two switches and lamp, driven
// on the jig and brought to rest for MachineRecord's idle-only capture.
inline std::unique_ptr<Shop::Workbench> Wired()
{
    auto Board=std::make_unique<Shop::Workbench>();
    auto& W=*Board;
    W.Refresh(Binding);
    const auto& Seen=W.View.Seen;
    auto Act=[&](Shop::Operation Op,Shop::Id Item=0)
    {
        REQUIRE(W.Act(Binding,Seen,Op,Item).Status==Shop::Result::Committed);
    };
    auto Place=[&](Shop::Request Q)
    {
        auto P=W.Preview(Binding,Seen,Q);
        REQUIRE(P.State.Status==Shop::Result::Preview && W.Submit(Binding,P.Key).Status==Shop::Result::Committed);
        return P.Item;
    };
    auto Part=[&](Forge::Kind Kind,double Y,double Z)
    {
        auto P=Forge::Make(Kind);
        P.Pos.Y=Y; P.Pos.Z=Z;
        return Place(Shop::Placement{P});
    };
    auto Run=[&](int Seconds){ for (int I=0; I<60*Seconds; ++I) W.Advance(Binding,1./60.); };
    Act(Shop::Operation::Starter);
    const auto Generator=W.C.Built.Parts[7].Id;
    const auto Charge=Part(Forge::Kind::Switch,25.,232.);
    const auto Cell=Part(Forge::Kind::Battery,65.,142.);
    const auto Load=Part(Forge::Kind::Switch,125.,190.);
    const auto Lamp=Part(Forge::Kind::Lamp,185.,142.);
    Place(Forge::Wire{0,Generator,Charge,0,0});
    Place(Forge::Wire{0,Charge,Cell,1,0});
    Place(Forge::Wire{0,Cell,Generator,1,1});
    Place(Forge::Wire{0,Cell,Load,0,0});
    Place(Forge::Wire{0,Load,Lamp,1,0});
    Place(Forge::Wire{0,Lamp,Cell,1,1});
    Run(1);
    Act(Shop::Operation::Switch,Charge);
    Run(1);
    Act(Shop::Operation::Crank);
    Run(16);
    Act(Shop::Operation::Switch,Charge);
    Run(1);
    Act(Shop::Operation::Crank);
    Run(2);
    REQUIRE(W.C.Power.StoredJ>0. && !W.C.Power.Turning && !W.C.Power.Electric);
    return Board;
}

inline Buffer Registered()
{
    Machine::Buffer Data;
    REQUIRE(Machine::Capture(*Wired(),Binding,Station,Data));
    return {Data.View().begin(),Data.View().end()};
}

inline Result InspectMachine(const Camp& C,double* Energy)
{
    static const Buffer Exact=Registered();
    if (C.Craft!=Guid{60} || C.Mooring!=Guid{61} || C.Hold!=303 || C.Ticket!=Station.Ticket)
        return Result::MissingContent;
    auto Scratch=std::make_unique<Shop::Workbench>();
    Scratch->Refresh(ReturnBinding);
    // Scratch-only admission. No live ticket is spent by preview or readback.
    auto Matches=[&](const Machine::Key& K,Bytes Raw)
    {
        return K==Station && std::equal(Raw.begin(),Raw.end(),Exact.begin(),Exact.end());
    };
    if (!Machine::Restore(*Scratch,ReturnBinding,Station,C.Machine,Matches)) return Result::Damaged;
    static const auto Original=Wired();
    const auto& Saved=Original->C.Built;
    const auto& Loaded=Scratch->C.Built;
    REQUIRE(Loaded.Wires==6 && Loaded.Count==Saved.Count && Loaded.Routes==1);
    for (int I=0; I<Loaded.Wires; ++I) REQUIRE(Loaded.Cables[I]==Saved.Cables[I]);
    REQUIRE(Loaded.Paths[0].Wheel==Saved.Paths[0].Wheel && Loaded.Paths[0].Rest==Saved.Paths[0].Rest);
    REQUIRE(Scratch->C.Power.StoredJ==Original->C.Power.StoredJ);
    if (Energy) *Energy=Scratch->C.Power.StoredJ;
    return Result::Ready;
}
inline Result Inspect(const Camp& C) { return InspectMachine(C,nullptr); }

inline Camp Outing()
{
    Camp C;
    C.Tent={44}; C.Fire={45}; C.Mount=Site.Masonry; C.Craft={60}; C.Mooring={61};
    C.CraftRevision=7; C.Hold=303; C.Ticket=Station.Ticket;
    C.Rules=Policy::Living; C.Mill={600,0,9,1,7,0,{}};
    C.Machine=Registered();
    // Real sealed-crate journey. The moored craft and granted dry hold are
    // Driftwood boundary fixtures, not an afloat save or a vessel simulation.
    const QM::PackLimits BayLimits{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    const QM::PackLimits BoxLimits{20000,10000,{500,300,200},{500,300,200}};
    QM::PackGraph Graph{Site.World,1,5};
    for (unsigned I=0; I<3; ++I)
        Graph.Nodes[I]={301+I,0,{1000,1000,{100,100,100}},BayLimits,true,false,false};
    Graph.Nodes[3]={304,301,{2000,15000,{500,350,250}},BoxLimits,true,false,true};
    Graph.Nodes[4]={305,304,{4000,5000,{400,250,150}},{},false,false,false};
    auto J=QM::PrepareCargo(Graph,800,304,302,C.Hold,true);
    auto Lift=QM::AdvanceCargo(J,Graph,{Site.World,800,1,0,1,QM::CargoStep::Lift},{true,true,true});
    REQUIRE(Lift.Status==QM::CargoResult::Applied);
    auto Land=QM::AdvanceCargo(Lift.Journey,Lift.Graph,{Site.World,800,2,1,2,QM::CargoStep::Land},{true,true,true});
    REQUIRE(Land.Status==QM::CargoResult::Applied);
    C.Inventory=Land.Graph;
    C.Delivery=Land.Journey;
    return C;
}

// Only a work-owner fixture computes production here. One accepted load per
// 900 game seconds until the first input or output limit, then a safe stall.
inline Interval Trip(const Work& W,Key Id,Key Seconds)
{
    const Key Units=std::min({Seconds/900,W.Logs,W.Capacity-W.Rack});
    return {Id,W.Through,W.Through+Seconds,Units*900,Units};
}

inline void CheckTime(const Camp& C)
{
    const auto& Before=C.Mill;
    auto Journey=Trip(Before,900,7200);
    Work Old=Before;
    REQUIRE(Settle(Before,Journey,Policy::Paused,true,Old)==Result::Denied);
    REQUIRE(Settle(Before,Journey,Policy::Hosted,true,Old)==Result::Denied);
    REQUIRE(Settle(Before,Journey,C.Rules,false,Old)==Result::Denied);
    auto Rollback=Journey;
    Rollback.Until=Rollback.From-1;
    REQUIRE(Settle(Before,Rollback,C.Rules,true,Old)==Result::Stale && Old==Before);
    Work Once,Continuous=Before;
    REQUIRE(Settle(Before,Journey,C.Rules,true,Once)==Result::Ready);
    for (Key I=0; I<8; ++I)
        REQUIRE(Settle(Continuous,Trip(Continuous,910+I,900),C.Rules,true,Continuous)==Result::Ready);
    REQUIRE(Once.Logs==Continuous.Logs && Once.Rack==Continuous.Rack &&
            Once.Through==Continuous.Through && Once.WorkingSeconds==Continuous.WorkingSeconds);
    for (bool Empty : {true,false})
    {
        Work Start=Before,End;
        if (Empty) Start.Logs=0; else Start.Rack=Start.Capacity;
        REQUIRE(Settle(Start,Trip(Start,940,7200),C.Rules,true,End)==Result::Ready);
        REQUIRE(End.Logs==Start.Logs && End.Rack==Start.Rack && !End.FirstLoad && !End.WorkingSeconds);
    }
    auto Reused=Trip(Continuous,910,900);
    REQUIRE(Settle(Continuous,Reused,C.Rules,true,Old)==Result::Stale && Old==Before);
    auto Conflict=Journey; --Conflict.Processed;
    REQUIRE(Settle(Once,Conflict,C.Rules,true,Old)==Result::Conflict && Old==Before);
    ++Conflict.Operation;
    REQUIRE(Settle(Once,Conflict,C.Rules,true,Old)==Result::Stale && Old==Before);
}
}
