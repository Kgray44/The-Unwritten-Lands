#pragma once
#include "Channels.h"

namespace Unwritten::Perception
{
// Offline conservative bounds. An envelope is certified for a whole decision
// interval (including penumbra, changing sun and the most distant receiver).
// Missing limits are unknown. Never infer limits from a camera far plane.
struct FShadowSweep
{
    FPoint Travel{}; // direction of light travel times maximum path length
    double Envelope{}; // extra metres around the entire swept segment
    bool Certified{};

    bool Valid() const
    {
        return Certified && Travel.Valid() && (Travel.X!=0. || Travel.Y!=0. || Travel.Z!=0.) &&
               Envelope>=0. && std::isfinite(Envelope);
    }
    bool Potential(const FProjection& View, const FBounds& Source) const
    {
        if (!Valid() || !View.Valid || !Source.Valid()) return true;
        // Bound all centres along the segment. A single end-point test
        // would lose shadows that cross the view between two missed ends.
        const FPoint Mid{Source.Center.X+.5*Travel.X,Source.Center.Y+.5*Travel.Y,
                         Source.Center.Z+.5*Travel.Z};
        const FPoint Half{Source.Half.X+.5*std::abs(Travel.X),Source.Half.Y+.5*std::abs(Travel.Y),
                          Source.Half.Z+.5*std::abs(Travel.Z)};
        return View.Potential({Mid,Half,Source.Motion},Envelope);
    }
};

// Mirror an object about a horizontal tangent. The host must bound the
// complete virtual image displacement caused by tilt, water height, roughness
// and any non-planar effects. No such bound is asserted for the live ocean.
struct FMirrorReach
{
    double Elevation{}, ErrorMetres{};
    bool Certified{};

    bool Valid() const
    {
        return Certified && std::isfinite(Elevation) && ErrorMetres>=0. && std::isfinite(ErrorMetres);
    }
    bool Potential(const FProjection& View, FBounds Source) const
    {
        if (!Valid()) return true;
        Source.Center.Z=2.*Elevation-Source.Center.Z;
        return View.Potential(Source,ErrorMetres);
    }
};

struct FIndirectReach
{
    FShadowSweep Shadow;
    FMirrorReach Mirror;
    double LightRadius{-1.}; // finite influence radius in metres, negative means unknown

    // Independent additive evidence only. Preserve the caller's other reasons,
    // including unknown lighting, audio, collision and network authority.
    FDemand Include(const FBounds& Source, const FInputs& In) const
    {
        auto Out=Evaluate(Source,In);
        if (In.Views.empty() || In.Views.size()>32) return Out; // overflow already protects all lighting
        for (const auto& View:In.Views)
        {
            const auto& P=View.Projection;
            const auto Add=[&](EChannel Channel,bool Certified,bool Potential) {
                if (!P.Valid || View.Cut || !Source.Valid() || !Certified)
                    Out.Need(Bit(Channel),Uncertain);
                else if (Potential) Out.Need(Bit(Channel),Contributes);
            };
            Add(EChannel::Shadow,Shadow.Valid(),Shadow.Potential(P,Source));
            Add(EChannel::Reflection,Mirror.Valid(),Mirror.Potential(P,Source));
            Add(EChannel::Light,std::isfinite(LightRadius) && LightRadius>=0.,P.Potential(Source,LightRadius));
        }
        Out.CloseDependencies();
        return Out;
    }
};
}
