#pragma once
#include "MillHistory.h"
#include "../Engineering/Transmission.h"

namespace Echoes
{
// Only a proposal. The workbench verifies seating, rights and isolation at
// admission. The stock reservation and installation belong to Quartermaster.
struct Isolation
{
    bool GateShut=false, WheelSecured=false, Unpowered=false, Fits=false;
    bool Ready() const { return GateShut && WheelSecured && Unpowered && Fits; }
};
inline bool CanPropose(const Visit& View,Isolation Live)
{
    return View.Coupling.State!=Origin::Installed && Live.Ready();
}

struct LoadInterval
{
    Key Installation, Tick;
    unsigned Shaft;
    double TravelRad, ResistanceNm;
};

// A small boundary between two existing owners. One finite Confluence port
// per host outlet. Travel is a measured input, never inferred from visuals.
// Core serializes the interval, validates stock and publishes any product.
// A closed gate may coast, but cannot pay for fresh work through this path.
template<class Port,class Store,class Transfer>
Ingenuity::TransmissionWork SawWork(const Visit& View,const Ingenuity::Transmission& Train,
    const LoadInterval& Step,Port& Water,const Store& Feed,const Store& Tail,const Transfer& Flow)
{
    const auto& Link=View.Coupling;
    if (Link.State!=Origin::Installed || !Step.Installation || Step.Installation!=Link.Operation ||
        !View.World || !View.Site || !View.DriveAssembly || !Step.Tick ||
        Flow.World!=Feed.World || Flow.World!=Tail.World || Flow.A!=Feed.Id || Flow.B!=Tail.Id ||
        Flow.RevisionA!=Feed.Revision || Flow.RevisionB!=Tail.Revision || Flow.SignedUL<=0 ||
        !(Flow.NetHeadM>0.) || !Step.Shaft || !Train.Connected(Step.Shaft) ||
        !std::isfinite(Step.TravelRad) || Step.TravelRad<=0. || !(Step.ResistanceNm>0.)) return {};
    const std::array Loads{Ingenuity::ShaftLoad{Step.Shaft,Step.ResistanceNm}};
    const auto Work=Train.Work(Step.TravelRad,Water.RemainingJ(Step.Tick),Loads);
    if (!Work.Valid || !(Work.UsefulJ>0.) || !Water.TakeJ(Step.Tick,View.DriveAssembly,Feed,Tail,Work.InputJ)) return {};
    return Work;
}
}
