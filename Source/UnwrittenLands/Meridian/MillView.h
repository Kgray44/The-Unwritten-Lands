#pragma once
#include "Overlook.h"
#if __has_include("../Headway/ObservedMill.h")
#include "../Headway/ObservedMill.h"
#include "../Echoes/Sight.h"
#else
#include "UnwrittenLands/Headway/ObservedMill.h"
#include "UnwrittenLands/Echoes/Sight.h"
#endif

namespace Meridian
{
// Use synchronously in the site owner's admitted observation. The provider
// transforms the current camera into kit space and projects each requested
// surface sample back to the same camera. Sample.At is the material point,
// not the nearer collision proxy. Only visible evidence leaves the owner.
struct MillFace
{
    Hit Surface;
    Echoes::Trace Part;
    std::uint64_t Site,Version,Terrain;
};

template<class Project>
std::optional<MillFace> SightMill(const Kestrel::Session& Wing,const Kestrel::Readout& Flight,
    const Look& View,const Hit& Candidate,const Echoes::Site& Mounted,
    const Echoes::Perspective& Local,Project FirstHit)
{
    const auto& Bay=Mounted.Past.Bay;
    if (!InView(Wing,Flight,View,Candidate) || !Mounted.Past.Valid() ||
        View.World!=Bay.World || !Mounted.Terrain) return {};
    const auto& Floor=Mounted.Floor;
    const auto& Wheel=Mounted.Wheel;
    const Echoes::Point Axle{Wheel.X-Floor.X,Wheel.Y-Floor.Y,Wheel.Z-Floor.Z};
    const auto Forward=Kestrel::Basis(View.Camera).Chord;
    Hit Last{};
    const auto Seen=Echoes::Recognize(Axle,Local,[&](Echoes::Trace Part,Echoes::Point Q){
        const Hit Sample=FirstHit(Part,Q);
        if (!InView(Wing,Flight,View,Sample)) return false;
        // Range and depth are invariant under the mounted kit's rigid
        // transform. Refuse mismatched camera poses before recognition.
        const Kestrel::Vec FaceRay{Q.X-Local.Eye.X,Q.Y-Local.Eye.Y,Q.Z-Local.Eye.Z};
        const Kestrel::Vec MapRay{Sample.At.North-View.Eye.North,Sample.At.East-View.Eye.East,
                                  Sample.At.Up-View.Eye.Up};
        const auto& F=Local.Forward;
        if (std::abs(FaceRay.Length()-MapRay.Length())>.01 ||
            std::abs(FaceRay.Dot({F.X,F.Y,F.Z})-MapRay.Dot(Forward))>.01) return false;
        Last=Sample;
        return true;
    });
    if (!Seen) return {};
    return MillFace{Last,*Seen,Bay.Site,Bay.SiteVersion,Mounted.Terrain};
}

// The beam hit comes separately from the installed member's owner. A
// transaction number, an empty socket or the visible wheel is insufficient.
struct BeamHit
{
    Hit Surface;
    std::uint64_t Operation,Assembly,Slot;
};

inline Match MillView(const Kestrel::Session& Wing,const Kestrel::Readout& Flight,
    const Look& View,const MillFace& Face,const Headway::Reader& Reader,const Headway::Book& Book,
    const Headway::ObservedMill& Sighting,const Echoes::Receipt& Beam,
    const std::optional<BeamHit>& Member)
{
    const auto& Fact=Sighting.Receipt;
    if (!InView(Wing,Flight,View,Face.Surface) || !Reader.Allows(Book.Owner()) ||
        Reader.Owner.Observer!=View.Observer || Fact.World!=View.World ||
        Fact.Site!=Face.Site || Fact.Version!=Face.Version || Fact.Generation!=Face.Terrain ||
        Fact.Seen!=Face.Part) return Match::None;
    const auto Seen=Sighting(Sighting.Receipt.EventId,Reader.Owner);
    if (!Seen) return Match::None;
    for (const auto& Earlier:Book.Observations())
    {
        if (Earlier.Site!=Seen->Site || Earlier.Sequence>=Seen->Sequence) continue;
        // A known wheel alone says nothing about an unseen beam.
        if (Member && Member->Operation && Beam.Transaction==Member->Operation &&
            Member->Assembly==Beam.Assembly.Assembly && Member->Slot==Beam.Slot &&
            InView(Wing,Flight,View,Member->Surface))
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
