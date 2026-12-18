#pragma once

#include "../Habitat.h"
#include <array>
#include <cmath>

// SI units for the recipe. No view, local RNG, frame counter or render LOD inputs.
// Append species, never renumber them. Bump HabitatVersion when changing site identity.
namespace Wilds
{
using Coast::Ramp;
using Coast::Scramble;
enum Species : uint8_t { Gull, Thrush, Copper, Lantern, Trout, Rabbit, Squirrel, Raccoon, Deer, Horse, Count };
enum class Gait { Soar, Flit, Flutter, Drift, Fin, Bound, Climb, Amble, Trot, Canter };
enum class Niche { Shore, ForestEdge, Flowers, Marsh, Pool, Brush, Crown, Riparian, Glade, Pasture };
enum class State { Rest, Watch, Feed, Flee, Follow, Roost, Swim, Climb };
enum class Rhythm { Day, Twilight, Night };
enum class Tier { Ambient, Individual };
struct SpeciesInfo
{
    const char* Name;
    Niche Where;
    Gait Motion;
    Rhythm When;
    Tier Simulation;
    double Length, SpanOrHeight, MassKg, AlertRadius, Cruise, BeatHz, DrawRange, HearRange;
    int Group;
};

constexpr SpeciesInfo Catalogue[]={
    {"Silver gull", Niche::Shore,Gait::Soar,Rhythm::Day,Tier::Ambient,.54,1.32,.88,10,9,3.3,260,95,6},
    {"Varied thrush",Niche::ForestEdge,Gait::Flit,Rhythm::Day,Tier::Ambient,.24,.40,.082,6,6,7.4,85,50,1},
    {"Copper butterfly",Niche::Flowers,Gait::Flutter,Rhythm::Day,Tier::Ambient,.022,.055,.0002,1.35,1.5,9,25,0,5},
    {"Lantern beetle",Niche::Marsh,Gait::Drift,Rhythm::Night,Tier::Ambient,.015,.026,.0001,.8,.38,18,32,0,11},
    {"Stream trout",Niche::Pool,Gait::Fin,Rhythm::Twilight,Tier::Ambient,.265,.072,.18,2.45,.65,2.4,35,0,3},
    {"Brush rabbit",Niche::Brush,Gait::Bound,Rhythm::Twilight,Tier::Individual,.41,.24,1.4,6,4,3.15,75,0,1},
    {"Pine squirrel",Niche::Crown,Gait::Climb,Rhythm::Day,Tier::Individual,.32,.12,.26,4,3.5,4.5,65,0,1},
    {"Raccoon",Niche::Riparian,Gait::Amble,Rhythm::Night,Tier::Individual,.78,.29,7,7,1.15,1.6,95,0,1},
    {"Coastal deer",Niche::Glade,Gait::Trot,Rhythm::Twilight,Tier::Individual,1.6,.94,70,22,4.3,2.1,180,0,3},
    {"Horse",Niche::Pasture,Gait::Canter,Rhythm::Day,Tier::Individual,2.4,1.53,470,14,6.4,1.7,230,0,3}
};
static_assert(std::size(Catalogue)==Count);
constexpr uint32_t HabitatVersion=1;
inline uint32_t Site(uint32_t seed,int recipe,Species species,int cellX,int cellY)
{
    const auto root=Scramble(seed ^ 0xc8f91e23u ^ (HabitatVersion<<24) ^ (uint32_t(recipe)<<8) ^ species);
    return Scramble(Scramble(root ^ uint32_t(cellX)) ^ uint32_t(cellY));
}
inline uint32_t Member(uint32_t site,int slot) {return Scramble(site^Scramble(uint32_t(slot)+1));}
inline double Unit(uint32_t id) {return (Scramble(id)>>8)/16777216.;}

struct SiteConditions
{
    double Trees, Grass, Food, Shelter, Slope, Water, Depth, Current, Disturbance;
    bool Salt;
};
inline double Fitness(Species type,const SiteConditions& c)
{
    const double dry=(1.-Ramp(.15,.57,c.Slope))*(1.-.85*c.Disturbance);
    const double forage=dry*c.Food;
    switch(Catalogue[type].Where)
    {
    case Niche::Shore: return c.Salt ? Ramp(.2,2.,c.Depth) : 0.;
    case Niche::Pool: return c.Salt ? 0. : Ramp(.10,.20,c.Depth)*(1.-Ramp(.7,2.3,c.Current));
    case Niche::ForestEdge: return dry*(.35+.65*c.Shelter)*c.Trees;
    case Niche::Flowers: return forage*c.Grass*(1.-.8*c.Trees);
    case Niche::Marsh: return dry*c.Water*c.Grass*(.5+.5*c.Shelter);
    case Niche::Brush: return forage*c.Grass*(.35+.65*c.Shelter);
    case Niche::Crown: return c.Trees*c.Shelter;
    case Niche::Riparian: return forage*c.Water*c.Shelter;
    case Niche::Glade: return forage*c.Grass*(1.-.5*c.Trees);
    case Niche::Pasture: return forage*c.Grass*(1.-c.Trees)*(1.-Ramp(.05,.25,c.Slope));
    }
    return 0.;
}
inline double Activity(Species species,double sun,double rain,double wind,double shelter)
{
    const double day=Ramp(-4.,4.,sun);
    const auto when=Catalogue[species].When;
    const double light=when==Rhythm::Day ? day : when==Rhythm::Night ? 1.-day :
        .35+.65*(1.-Ramp(2.,17.,std::abs(sun)));
    if (species==Trout) return light*(1.-.25*rain);
    const double exposed=wind*(1.-.68*shelter);
    const bool fragile=species==Copper || species==Lantern;
    const double fair=1.-Ramp(fragile?.05:.28,fragile?.5:.96,rain);
    const double air=1.-Ramp(fragile?4.:10.,fragile?10.:19.,exposed);
    return light*fair*air;
}

// Analytic response from the host's last approach event. Reversing through
// the release ramp starts from the actual value, even after a dormant period.
constexpr double ReactionTime(Species type) {return type==Rabbit?.96:.68;}

// A short attentive pause precedes the first bound. Both pose and travel
// are functions of a single continuous signal, including on interruption.
struct RabbitReaction
{
    double Listen,Travel;
};
inline RabbitReaction RabbitResponse(double alert,bool hold)
{
    const double u=std::clamp((alert-.18)/.82,0.,1.);
    return {Ramp(0.,.055,alert)*(hold?1.:1.-Ramp(.18,.5,alert)),
            hold?0.:u*u*(2.-u)};
}

struct Alarm
{
    double Epoch=-60., Initial=0., Target=0.;
    double At(double t,Species type=Gull) const
    {
        return Coast::Mix(Initial,Target,Ramp(0.,Target>Initial ? ReactionTime(type) : 4.6,t-Epoch));
    }
    void Set(double now,bool detected,Species type=Gull)
    {
        if (detected==(Target>0.)) return;
        Initial=At(now,type);
        Epoch=now;
        Target=detected?1.:0.;
    }
};

inline double ReturnTurn(double time,double epoch,double start,bool scared)
{
    const double elapsed=time-epoch;
    if (scared) return start*(1.-Ramp(0.,.26,elapsed));
    return Coast::Mix(start,1.,Ramp(0.,.41,elapsed))*(1.-Ramp(4.19,4.6,elapsed));
}

// Normalized paw phases (LF RF LH RH) and contact fractions. IK targets
// use the local surface gradient, not a character movement capsule.
struct Stride
{
    std::array<double,4> Lift;
    double Pitch, Roll, Speed, Cycle;
    State Behavior;
};
inline Stride Footfall(Species species,double seconds,double grade,double cross,
                       double alarm,double activity,double leaderDistance,bool trunk,bool deep,
                       bool curious=false)
{
    const auto& a=Catalogue[species];
    const bool climb=trunk && a.Motion==Gait::Climb;
    const bool swim=deep && !climb;
    const State behavior=climb ? State::Climb : swim ? State::Swim : alarm>.05 ? State::Flee :
        curious ? State::Watch : activity<.14 ? State::Rest :
        a.Group>1 && leaderDistance>3. ? State::Follow : State::Feed;
    const double effort=behavior==State::Rest || behavior==State::Watch ? 0. :
        swim?.24 : climb?.56 : behavior==State::Follow?.55 : .11+.89*alarm;
    const double speed=a.Cruise*effort/(1.+std::abs(grade)*1.8);
    const double cycle=seconds*a.BeatHz;
    const bool bound=a.Motion==Gait::Bound || climb;
    const std::array<double,4> offset=swim ? std::array<double,4>{0.,.5,.25,.75} :
        bound ? std::array<double,4>{.04,0.,.44,.44} :
        a.Motion==Gait::Trot ? std::array<double,4>{0.,.5,.5,0.} :
        a.Motion==Gait::Canter ? std::array<double,4>{0.,.20,.48,.68} :
        std::array<double,4>{0.,.5,.75,.25};
    Stride s{{},climb ? 1.48 : swim ? 0. : std::atan(grade),
             swim ? 0. : -std::atan(cross),speed,cycle,behavior};
    for (int i=0;i<4;++i)
    {
        const double u=cycle+offset[i]-std::floor(cycle+offset[i]);
        s.Lift[i]=effort*a.SpanOrHeight*.24*std::sin(3.14159265*std::min(1.,u/(bound?.62:.45)));
    }
    return s;
}
}
