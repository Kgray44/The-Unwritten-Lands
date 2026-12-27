#pragma once
#include "Adapters.h"

namespace Keystone
{
// Optional Artisan, Quartermaster and Architect projections. Read only the
// reviewed cut and the owner's live delivery. No local copy of their schemas.
// Grade and species are measured independently of the recipe. Geometry is
// the measured stock, not the visual envelope of Homestead's legacy mesh.
template<class CutReceipt, class Delivery, class Survey, class Frame>
Fit FitDelivered(const CutReceipt& cut, const Delivery& transfer, const Survey& live,
                 const Specimen& measured, const Frame& frame, bool durable, bool authorized)
{
    if (!authorized || !durable) return Fit::Unavailable;
    if (!ValidBeamReceipt(cut)) return Fit::Invalid;
    const auto& i=cut.Intent;
    const auto& p=cut.Pattern;
    const auto& source=cut.Survey;
    const auto& offered=transfer.Accepted;
    const auto& bay=offered.Bay;
    const auto& h=transfer.Delivered;
    const auto& stack=transfer.Stock;
    if (i.World!=live.World || i.Rules!=live.Rules || i.Site!=live.Site ||
        i.SiteRevision!=live.SiteVersion || i.Assembly!=live.Assembly ||
        i.Bay!=live.Slot || i.Neighbor!=live.Neighbor ||
        bay.World!=i.World || bay.Site!=i.Site || bay.SiteVersion!=i.SiteRevision ||
        bay.Slot!=i.Bay || bay.Assembly!=i.Assembly || bay.Neighbor!=i.Neighbor ||
        bay.Rules!=i.Rules || bay.StockTile!=live.StockTile || bay.SiteTile!=live.SiteTile ||
        bay.StockOwner!=live.StockOwner || bay.Owner!=live.Owner ||
        bay.Material!=live.Material || bay.DefinitionVersion!=live.DefinitionVersion ||
        live.Material!=MillStock.Code || live.DefinitionVersion!=MillStock.Revision ||
        p.DefinitionRevision!=live.DefinitionVersion || source.DefinitionRevision!=p.DefinitionRevision ||
        p.Input!=MillLog.Code || p.Output!=MillStock.Code || p.Remnant!=MillStock.Code)
        return Fit::Stale;

    const auto status=ReadBeamDelivery(offered,offered,h,transfer.Rack,stack,frame,durable,authorized);
    if (status!=decltype(status)::Replay || live.Stack!=stack.Id || stack.Revision!=live.StockRevision ||
        frame.Revision!=live.SiteRevision ||
        offered.Prepared!=QM::ItemRef{cut.Product.Item,cut.Product.History} ||
        live.Delivered!=QM::ItemRef{h.Item,h.History} || offered.Operation==i.Operation ||
        h.Sequence<=cut.Product.Sequence)
        return Fit::Stale;

    const auto fit=CheckFit(measured,live.SpecimenRevision,MillJoint);
    if (fit!=Fit::Within) return fit;
    const auto& d=measured.Dimensions;
    // No truncation of a sub-mm measurement at a whole-mm consumer.
    if (d.Width%1000 || d.Depth%1000 || d.Length%1000) return Fit::Measure;
    if (d.Width/1000!=live.Stock.Width || d.Depth/1000!=live.Stock.Depth ||
        d.Length/1000!=live.Stock.Length || live.Stock.Width!=source.Wood.WidthMm ||
        live.Stock.Depth!=source.Wood.DepthMm || live.Stock.Length!=i.Mark.Length ||
        CheckInventory(measured,h)!=Check::Ready) return Fit::Stale;

    const auto log=ReadTimber(source.Wood,source.Origin,MillLog,measured.Material,measured.Class);
    const auto& y=cut.Yield;
    const Removed removed{static_cast<Key>(y.Spare.Dry+y.Waste.Dry)*1000,
                          static_cast<Key>(y.Spare.Water+y.Waste.Water)*1000};
    if (!log || CheckProduct(*log,source.Origin,measured,cut.Product,i.Recipe,removed)!=Check::Ready)
        return Fit::Invalid;
    return Fit::Within;
}
}
