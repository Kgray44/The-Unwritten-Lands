#pragma once

#include "FittedLine.h"
#include "HeadGeometry.h"
#include "../Engineering/ReelMounts.h"
#include <array>

namespace Tether::HookSeat
{
namespace L=Ingenuity::LineV1;
namespace R=Ingenuity::Reel;
namespace G=HeadGeometry;
using L::Point;
using Ingenuity::Flex::ContactDetail::FiniteCm;

// Additional veto for an ordinary *independently rated* fixed feature.
// Neither a terrain triangle nor two contacts can grant a load rating.
// The host owns the support, dry approach, residency, full head clearance,
// permissions and load envelope. Pass fresh evidence on each revalidation.
enum class Kind { TerrainRim, BrassBeam, Shoulder };
struct Support
{
    Kind Shape=Kind::TerrainRim;
    L::Id Feature=0;
    L::End Anchor{};
    double ContinuousN=0.,ShockNs=0.;
    L::Key Shot{};
    L::Id Route=0;
    bool operator==(const Support&) const=default;
};
struct Observation
{
    Support Site{};
    L::Stamp Seen{};
    bool FixedAndCurrent=false,ExitClear=false;
    Point ImpactNormal{},Incoming{}; // first blocking sweep, world unit vectors
};
struct Bearing
{
    L::Id Body=0,Component=0,Generation=0,Feature=0;
    Point WorldCm{},Normal{};
};
struct Evidence
{
    L::Stamp Seen{};
    L::End Anchor{};
    L::Id Feature=0;
    Point NoseAxis{},UpAxis{}; // retained seated head frame in world space
    bool DeploymentClear=false;
    std::array<Bearing,G::Count> Pads{};
};
enum class Fit { Missing, Stale, Obstructed, Unrated, Slips, Engaged };

inline bool Unit(Point V) {return FiniteCm(V) && std::abs(V.Dot(V)-1.)<1.e-5;}

// Query the real faces at these world positions, never synthesize contacts
// by snapping a probe to an expected position. +Y = +Z cross +X.
inline Point World(const Evidence& E,Point Local)
{
    const auto Side=Ingenuity::Flex::ContactDetail::Cross(E.UpAxis,E.NoseAxis);
    return E.Anchor.WorldCm+E.NoseAxis*Local.X+Side*Local.Y+E.UpAxis*Local.Z;
}

inline Fit Check(const L::State& Cable,const R::Report& Kit,const Support& Original,
                 const Observation& Now,const Evidence* Contacts=nullptr)
{
    const auto& S=Cable.Current;
    if (Cable.Mode!=L::Phase::Latched || !L::Detail::Check(S,Cable.CapacityM).Ok ||
        !FFittedLine::Ready(&Kit,S.A.Body) || S.A.Component!=Kit.Device ||
        S.A.Generation!=Kit.Revision || !R::Fixed(Kit,R::Socket::Head).Device)
        return Fit::Missing;
    if (!Original.Feature || Original.Shot!=S.Tag.Identity || Original.Route!=S.Tag.Route ||
        Original.Anchor!=S.B || Now.Seen!=S.Tag || !Now.FixedAndCurrent || Now.Site!=Original)
        return Fit::Stale;
    if (Original.Shape==Kind::TerrainRim || !FiniteCm(Original.ContinuousN) ||
        !FiniteCm(Original.ShockNs) || Original.ContinuousN<Kit.Motor.BrakeN ||
        Original.ShockNs<Kit.Motor.CatchLimitNs) return Fit::Unrated;
    if (!Now.ExitClear || !Unit(Now.ImpactNormal) || !Unit(Now.Incoming)) return Fit::Obstructed;
    const auto Span=S.B.WorldCm-S.A.WorldCm;
    if (!(Span.Size()>0.)) return Fit::Slips;
    if (Original.Shape==Kind::BrassBeam)
    {
        // Existing positive control. The host must have resolved this
        // very beam using its scaled 100 cm cube in component space.
        const auto& P=S.B.LocalCm;
        return Now.ImpactNormal.Z<=-.99 && Now.Incoming.Z>=.85 &&
            std::abs(P.X)<=47. && std::abs(P.Y)<=32. && std::abs(P.Z+50.)<=.1 ?
            Fit::Engaged : Fit::Slips;
    }
    if (Original.Shape!=Kind::Shoulder || !Contacts) return Fit::Missing;
    const auto& E=*Contacts;
    if (E.Feature!=Original.Feature || E.Seen!=S.Tag || E.Anchor!=S.B) return Fit::Stale;
    if (!E.DeploymentClear || !Unit(E.NoseAxis) || !Unit(E.UpAxis) ||
        std::abs(E.NoseAxis.Dot(E.UpAxis))>1.e-5 ||
        (E.NoseAxis+Now.ImpactNormal).Size()>1.e-4 ||
        Now.Incoming.Dot(Now.ImpactNormal)>-.10) return Fit::Obstructed;
    const Point Reaction=Span*(1./Span.Size());
    int Supported=0;
    for (int I=0;I<G::Count;++I)
    {
        const auto& B=E.Pads[I];
        if (B.Feature!=Original.Feature || B.Body!=S.B.Body ||
            B.Component!=S.B.Component || B.Generation!=S.B.Generation ||
            !L::Detail::WorldPoint(B.WorldCm) || !Unit(B.Normal)) continue;
        const Point End=World(E,G::Deployed(G::Toe,I));
        const Point Along=World(E,G::Deployed(G::Elbow,I))-End;
        // The terminal face must oppose withdrawal and load the toe
        // towards its elbow. A grazing side normal is not a bearing.
        const Point Offset=B.WorldCm-End;
        // Use the inscribed face, with half a millimetre of axial
        // tolerance for the terminal contact returned by a surface query.
        if (Offset.Size()>.5*std::min(G::Width,G::Depth) ||
            std::abs(Offset.Dot(Along))>.05*Along.Size() ||
            B.Normal.Dot(Reaction)<.7 || B.Normal.Dot(Along)<.7*Along.Size()) continue;
        ++Supported;
    }
    return Supported>=2 ? Fit::Engaged : Fit::Slips;
}
}
