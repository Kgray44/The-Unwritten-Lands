#pragma once
#include "LanternEcology.h"
namespace Verdant::Lantern::FloorRelief
{
using Ecology::Site;
using Rules::Unit;
inline constexpr unsigned TileBudget=36, Roles=5, ResidentLimit=TileBudget*Ecology::ResidentTileLimit;
enum class Kind:unsigned { Fern, Moss, Stone, Root, Wood };
constexpr unsigned Limit(Kind k){return k==Kind::Fern?16:k==Kind::Moss?12:k==Kind::Stone?12:k==Kind::Root?3:2;}
constexpr bool Living(Kind k){return k==Kind::Fern;}
constexpr double Chance(Site s)
{
    if(!Ecology::Safe(s)||s.Slope>.34||s.Disturbance>.72)return 0.;
    const double shelter=Ecology::Shelter(s), intact=1.-s.Disturbance;
    return std::clamp((.12+.46*s.Pocket*s.Pocket)*(.35+.65*intact)*(.45+.55*std::max({shelter,s.Moss,s.Bedrock})),0.,.46);
}
constexpr Kind Species(Site s,double roll)
{
    const double fern=Ecology::Core(s)? .40+.23*s.Regrowth : .06;
    const double moss=.12+.20*s.Moss*s.Moisture;
    const double wood=.035+.07*std::max(s.Leaves,s.Needles);
    const double root=.03+.06*s.Duff;
    return roll<fern?Kind::Fern:roll<fern+moss?Kind::Moss:roll<fern+moss+wood?Kind::Wood:roll<fern+moss+wood+root?Kind::Root:Kind::Stone;
}
inline double Scale(Kind k,double x,double y,double z,std::uint64_t seed)
{
    if(!(x>1.&&y>1.&&z>1.)||!std::isfinite(x+y+z))return 0.;
    if(Living(k))return Ecology::Scale(Ecology::Role::Fern,x,y,z,seed,.88,true);
    const double width=k==Kind::Moss?58.:k==Kind::Stone?38.:k==Kind::Root?58.:70.;
    const double height=k==Kind::Moss?12.:k==Kind::Stone?12.:k==Kind::Root?9.:10.;
    // Preserve source proportions. No raised walkable rocks or new obstacles.
    return std::min({.85,width*(.55+.45*Unit(seed))/std::max(x,y),height/z});
}
inline double Radius(Kind k,double x,double y,double z,double scale)
{
    if(Living(k))return Ecology::ClearanceM(Ecology::Role::Fern,x,y,z,scale);
    return .01*(.5*std::hypot(x,y)*scale+z*scale*std::sin(.34)+5.);
}
constexpr double SeatToleranceCm=3.5;
static_assert(ResidentLimit==8100&&Roles==5);
}
