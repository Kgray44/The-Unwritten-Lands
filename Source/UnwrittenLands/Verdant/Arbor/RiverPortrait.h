#pragma once
#include "SpurGrove.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace Verdant::Arbor::RiverPortrait
{
// Select from the accepted upper grove. Never request a new plant or move a
// grant to accommodate the photographer. All distances here are metres.
struct Frame
{
    double X,Y,Quality;
};
struct Subject
{
    std::uint64_t Id{},Model{};
    unsigned Arms{};
    double Release{},Range{};
    int Reach=-1;
    std::array<Frame,4> Views{};
    unsigned Count{};
    bool Better(const Subject& old,int reach) const
    {
        if (!Count || !Id || !Model || !Arms) return false;
        if (!old.Count) return true;
        if ((Reach==reach)!=(old.Reach==reach)) return Reach==reach;
        const auto score=[](const Subject& s){
            return 1.5*s.Release+s.Views[0].Quality+.025*s.Arms-.005*s.Range;
        };
        return score(*this)!=score(old) ? score(*this)>score(old) : Id<old.Id;
    }
    void Offer(Frame f)
    {
        unsigned i=0;
        while (i<Count && f.Quality<=Views[i].Quality) ++i;
        if (i==Views.size()) return;
        if (Count<Views.size()) ++Count;
        for (unsigned j=Count-1;j>i;--j) Views[j]=Views[j-1];
        Views[i]=f;
    }
};

template<class Gate,class Grid>
Subject Choose(const SpurGrove::V::Window& area,const Gate& gate,const Grid& grid)
{
    Subject best;
    if (!grid.Fall) return {};
    const auto& g=gate.Land;
    const auto& fall=*grid.Fall;
    for (unsigned tile=0;tile<SpurGrove::V::Tiles;++tile)
    {
        const auto* owner=area.Tile(gate,tile);
        if (!owner) return {};
        const auto batch=owner->Read();
        for (std::size_t i=0;i<batch.Rows.size();++i)
        {
            if (!batch.Rows[i].Bank) continue;
            const auto* plan=batch.SpruceAt(i);
            if (!plan) continue;
            if (!gate.Alive()) return {};
            const auto& t=batch.Rows[i].Tree;
            const auto opening=RiverSpruce::Read(g,t.X,t.Y,*plan);
            const auto site=g.Sample(t.X,t.Y);
            if (!opening || opening->Release<=0. || !site || site->Reach<0) continue;
            auto graph=GrowthHistory::Grow(*plan);
            Subject s;
            s.Arms=RiverSpruce::Release(graph,*plan,*opening);
            if (!s.Arms) continue;
            s.Id=t.Id;
            s.Model=SpurGrove::A::Serial(batch.Models[i]);
            s.Reach=site->Reach;
            s.Release=opening->Release;
            s.Range=std::hypot(t.X-fall.Look.X,t.Y-fall.Look.Y);
            // Invert the local rotation used by RiverSpruce::Read. Prefer a
            // side view where the asymmetric crown is legible against water.
            const double bank=std::atan2(opening->Local.Y,opening->Local.X)+
                              RiverSpruce::G::Tau*plan->Traits[1]/3600.;
            for (int j=0;j<16;++j)
            {
                const double angle=RiverSpruce::G::Tau*j/16.;
                const double x=t.X+5.5*std::cos(angle),y=t.Y+5.5*std::sin(angle);
                const auto bed=g.Footprint(x,y,.45);
                const auto face=g.Face(x,y);
                if (!face || grid.Offset(face->X,face->Y,face->Step)<0 || !bed ||
                    bed->MinBankM<1.42 || bed->MinCoastM<1. || bed->MaxGrade>.65 ||
                    bed->ElevationM-bed->DropM<.15) continue;
                const double z=face->Height(x,y);
                if (std::abs(z-t.Z)>1.6) continue;
                bool clear=true;
                for (int k=1;k<11 && clear;++k)
                {
                    const double u=k/11.,a=x+u*(t.X-x),b=y+u*(t.Y-y);
                    const auto tri=g.Face(a,b);
                    clear=tri && tri->Height(a,b)+.35<z+1.61+u*(t.Z+2.-z-1.61);
                }
                if (clear) s.Offer({x,y,std::abs(std::sin(angle-bank))-.35*bed->MaxGrade-.12*std::abs(z-t.Z)});
            }
            if (s.Better(best,fall.Reach)) best=s;
        }
    }
    return area.Read(gate) ? best : Subject{};
}
}
