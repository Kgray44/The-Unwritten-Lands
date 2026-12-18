#pragma once
#include "WildEcology.h"

namespace Wilds
{
// Detached gait planner. Coordinates are metres in the animal's local frame.
// The caller owns the actual terrain probes and selects the travel corridor.
// Missing support is not a flat floor. No mount or player movement authority.
struct Support
{
    bool Valid=false,Clear=false;
    double Ground=0.,WaterDepth=0.;
};
struct Surroundings
{
    double Range=100.,Speed=0.,HeadingCos=1.,Noise=0.;
    bool LineOfSight=false;
    double Light=8.,Rain=0.,Wind=1.,Shelter=0.,LeaderGap=0.;
    bool Trunk=false;
};
struct Body
{
    uint32_t Id;
    double Seconds=0.,Distance=0.,Speed=0.,Phase=0.,AlertUntil=-1.;
    State Mode=State::Rest;
    double Pitch=0.,Roll=0.,Height=0.;
    std::array<double,4> Feet{};
};
struct Frame
{
    // fore/hind and left/right separation as fractions of body length.
    double StanceLength,Track,Reach,EyeHeight,Acceleration,Brake;
};
inline Frame Skeleton(Species species)
{
    switch (species)
    {
    case Squirrel: return {.48,.22,.095,.11,8.,13.};
    case Rabbit: return {.36,.26,.12,.18,10.,15.};
    case Raccoon: return {.45,.21,.15,.27,3.,6.};
    case Deer: return {.48,.18,.23,.95,5.,8.};
    case Horse: return {.55,.22,.35,1.62,4.,6.};
    default: return {};
    }
}

// Test one bounded host step, without a viewer or an input clock. The
// four supports and stopping probe must be sampled from the same world
// revision. No extrapolation through missing collision or a ledge.
inline bool Advance(Body& B,Species type,const Surroundings& Input,double dt,
                    const std::array<Support,4>& Feet,const Support& Ahead)
{
    if (type<Rabbit || type>=Count || !(dt>0. && dt<=.1) || !B.Id) return false;
    if (!std::isfinite(Input.Range) || Input.Range<0. || !std::isfinite(Input.Speed) ||
        !std::isfinite(Input.HeadingCos) || !std::isfinite(Input.Noise) ||
        !std::isfinite(Input.Light) || !std::isfinite(Input.Wind) || Input.Wind<0. ||
        !std::isfinite(Input.Shelter) || !std::isfinite(Input.Rain) ||
        !std::isfinite(Input.LeaderGap)) return false;
    const auto valid=[](const Support& P)
    {
        return P.Valid && P.Clear && std::isfinite(P.Ground) &&
            std::isfinite(P.WaterDepth) && P.WaterDepth>=0.;
    };
    if (!std::all_of(Feet.begin(),Feet.end(),valid)) return false;
    const auto& Def=Catalogue[type];
    const auto FrameDef=Skeleton(type);
    double Floor=0.,Depth=0.;
    for (const Support& Foot:Feet)
    {
        Floor+=.25*Foot.Ground;
        Depth+=.25*Foot.WaterDepth;
    }
    const double Pitch=.5*(Feet[0].Ground+Feet[1].Ground-Feet[2].Ground-Feet[3].Ground)/
                       (Def.Length*FrameDef.StanceLength);
    const double Roll=.5*(Feet[1].Ground+Feet[3].Ground-Feet[0].Ground-Feet[2].Ground)/
                      (Def.Length*FrameDef.Track);
    const double Sight=Def.AlertRadius*(1.+.4*std::clamp(Input.Speed/6.,0.,1.));
    const double Sound=Def.AlertRadius*std::clamp(Input.Noise,0.,1.)/(1.+.05*Input.Wind);
    const bool Seen=Input.LineOfSight && Input.HeadingCos>-.45 && Input.Range<Sight;
    const bool Heard=Input.Range<Sound;
    const bool Watch=!Seen && Input.LineOfSight && Input.Range<Sight*1.4 && Input.HeadingCos>.1;
    if (Seen || Heard) B.AlertUntil=B.Seconds+2.+Unit(B.Id)*2.;
    const bool Flee=B.Seconds<B.AlertUntil;
    const bool Deep=Depth>FrameDef.EyeHeight*.72;
    const bool Trunk=type==Squirrel && Input.Trunk && Flee && !Deep;
    const double Active=Activity(type,Input.Light,Input.Rain,Input.Wind,Input.Shelter);
    const double Alert=Flee?1.:0.;
    const auto Step=Footfall(type,B.Phase/Def.BeatHz,Pitch,Roll,Alert,Active,Input.LeaderGap,Trunk,Deep,Watch);
    B.Seconds+=dt;
    const bool Passable=valid(Ahead) && (Trunk || Deep ||
        (std::hypot(Pitch,Roll)<.69 && std::abs(Ahead.Ground-Floor)<=FrameDef.Reach));
    const double Desired=Passable ? Step.Speed : 0.;
    B.Mode=Passable ? Step.Behavior : State::Watch;
    const double Next=B.Speed+std::clamp(Desired-B.Speed,-FrameDef.Brake*dt,FrameDef.Acceleration*dt);
    const double Progress=Passable ? (B.Speed+Next)*dt*.5 : 0.;
    B.Distance+=Progress;
    B.Phase+=Progress/(Def.Cruise/Def.BeatHz);
    B.Speed=Passable ? Next : 0.;
    B.Pitch=Step.Pitch;
    B.Roll=Step.Roll;
    B.Height=Floor+(Deep?Depth-.16*FrameDef.EyeHeight:.64*FrameDef.EyeHeight);
    for (int i=0;i<4;++i)
        B.Feet[i]=Feet[i].Ground+(Deep ? Depth*.52 : 0.)+
                  (Passable ? Step.Lift[i]*std::min(1.,B.Speed/Def.Cruise*4.) : 0.);
    return true;
}
}
