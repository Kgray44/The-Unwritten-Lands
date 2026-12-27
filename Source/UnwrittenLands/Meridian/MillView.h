#pragma once
#include "Overlook.h"
#if __has_include("../Headway/ObservedMill.h")
#include "../Headway/ObservedMill.h"
#else
#include "UnwrittenLands/Headway/ObservedMill.h"
#endif

// Optional joint hook. Called only for a current visible mill hit after the
// site owner resolves the sighting and latest installation in the same frame.
namespace Meridian
{
inline Match MillView(const Kestrel::Session& Wing,const Kestrel::Readout& Flight,
    const Look& View,const Hit& Candidate,const Headway::Reader& Reader,const Headway::Book& Book,
    const Headway::ObservedMill& Sighting,const Echoes::Receipt& Beam,
    std::uint64_t VisibleBeamOperation)
{
    if (!InView(Wing,Flight,View,Candidate) || !Reader.Allows(Book.Owner()) ||
        Reader.Owner.Observer!=View.Observer ||
        Sighting.Receipt.World!=View.World) return Match::None;
    const auto Seen=Sighting(Sighting.Receipt.EventId,Reader.Owner);
    if (!Seen) return Match::None;
    for (const auto& Earlier:Book.Observations())
    {
        if (Earlier.Site!=Seen->Site || Earlier.Sequence>=Seen->Sequence) continue;
        // A known wheel alone says nothing about an unseen beam.
        if (VisibleBeamOperation && Beam.Transaction==VisibleBeamOperation)
        {
            const auto& Site=Sighting.History;
            const auto Change=Echoes::ReadChange(Site,Site.Bay.Assembly,Site.Bay.Slot,Beam);
            if (Change && Change->State==Echoes::Origin::Installed) return Match::VisibleRepair;
        }
        return Match::FamiliarMill;
    }
    return Match::None;
}
}
