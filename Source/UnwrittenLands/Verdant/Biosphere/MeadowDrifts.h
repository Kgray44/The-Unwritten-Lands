#pragma once
#include "Landscape.h"
#include <algorithm>
#include <vector>

namespace Verdant::Biosphere
{
// A second age of the existing herbs, confined to the open meadow shoulders.
// Each 6 m cell can set one long, ragged seed head drift across tile edges.
// A permanent stage and parent slot survive changes to the displayed mesh.
inline constexpr int DriftCells=20,DriftMembers=16;
inline constexpr int DriftLimit=DriftCells*DriftMembers;
inline constexpr Key DriftKey(int i,int j,int k)
{
    return LocalId(i,j,k)+(1ull<<40);
}

inline double MeadowMoisture(const Site& s)
{
    return Sat(s.Patch.Water*(1.-.48*s.Patch.Drainage)-.12*s.Salt);
}

inline double MeadowOpening(const Site& s)
{
    const auto& p=s.Patch;
    return Ramp(.20,.59,s.Sun)*Ramp(.22,.54,p.Soil)*(1.-Ramp(.24,.43,p.Grade))*
        (1.-Ramp(.37,.76,p.Canopy))*Ramp(1.45,3.,s.Z)*(1.-Ramp(.48,.89,s.Salt));
}

// Keep a recognisable family across a drift, with shorter companions at
// broken ends. Use the same wet pocket and open turf logic as GladeEdge.
inline Herb MeadowHerb(const Site& s,double family,double member,bool edge)
{
    const auto& p=s.Patch;
    const double damp=MeadowMoisture(s);
    if (s.Salt>.29 && p.Wind>.27) return Herb::Lyme;
    if (damp>.60 && p.Drainage<.32) return Herb::Sedge;
    const Herb main=damp>.47 && family<.30 ? Herb::Fireweed :
        family+.26*damp>.61 ? Herb::Yarrow : Herb::Oat;
    if (edge || member<.24) return Mosaic::Margin(main,p,1.-s.Sun,member);
    return main;
}

inline bool MeadowSpace(double x,double y,double space)
{
    return x>=44.+space && x<72.-space && std::abs(y)<12.-space &&
        std::abs(y)>=2.28+space && std::hypot(x-62.145,y-1.773)>=2.50+space &&
        // Preserve both the V04 aim and the original 106-ResponseA/B stem.
        std::hypot(x-62.4438239,y-1.64837832)>=2.50+space &&
        Coast::PathCover(x,y)>.99;
}

template<class Land>
Status SurveyDrift(int i,int j,const Coast::Field& field,const Land& land,
                   std::span<const Plant> prior,std::span<const Plant> cuts,std::vector<Prospect>& proposals)
{
    if (i<7 || i>11 || j< -2 || j>1 || proposals.size()+DriftMembers>DriftLimit)
        return Status::Unsupported;
    const auto roll=[&](int slot){return Coast::Unit(field.Seed,i,j,6600+slot);};
    const double x0=(i+.22+.56*roll(0))*6.,y0=(j+.22+.56*roll(1))*6.;
    const auto source=land.Read(x0,y0);
    if (!source.Valid()) return Status::Incomplete;
    const double open=MeadowOpening(source);
    const double mosaic=Ramp(-.56,.47,field.Noise(x0,y0,8.5,6521)+.32*source.Patch.Meadow);
    if (roll(2)>=open*(.41+.59*mosaic)) return Status::Ready;
    const double dx=land.Ground(x0+1.,y0)-land.Ground(x0-1.,y0);
    const double dy=land.Ground(x0,y0+1.)-land.Ground(x0,y0-1.);
    if (!std::isfinite(dx+dy)) return Status::Incomplete;
    const double bearing=std::hypot(dx,dy)>.03 ? std::atan2(dx,-dy) : 6.283185307179586*roll(3);
    const double angle=bearing+.74*(roll(4)-.5);
    const double u=std::cos(angle),v=std::sin(angle);
    const double length=2.4+1.25*roll(5),bend=.95*(roll(6)-.5);
    const double family=.65*roll(7)+.35*Ramp(-.50,.50,field.Noise(x0,y0,7.4,872));
    for (int k=0;k<DriftMembers;++k)
    {
        const int slot=12+10*k;
        const double t=2.*(k/2+roll(slot))/8.-1.;
        const double along=t*length;
        const double across=bend*t*t+(.16+.55*roll(slot+1))*(k%2 ? 1. : -1.)*(1.-.46*t*t);
        const double x=x0+u*along-v*across,y=y0+v*along+u*across;
        if (!MeadowSpace(x,y,.18)) continue;
        const auto s=land.Read(x,y);
        if (!s.Valid()) return Status::Incomplete;
        const double potential=MeadowOpening(s)*(.57+.43*mosaic)*(1.-.35*t*t);
        if (roll(slot+2)>=potential) continue;
        const bool edge=std::abs(t)>.74 || std::abs(across)>.61;
        const auto kind=MeadowHerb(s,family,roll(slot+3),edge);
        const auto& spec=Library[int(kind)];
        const double scale=(.81+.27*roll(slot+4))*(1.-.15*t*t);
        const double pad=scale*spec.Pad,space=scale*spec.Space;
        if (!MeadowSpace(x,y,space)) continue;
        const auto clear=land.Clear(x,y,space);
        if (!clear) return Status::Incomplete;
        if (!*clear) continue;
        Plant p{DriftKey(i,j,k),x,y,s.Z,0.,0.,360.*roll(slot+5),scale,
            scale*(.76+.21*s.Patch.Soil+.18*roll(slot+6))*(edge ? .76 : 1.),pad,space,potential,kind};
        const auto overlaps=[&](const Plant& q){return Overlap(p,q);};
        if (std::any_of(prior.begin(),prior.end(),overlaps) ||
            std::any_of(cuts.begin(),cuts.end(),overlaps)) continue;
        bool valid=true;
        const auto seat=Mosaic::Seat(x,y,s.Z,pad,.43,.056*p.Height,false,[&](double a,double b){
            const double z=land.Ground(a,b);
            if (!std::isfinite(z)) valid=false;
            return z;
        });
        if (!valid) return Status::Incomplete;
        if (!seat || seat.Down>.0099) continue;
        p.Z-=seat.Down;
        p.East=seat.East;
        p.North=seat.North;
        proposals.push_back({p,roll(slot+7)+.33*potential});
    }
    return Status::Ready;
}

// Compare all eligible prospects, including suppressed neighbours. Sort
// by stable key for identical writer order regardless of parent traversal.
enum class DriftStop { None, Coverage, Survey, Removal, Capacity, Validation };
struct DriftThinning
{
    int First=0;
    DriftStop Reason=DriftStop::None;
    template<class Edits>
    Status Advance(std::vector<Prospect>& all,const Edits& edits,
                   std::vector<Plant>& plants,const std::array<int,31>& original,int limit)
    {
        if (all.size()>DriftLimit || !edits.Current()) return Status::Cancelled;
        if (!First)
            std::sort(all.begin(),all.end(),[](const auto& a,const auto& b){return a.Value.Id<b.Value.Id;});
        auto totals=original;
        for (const auto& p:plants) ++totals[5+int(p.Kind)];
        // Bound one continuation to 24 contenders against at most 320.
        const int end=std::min(First+24,int(all.size()));
        for (;First<end;++First)
        {
            const auto& a=all[First];
            const auto& p=a.Value;
            if (std::any_of(all.begin(),all.end(),[&](const auto& b){
                return Dominates(b,a) && Overlap(b.Value,p);
            })) continue;
            const auto removed=edits.Removed(p.Id);
            if (!removed) {Reason=DriftStop::Removal;return Status::Incomplete;}
            if (*removed) continue;
            if (++totals[5+int(p.Kind)]>8192 || int(plants.size())>=limit)
            {
                Reason=DriftStop::Capacity;
                return Status::Incomplete;
            }
            plants.push_back(p);
        }
        if (!edits.Current()) return Status::Cancelled;
        return First==int(all.size()) ? Status::Ready : Status::Pending;
    }
};
}
