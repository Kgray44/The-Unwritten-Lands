#pragma once
#include "WildEcology.h"
#include <algorithm>

namespace Wilds
{
// SI distances from the animal, not from an observer's camera. Hosts may
// reject a sight cue after a world-static trace. Noise travels a shorter way.
enum class Cue { None, Sight, Footfall, Water };
struct Encounter
{
    double PlanarSquared,Vertical,Speed;
    double StillFor=0.;
};

// Shared by the interest query and the authoritative sensing pass. Bounds
// include wind drift, path extent and animal dimensions in centimetres.
constexpr double ReachCm[]={10800.,1700.,600.,600.,700.,350.,320.,0.,620.};
static_assert(std::size(ReachCm)==Deer+1);
constexpr bool LiveSpecies(int type) {return (type>=0 && type<=Squirrel) || type==Deer;}

inline double AlertDistance(Species type,double speed,bool wary)
{
    const double base=Catalogue[type].AlertRadius*(type==Gull?1.8:1.);
    // Keep a quiet observer's range. A crossing walker is much more
    // conspicuous to a squirrel foraging on the ground.
    const double motion=type==Squirrel ? 1.+.44*Ramp(.12,1.55,speed) : 1.;
    return base*motion*(1.+.52*Ramp(.65,6.5,speed))*(wary?1.45:1.);
}

// Measured from navigation feet. Use the completed capsule change on the
// host. A pending crouch, camera pitch or third-person orbit is not a pose.
// For a scaled-down body never aim above the top of the capsule.
inline constexpr double StandingSightCm=148.;
inline constexpr double SightHeightCm(bool lowered,double halfCm,double eyeOffsetCm)
{
    if (!lowered || !(halfCm>0. && halfCm<StandingSightCm)) return StandingSightCm;
    const double eye=eyeOffsetCm>0. && eyeOffsetCm<=halfCm ? eyeOffsetCm : 0.;
    return std::min(StandingSightCm,halfCm+eye);
}

// Keep the anchor fixed throughout a pause. Several tiny steps must not
// pass for standing still, but a foot settling on uneven ground is fine.
inline bool StillAtAnchor(double speed,double displacementSquared)
{
    return speed>=0. && speed<.12 && displacementSquared>=0. && displacementSquared<.08*.08;
}

inline double WatchingDistance(Species type,double stillFor,bool wary)
{
    // Several seconds of stillness allow a return to cover or forage.
    // The closer zone stays protected even on a very long observation.
    // A passing gull gets a new view of the beach on each circuit.
    if (type>=Count) return 0.;
    if (type==Gull || !LiveSpecies(type)) return AlertDistance(type,0.,wary);
    constexpr double Protected[]={0.,2.8,.6,.38,1.25,3.2,1.9,0.,9.};
    constexpr double Patience[]={0.,3.1,2.1,1.8,2.5,4.2,3.2,0.,5.7};
    static_assert(std::size(Protected)==Deer+1 && std::size(Patience)==Deer+1);
    const double rest=Ramp(Patience[type],Patience[type]+1.25,stillFor);
    return Coast::Mix(AlertDistance(type,0.,wary),Protected[type]*(wary?1.2:1.),rest);
}

inline Cue Notice(Species type,const Encounter& approach,bool wary)
{
    if (type>=Count || !std::isfinite(approach.PlanarSquared) || approach.PlanarSquared<0. ||
        !std::isfinite(approach.Vertical) || !std::isfinite(approach.Speed) || approach.Speed<0.)
        return Cue::None;
    const double speed=Ramp(.65,6.5,approach.Speed);
    const bool aerial=type==Gull;
    // Above a beach, the vertical separation is most of a gull's sightline.
    // Ground and water animals ignore a player on a high ledge overhead.
    const double limit=aerial?31. : type==Thrush?7. : type==Trout?2.75 :
        type==Copper || type==Lantern?2.6:4.;
    if (std::abs(approach.Vertical)>=limit) return Cue::None;
    const bool Paused=approach.Speed<.12 && std::isfinite(approach.StillFor) && approach.StillFor>0.;
    const double range=Paused ? WatchingDistance(type,approach.StillFor,wary) :
        AlertDistance(type,approach.Speed,wary);
    if (approach.PlanarSquared>=range*range) return Cue::None;
    if (type==Trout) return Cue::Water;
    const double noise=type==Squirrel && approach.Speed>=.12 ?
        range*(.42+.24*Ramp(.12,1.55,approach.Speed)+.14*speed) :
        range*(.32+.35*speed);
    if (!aerial && (!Paused || approach.StillFor<.32) && std::abs(approach.Vertical)<2.25 &&
        approach.PlanarSquared<noise*noise) return Cue::Footfall;
    return Cue::Sight;
}

// Signed distances in metres along the three-metre checked escape
// lane and across it. Freeze if the jump would run toward a nearby
// walker in the lane, including a player just beyond the landing.
inline bool RefugeBlocked(double along,double across,double height,double speed)
{
    // Include the *first* point at which a running player can trigger
    // escape. Checking just the landing misses a head-on approach.
    if (!(along>0. && along<AlertDistance(Rabbit,speed,false) && std::abs(height)<2.25)) return false;
    return std::abs(across)<.75+.25*along;
}

inline bool Perceived(Cue cue,bool obstructed)
{
    return cue==Cue::Water || cue==Cue::Footfall || (cue==Cue::Sight && !obstructed);
}
}
