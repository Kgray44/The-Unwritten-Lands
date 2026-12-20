#pragma once
#include "Drift.h"

namespace Verdant::Zephyr::Wrack
{
// Check the same incoming channel thresholds before the tree lookup.
// Invalid depth and current must never enter the upstream search.
inline bool CanSupply(const Surface& s)
{
    const double speed2=s.Current.X*s.Current.X+s.Current.Y*s.Current.Y;
    return s.Water && s.Creek && std::isfinite(s.Height) &&
        s.Depth>=.04 && std::isfinite(s.Depth) && speed2>=.01 && std::isfinite(speed2) &&
        std::isfinite(s.Current.Z);
}

// The bank edition adds mature sources beside the creek. Sample one
// bank in the existing reservoir pass. Current points downstream.
struct Reach
{
    V Point,Along,Across;
    V Focus() const {return Point-Along*5.+Across*4.5;}
    bool operator()(const Wildwood::Stem& tree) const
    {
        const double x=tree.X-Point.X,y=tree.Y-Point.Y;
        const double upstream=-(x*Along.X+y*Along.Y),side=x*Across.X+y*Across.Y;
        return upstream>=1. && upstream<=11. && side>=.5 && side<=9.;
    }
};

// Depth is the simultaneous surface minus bed
// measurement in metres. No centreline, current sign, lens or tide estimate.
inline void Settle(Flake& f,const Surface& s)
{
    const bool debris=f.Parent && f.Type<=Kind::Twig;
    if (!debris || !s.Water || !s.Creek || !s.WoodedBank) {Touch(f,s);return;}
    // Unknown support must never become a fabricated dry shoreline.
    if (!(s.Depth>0. && std::isfinite(s.Depth) && std::isfinite(s.Height) &&
          std::isfinite(s.Current.X) && std::isfinite(s.Current.Y) && std::isfinite(s.Current.Z)))
    {
        f={};
        return;
    }
    const bool resting=f.State==Phase::Rest;
    Touch(f,s);
    if (f.State!=Phase::Float) return;

    // Two thresholds around the existing 2.5 mm ground / 5 mm water
    // offsets. A previously grounded item needs a deeper wash to lift.
    const bool twig=f.Type==Kind::Twig;
    const double ground=twig ? .005 : .0025;
    // BedAt adds up to 3 cm at 11 cm depth. Leave room for actual
    // runoff to unstick an item without toggling at every small ripple.
    const double lift=1.18*ground;
    if (s.Depth>(resting ? lift : ground)) return;

    if (!resting) f.Landed=f.Age;
    f.State=Phase::Rest;
    f.P.Z=s.Height-s.Depth+.0025;
    f.Up=s.BedNormal;
    f.Velocity={};
    f.Turn=0.;
    // Touch refreshed wet adhesion. No wind or foot release in a film.
}
}
