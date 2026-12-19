#pragma once
#include "../Arbor/Broadleaf.h"
#include "BeltMix.h"
#include "RidgeReview.h"

namespace Verdant::Biosphere::Lineage
{
// Measurements only. Never return a stand, publication ticket or live reference.
struct Band
{
    unsigned Sites{},Bare{},Sheltered{};
    double Sum{};
    void Add(double shade)
    {
        ++Sites;
        Bare+=unsigned(shade<.05);
        Sheltered+=unsigned(shade>=.50);
        Sum+=shade;
    }
    double Mean() const {return Sites ? Sum/Sites : 0.;}
};
struct Coverage
{
    Band Approach,Shoulders,Steep;
    bool Measure(const World& w,const Woodland::Canopy& trees)
    {
        if (!trees.Current(w)) return false;
        for (int y=-446;y<=446;y+=4)
        for (int x=-446;x<=446;x+=4)
        {
            const auto site=w.At(x,y);
            if (!site || site->ElevationM<=0.) continue;
            const bool approach=x>=0 && x<144 && std::abs(y)<48;
            const double grade=std::tan(site->SlopeRad);
            const bool upland=site->ElevationM>=24. && site->ElevationM<=76. &&
                site->ChannelM>=32. && site->CoastM>=24. && grade>=.25;
            if (!approach && !upland) continue;
            const auto f=trees.At(w,x,y);
            if (!f || !(f->Shade>=0. && f->Shade<=1.)) return false;
            if (approach) Approach.Add(f->Shade);
            if (upland) (grade<=.52 ? Shoulders : Steep).Add(f->Shade);
        }
        return Approach.Sites && Shoulders.Sites && Steep.Sites;
    }
};

template<class Mask>
bool Rehearse(const World& w,double density,const Mask& clear,Receipt& result,Coverage& cover)
{
    if (!Eligible(w)) return false;
    Woodland::BeltMix plan;
    if (!plan.Build<true>(w,density,clear,true)) return false;
    Woodland::Canopy trees;
    Receipt check{};
    check.Display=14695981039346656037ull;
    for (const auto& row:plan.Rows())
    {
        const auto& p=row.Tree;
        const auto* a=Woodland::TreeArt::Find(p.Form);
        if (!a || !trees.Add(p)) return false;
        const double radius=(row.Slope ? 1.15 : a->RootM)*p.Scale+GuardM;
        if (!clear(p.X,p.Y,radius) || std::hypot(p.X,p.Y)<radius+6.71 ||
            (p.X> -radius && p.X<68.+radius && std::abs(p.Y)<3.55+radius) ||
            (p.X>43.-radius && p.X<61.+radius && p.Y> -radius && p.Y<7.+radius)) return false;
        const auto* shape=Woodland::TreeArt::CrownFor(p.Form,p.Id);
        const auto key=p.Form*4u+(shape ? shape->Slot : 0u);
        check.Display=((check.Display^p.Id)*1099511628211ull^key)*1099511628211ull;
        check.Original+=unsigned(row.Original);
        check.Slopes+=unsigned(row.Slope);
        check.Physical+=unsigned(a->Intent==Woodland::TreeArt::Collision::ExistingProxy);
        ++check.Total;
    }
    const auto& n=plan.Stats();
    Coverage measured;
    if (check.Original!=n.Original || check.Total!=n.Original+n.Added || check.Physical!=n.Physical ||
        check.Slopes!=n.Slopes || !trees.Freeze<true>(w) || !measured.Measure(w,trees)) return false;
    check.Canopy=trees.Snapshot();
    result=check;
    cover=measured;
    return true;
}
}
