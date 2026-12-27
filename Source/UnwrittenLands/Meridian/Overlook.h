#pragma once
#include "FirstInk.h"
#include <string_view>
#include "../Kestrel/FlightReadout.h"

namespace Meridian
{
// A deliberate look from the *camera*, not the heading of the wing.
// The source supplies only first-visible hits already admitted for this
// observer, never a set of sites to probe. Discard at the end of the frame.
struct Look
{
    std::uint64_t World=0;
    std::string_view Observer;
    std::uint64_t Frame=0;
    Point Eye;
    Kestrel::Attitude Camera;
    double HorizontalRadians=0,Aspect=0,ClearMetres=0;
    bool Surveying=false;
};

struct Hit
{
    std::uint64_t World=0;
    std::string_view Observer;
    std::uint64_t Frame=0;
    Point At;
    bool Resident=false,FirstVisible=false,Readable=false;
};

inline bool InView(const Kestrel::Session& Wing,const Kestrel::Readout& Flight,
    const Look& View,const Hit& Visible)
{
    if (!View.Surveying || View.Observer.empty() || !View.Frame || !Kestrel::ValidSession(Wing) ||
        Wing.World!=View.World || Wing.Mode!=Kestrel::Phase::Loaded ||
        Flight.Mode!=Kestrel::ReadoutMode::Flying || Flight.Percent!=100 ||
        Visible.World!=View.World || Visible.Observer!=View.Observer || Visible.Frame!=View.Frame ||
        !Visible.Resident || !Visible.FirstVisible || !Visible.Readable ||
        !View.Eye.Valid() || !Visible.At.Valid() || !Kestrel::ValidAttitude(View.Camera) ||
        !(View.HorizontalRadians>0 && View.HorizontalRadians<Kestrel::Pi &&
          View.Aspect>0 && std::isfinite(View.Aspect) && View.ClearMetres>0 &&
          std::isfinite(View.ClearMetres))) return false;
    const Kestrel::Vec Ray{Visible.At.North-View.Eye.North,Visible.At.East-View.Eye.East,
                           Visible.At.Up-View.Eye.Up};
    const auto Basis=Kestrel::Basis(View.Camera);
    const double Forward=Ray.Dot(Basis.Chord);
    const double HalfWidth=Forward*std::tan(.5*View.HorizontalRadians);
    return Forward>0. && Ray.Length()<=View.ClearMetres &&
        std::abs(Ray.Dot(Basis.Span))<=HalfWidth &&
        std::abs(Ray.Dot(Basis.Normal))<=HalfWidth/View.Aspect;
}

// Supply an observation lookup bound to the current Journey sheet or the
// Echoes owner's observer-visible history. Never call it for a hidden target.
// No terrain grant, site mutation, repair operation or exact location output.
enum class Match { None, FamiliarBend, FamiliarMill, VisibleRepair };
template<class Lookup>
Match Recognize(const Kestrel::Session& Wing,const Kestrel::Readout& Flight,
    const Look& View,const Hit& Candidate,Lookup Known)
{
    if (!InView(Wing,Flight,View,Candidate)) return Match::None;
    return Known(Candidate);
}

template<class Sheet,class PlaceId>
Match Bend(const Sheet& Map,const PlaceId& Recorded,const Hit& Candidate)
{
    // Match a mark to this exact measured bank, never to a nearby track.
    for (const auto& Place:Map.Places)
        if (Place.Id==Recorded && SameStop(Metres(Place.At),Candidate.At))
            return Match::FamiliarBend;
    return Match::None;
}
}
