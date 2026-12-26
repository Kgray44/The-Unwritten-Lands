#pragma once
#include "GroundCanopyResponse.h"
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::HanamiSpringHabitat
{
// V8 is a presentation population revision on the exact V7 mapped owner,
// not a new geography, seed or canopy identity. It never changes a root ID.
inline constexpr unsigned SwardTier=2,ShadeCap=32,PerGrassParent=12;
template<class Site> bool Eligible(const Site& H){
    return H.Biome.Active&&std::isfinite(H.Biome.HanamiFloor)&&H.Biome.HanamiFloor>=.65&&
        H.Valid&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001&&H.Slope<=.40&&H.NormalZ>=.92&&
        H.RockPotential<.60&&H.DrainageDistanceM>=1.4;
}
template<class Site> bool Meadow(const Site& H,double Light){
    return Eligible(H)&&std::isfinite(Light)&&Light>=.62&&Light<=1.&&H.Moisture>=.22&&H.Biome.Grass>0.;
}
template<class Site> bool Shade(const Site& H,double Light){
    return Eligible(H)&&std::isfinite(Light)&&Light>=0.&&Light<=.66&&H.Moisture>=.32&&H.Biome.Fern>0.;
}
// Explicit private ecological guild trial. Keep the existing absolute lottery
// slots; this only checks the chosen role's actual habitat, rather than gating
// every understory plant on the availability of ferns.
template<class Site> bool ShadeGuild(const Site& H,double Light,unsigned RoleIndex){
    if(!Eligible(H)||!std::isfinite(Light+H.Moisture)||Light<0.||Light>1.||H.Moisture<.32)return false;
    switch(RoleIndex){
    case 0:return Shade(H,Light); // exact existing fern rule
    case 1:return H.Biome.Shrub>0.&&Light>.12&&Light<.78; // dappled middle shrub
    case 2:return H.Biome.Shrub>0.&&Light<.78; // lower shrub, sheltered or margin
    case 3:return H.Biome.Shrub>0.&&Light>.12&&Light<.78&&H.Moisture>.50; // moist nettle fringe
    default:return false;
    }
}
// Authored ShrubMiddle source is approximately 1.0–1.37m native high.
// Preserve the original visual scale; only the proven medium guild may exceed
// the original low understory ceiling, never the source-size ceiling.
inline bool ShadeHeightAllowed(bool Guilds,unsigned RoleIndex,double NativeHeight,double Scale){
    if(!std::isfinite(NativeHeight+Scale)||NativeHeight<=0.||Scale<=0.)return false;
    return NativeHeight*Scale<=(Guilds&&RoleIndex==1?1.40:.85);
}
struct RoutePoint{double X=0.,Y=0.;};
// Native static transform seats bottom BBox center and aligns +Z to terrain.
// Circumradius plus the projected full native height bounds every rotated
// corner conservatively. The existing geometric route margin is independent.
inline double MediumShrubRadius(double Width,double Depth,double Height,double Scale,double NX,double NY,double NZ){
    if(!std::isfinite(Width+Depth+Height+Scale+NX+NY+NZ)||Width<=0.||Depth<=0.||Height<=0.||Scale<=0.||NZ<=0.)return -1.;
    const double Horizontal=std::hypot(NX,NY),Length=std::hypot(Horizontal,NZ);
    return Scale*(.5*std::hypot(Width,Depth)+Height*Horizontal/Length);
}
inline bool MediumShrubRouteClear(RoutePoint Root,double Radius,RoutePoint Spawn,RoutePoint ArrivalEnd,RoutePoint Approach,RoutePoint Grove,RoutePoint Bank){
    if(!std::isfinite(Root.X+Root.Y+Radius+Spawn.X+Spawn.Y+ArrivalEnd.X+ArrivalEnd.Y+Approach.X+Approach.Y+Grove.X+Grove.Y+Bank.X+Bank.Y)||Radius<=0.)return false;
    if(std::hypot(Root.X-Spawn.X,Root.Y-Spawn.Y)<=2.+Radius)return false;
    const auto Segment=[&](RoutePoint A,RoutePoint B){
        const double DX=B.X-A.X,DY=B.Y-A.Y,L=DX*DX+DY*DY;
        if(!(L>1.e-9))return false; // no unknown/degenerate route clearance
        const double T=std::clamp(((Root.X-A.X)*DX+(Root.Y-A.Y)*DY)/L,0.,1.);
        return std::hypot(Root.X-(A.X+T*DX),Root.Y-(A.Y+T*DY))>.90+Radius;
    };
    return Segment(Spawn,ArrivalEnd)&&Segment(Approach,Grove)&&Segment(Grove,Bank);
}
inline double GrassScale(double UnitRoll){return .88+.24*std::clamp(UnitRoll,0.,1.);}
inline double ShadeScale(double UnitRoll){return .86+.10*std::clamp(UnitRoll,0.,1.);}
inline double FernScale(double Original,double Width,double Light,double Roll){
    if(!std::isfinite(Original+Width+Light+Roll)||Original<=0.||Width<=0.||Light<0.||Light>1.)return Original;
    // Keep occasional mature fans, not uniformly oversized carpets. Never
    // enlarge existing native source, preserve the original heel reservation.
    const double Maximum=Roll<.12?1.10:(.70+.24*(1.-Light)+.08*std::clamp(Roll,0.,1.));
    return std::min(Original,std::max(.55,Maximum/Width));
}
}
