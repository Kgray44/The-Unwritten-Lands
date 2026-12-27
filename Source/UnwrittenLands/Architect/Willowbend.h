#pragma once
#include "Repair.h"

// Optional seam for Core's combined candidate. Never substitute a practice
// bank or a local simulation when a required owner is absent.
#if __has_include("../Echoes/MillHistory.h") && __has_include("../Keystone/Mill.h") && \
    __has_include("../Quartermaster/BeamDelivery.h") && __has_include("../Artisan/BeamReceipt.h") && \
    __has_include("../Continuum/Repair.h") && __has_include("../Fellowship/Visit.h")
#include "../Echoes/MillHistory.h"
#include "../Keystone/Mill.h"
#include "../Artisan/BeamReceipt.h"
#include "../Quartermaster/BeamDelivery.h"
#include "../Continuum/Repair.h"
#include "../Fellowship/Visit.h"

namespace Architect
{
// Borrow only for the host's current transaction. The accepted offer moved
// onto BeamArrival in Quartermaster. Project that exact offer for Keystone.
struct DeliveryView
{
    const QM::BeamOffer& Accepted;
    const QM::BeamArrival& Delivered;
    const QM::MemberStack& Rack;
    const QM::MemberStack& Stock;
};
struct VisitView
{
    const Fellowship::Visit& Visitor;
    Fellowship::Link Link;
    Fellowship::Descriptor Current;
    Fellowship::Grant Grant;
    Provenance Origin;
    bool MayFit(const Survey& S,Key Actor) const
    {
        return Origin==Provenance::Delivered && Actor==Link.Actor && S.World==Current.World &&
            S.Rules==Current.Rules && Visitor.Allows(Link,Current,Grant,Fellowship::Right::Fit,S.Site);
    }
};
struct MillView
{
    const Echoes::History& History;
    const Artisan::BeamReceipt& Cut;
    const Keystone::Specimen& Measured;
    const QM::BeamArrival& Arrival;
    const QM::MemberStack& Rack;
    const Continuum::Repair& Current;
    const VisitView& Access;
};

// Validate the intent and BOTH Homestead images before staging the sole
// debit. All inputs come from the same authorized generation. Never call
// StageRepair again for this receipt. Publish belongs to Core.
inline Block ValidateFit(const MillView& M,const Intent& I,const Survey& Live,
                         const Continuum::Intent& Command,const Continuum::Mark& Before,
                         const Continuum::Mark& After,Block HomeCheck)
{
    namespace C=Continuum;
    const auto& R=M.Current;
    if (!M.Access.MayFit(Live,Command.Actor)) return Block::Rights;
    if (HomeCheck!=Block::Clear) return HomeCheck;
    if (Before.Land!=After.Land || Before.Land.World!=M.Access.Current.Land.Id ||
        Before.Land.Authored!=M.Access.Current.Land.Authored || Before.Land.Terrain!=M.Access.Current.Land.Terrain ||
        !M.History.Bay.Matches(Live) || R.Accepted.Operation || !Echoes::Revisit(M.History,R,{}) ||
        M.Cut.Survey.Origin!=R.Source || M.Cut.Product!=R.Shaped || M.Cut.Spare!=R.Offcut ||
        M.Arrival!=R.Delivered || M.Cut.Intent.Operation==Command.Operation) return Block::Stale;
    const DeliveryView Delivery{M.Arrival.Accepted,M.Arrival,M.Rack,R.Stock};
    if (Keystone::FitDelivered(M.Cut,Delivery,Live,M.Measured,R.Installed,true,true)!=Keystone::Fit::Within)
        return Block::Stock;
    std::vector<C::Piece> Old,New;
    if (C::ReadHomes(Before,Old)!=C::Result::Ready || C::ReadHomes(After,New)!=C::Result::Ready)
        return Block::Invalid;
    const auto Reason=Review(I,Live,R,Command,Old,true,[&](Pose){return HomeCheck;});
    if (Reason!=Block::Clear) return Reason;
    return Appended(Live,Command,Old,New,I.Draft.X) ? Block::Clear : Block::Stale;
}
}
#endif
