#pragma once
#include "Community.h"
#include "../Biosphere/Woodland.h"
#include "../Terra/Woodland.h"

namespace Verdant::Ecoregions::LivingCanopy
{
namespace W=Biosphere::Woodland;
inline constexpr unsigned Revision=1;
enum class Class : unsigned char { Evergreen,Mixed,Regrowth,Opening,Edge,Hardwood,Exposed };
struct Stand
{
    Class Kind{};
    // Continuous response weights. Age and species are shares of the
    // registered roots, with 101 counted as young adult, never sapling.
    double Density{},Understory{},Evergreen{},Mature{},Young{},Sapling{};
    double RecentGap{},OldGap{},Shelter{},Soil{},Opening{},Broken{},StemsHa{};
    bool Dated{};
    bool operator==(const Stand&) const=default;
};
struct Gaps
{
    std::uint64_t Parent{};
    double X{},Y{};
    double Recent{},Old{}; // actual modelled loss in closure at -8 and -63
};
namespace Local
{
struct Census
{
    double Spruce{},Adult{},Junior{},Seedling{},Damaged{},Near{},Far{};
    void Add(unsigned form,double metres2)
    {
        // Compact radial kernel integrates to pi*r^2/3 on the plane.
        const auto kernel=[&](double r){
            const double t=std::max(0.,1.-metres2/(r*r));
            return t*t*(30000./3.141592653589793)/(r*r);
        };
        const double local=kernel(12.),regional=kernel(28.);
        Near+=local;Far+=regional;
        const double w=.64*local+.36*regional;
        if (form==101 || form==102 || form==103) Spruce+=w;
        if (form==201 || form==301) Seedling+=w;
        else if (form==101) Junior+=w;
        else Adult+=w;
        if (form==103) Damaged+=w;
    }
};
inline Stand Evaluate(const Census& p,const Community& c,const Terra::Woodland::Land& ground,
    const W::Site& site,std::optional<Gaps> past)
{
    using Coast::Ramp;
    using W::Unit;
    Stand s{};
    s.StemsHa=p.Adult+p.Junior+p.Seedling;
    if (s.StemsHa>0.)
    {
        s.Evergreen=Unit(p.Spruce/s.StemsHa);
        s.Mature=Unit(p.Adult/s.StemsHa);
        s.Young=Unit(p.Junior/s.StemsHa);
        s.Sapling=Unit(p.Seedling/s.StemsHa);
        s.Broken=Unit(p.Damaged/s.StemsHa);
    }
    if (past)
    {
        s.RecentGap=past->Recent;
        s.OldGap=past->Old;
        s.Dated=true;
    }
    const double nearWood=Ramp(45.,360.,p.Near),region=Ramp(60.,295.,p.Far);
    const double adults=Ramp(40.,310.,p.Adult+.78*p.Junior);
    const double regrowth=Ramp(22.,130.,p.Seedling)*Ramp(.12,.40,s.Sapling);
    const double occupied=Ramp(18.,145.,s.StemsHa);
    s.Soil=Unit(.50*site.Soil+.25*ground.Pocket+.25*Ramp(.06,.44,ground.SoilDepthM));
    s.Shelter=Unit(.50*ground.Shelter+.27*(1.-site.Exposure)+.23*region);
    const double clearing=Unit(c.Weight(Family::Meadow)+c.Weight(Family::Clearing));
    const double exposed=Unit(std::max(Ramp(.40,.80,site.Bedrock),
        .75*Ramp(.51,.92,site.Exposure)+.25*(1.-s.Soil)));
    const double bare=(1.-nearWood)*(1.-.50*region);
    const double old=Ramp(.035,.32,s.OldGap),fresh=Ramp(.02,.21,s.RecentGap);
    s.Opening=Unit(std::max({bare,clearing*(1.-.65*nearWood),fresh*(1.-.5*regrowth)}));
    const double habitat=Unit(.25*s.Soil+.25*s.Shelter+.27*c.Density+.23*c.Moisture);
    const double connected=.36*adults+.27*nearWood+.24*region+.13*regrowth;
    s.Density=Unit(occupied*(.75*connected+.25*habitat)*(1.-.84*s.Opening)*
                   (1.-.60*exposed)*(1.-.18*s.Broken));
    // Regeneration is allowed to be intense beneath a recent opening.
    // A dark, well occupied stand can have a sparse lower layer.
    const double recruit=Unit(.48*regrowth+.18*s.Broken+.31*fresh+.22*old+
        .22*c.Weight(Family::Young)+.20*region*(1.-nearWood));
    s.Understory=Unit((.19+.81*s.Soil)*(.40+.60*c.Moisture)*
        (.22*s.Shelter+.96*recruit)*(1.-.61*s.Density*s.Mature)*(1.-.68*clearing));

    // Labels are for sampling strata only. No consumer should branch
    // geometry on a label. Low stocking alone cannot establish a meadow.
    if (exposed>.63 && nearWood<.45) s.Kind=Class::Exposed;
    else if (s.Opening>.48 && (clearing>.24 || fresh>.45) && nearWood<.42) s.Kind=Class::Opening;
    else if (regrowth>=.43 && p.Near>=120.) s.Kind=Class::Regrowth;
    else if (s.Density<.36 || nearWood<.35 || region<.28) s.Kind=Class::Edge;
    else if (s.Evergreen>=.72) s.Kind=Class::Evergreen;
    else if (s.Evergreen>=.16) s.Kind=Class::Mixed;
    else s.Kind=Class::Hardwood;
    return s;
}
}

class Index
{
    static constexpr int Side=64;
    struct Root {double X,Y;unsigned Form;int Next;};
    std::vector<Root> Roots;
    std::vector<int> Head;
    std::uint64_t Snapshot{};
    std::size_t Total{};
    bool Bad{};
    bool Stop(){Bad=true;return false;}
    static int Bin(double x){return std::clamp(int(std::floor((x+512.)/16.)),0,Side-1);}
    bool Matches(const W::World& w,const W::Canopy& trees) const
    {
        return !Bad && Snapshot && trees.Current(w) && trees.Snapshot()==Snapshot &&
            trees.Count()==Total && w.Field.Seed==204 && w.Digest==0x845b1ddbu;
    }
public:
    bool Begin(const W::World& w,const W::Canopy& trees,std::uint64_t expectedSnapshot)
    {
        if (Bad || Snapshot || !expectedSnapshot || !trees.Count() ||
            !Terra::Woodland::Supported(w)) return Stop();
        Snapshot=expectedSnapshot;
        Total=trees.Count();
        if (!Matches(w,trees)) return Stop();
        Roots.reserve(Total);
        Head.assign(Side*Side,-1);
        return true;
    }
    bool Ready() const {return !Bad && Total && Roots.size()==Total && Head.size()==Side*Side;}
    bool Step(const W::World& w,const W::Canopy& trees,unsigned budget)
    {
        if (!Matches(w,trees) || Head.size()!=Side*Side) return Stop();
        while (budget && Roots.size()<Total)
        {
            --budget;
            const auto a=trees.Parent(Roots.size());
            if (!a) return Stop();
            switch (a->Form)
            {
                case 101:case 102:case 103:case 201:case 202:case 203:case 301:case 302:break;
                default:return Stop();
            }
            auto& h=Head[Bin(a->X)+Side*Bin(a->Y)];
            Roots.push_back({a->X,a->Y,a->Form,h});
            h=int(Roots.size())-1;
        }
        return true;
    }
    std::optional<Stand> At(const W::World& w,const W::Canopy& trees,double x,double y,
        const Profiles& profiles=Defaults,std::optional<Gaps> history={}) const
    {
        if (!Ready() || !Matches(w,trees) || !(std::abs(x)<=496. && std::abs(y)<=496.)) return {};
        const auto site=w.At(x,y);
        if (!site) return {};
        const auto c=Sample(w,x,y,*site,std::nullopt,profiles);
        return c ? FromSite(w,trees,x,y,*site,*c,history) : std::nullopt;
    }
    // Same-frame values for one accepted colony. Never substitute a
    // neighbourhood average for the point sample.
    std::optional<Stand> FromSite(const W::World& w,const W::Canopy& trees,double x,double y,
        const W::Site& site,const Community& c,std::optional<Gaps> history={}) const
    {
        if (!Ready() || !Matches(w,trees) || !(std::abs(x)<=496. && std::abs(y)<=496.)) return {};
        if (history && !(history->Parent==Snapshot && history->X==x && history->Y==y &&
            history->Old>=0. && history->Old<=1. &&
            history->Recent>=0. && history->Recent<=1.)) return {};
        const auto ground=Terra::Woodland::FromSite(w,x,y,site);
        if (!ground) return {};
        Local::Census p;
        for (int j=Bin(y-28.);j<=Bin(y+28.);++j)
        for (int i=Bin(x-28.);i<=Bin(x+28.);++i)
        for (int k=Head[i+j*Side];k>=0;k=Roots[k].Next)
        {
            const auto& a=Roots[k];
            const double dx=a.X-x,dy=a.Y-y,d2=dx*dx+dy*dy;
            if (d2<784.) p.Add(a.Form,d2);
        }
        return Local::Evaluate(p,c,*ground,site,history);
    }
};
}
