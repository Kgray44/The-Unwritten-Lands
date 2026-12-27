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

// No local operation counter or stock. Core resolves prior intents first,
// supplies a fresh authenticated order and publishes the returned owner
// receipt only with the matching physical installation and generation.
struct CouplingIntent
{
    Key Site=0, SiteVersion=0, Operation=0;
    Quartermaster::ItemRef Selected{};
    Quartermaster::InstallationOrder Order{};
};
inline std::optional<Receipt> StageCoupling(const History& H,const Visit& V,const CouplingIntent& Intent,
    const Quartermaster::MemberStack& Stock,const Quartermaster::InstalledSet& Assembly,
    const Quartermaster::ItemHistory& Part,Quartermaster::InstallationAccess Access,Isolation Live)
{
    namespace Q=Quartermaster;
    const auto& Order=Intent.Order;
    if (!H.Valid() || V.World!=H.Bay.World || V.Site!=H.Bay.Site || V.DriveAssembly!=H.Machinery ||
        Intent.Site!=V.Site || Intent.SiteVersion!=H.Bay.SiteVersion ||
        !Intent.Operation || Intent.Operation==V.Beam.Operation || Intent.Operation==V.Coupling.Operation ||
        Intent.Selected!=Q::ItemRef{Part.Item,Part.History} || Part.Item==V.Beam.Item ||
        Order.World!=V.World || Order.Assembly!=H.Machinery || Order.Slot!=H.CouplingSlot ||
        Order.Place!=H.Bay.SiteTile || !Access.Authorized || !CanPropose(V,Live)) return {};
    const auto Pick=Q::PickMembers(Stock,{&Part.Item,1},Access.Authorized);
    const auto Fit=Q::InstallMember(Stock,Assembly,Pick,Part,Order,Access);
    if (Fit.Status!=Q::PackResult::Ready) return {};
    const auto R=Q::MakeInstallationReceipt(Fit,Order,Intent.Operation,Access.Authorized);
    if (!Q::ValidInstallationReceipt(R)) return {};
    return R;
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
