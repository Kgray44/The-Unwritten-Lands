#pragma once
#include "SpurGrove.h"
#include <algorithm>
#include <array>
#include <vector>

namespace Verdant::Arbor::SurveyBranches
{
// Keep the existing population and materials. Choose detail against the
// whole signed bank approach, before an eye or controller exists.
struct Selection
{
    static constexpr unsigned Limit=64000;
    struct Pick { double Range; std::uint64_t Id; unsigned Level; };
    std::array<Pick,8> Picks{};
    unsigned Count=0,Charge=0;

    unsigned Level(std::uint64_t id,unsigned fallback) const
    {
        for (unsigned i=0;i<Count;++i) if (Picks[i].Id==id) return Picks[i].Level;
        return fallback;
    }
    static unsigned Base(double d){ return d<18. ? 1u : d<43. ? 2u : 3u; }

    template<class Gate,class Point>
    bool Choose(const SpurGrove::V::Window& area,const Gate& gate,const Point& focus,const Point& from)
    {
        Count=Charge=0;
        const double dx=focus.X-from.X,dy=focus.Y-from.Y,len2=dx*dx+dy*dy;
        if (!(len2>=0. && len2<=32.*32.)) return false;
        std::vector<Pick> ranked;
        for (unsigned tile=0;tile<SpurGrove::V::Tiles;++tile)
        {
            const auto* owner=area.Tile(gate,tile);
            if (!owner) return false;
            const auto batch=owner->Read();
            for (std::size_t i=0;i<batch.Rows.size();++i)
            {
                if (!batch.SpruceAt(i)) continue;
                const auto& t=batch.Rows[i].Tree;
                const double u=t.X-from.X,v=t.Y-from.Y;
                const double s=len2>0. ? std::clamp((dx*u+dy*v)/len2,0.,1.) : 0.;
                const double distance=std::hypot(u-s*dx,v-s*dy);
                if (distance>=32.) continue;
                const unsigned level=distance<13. ? 0u : 1u;
                if (level<Base(std::hypot(t.X-focus.X,t.Y-focus.Y)))
                    ranked.push_back({distance,t.Id,level});
            }
        }
        std::sort(ranked.begin(),ranked.end(),[](Pick a,Pick b){
            return a.Range!=b.Range ? a.Range<b.Range : a.Id<b.Id;
        });
        for (const auto& p:ranked)
        {
            const auto cost=TreeModel::MaxVertices[p.Level];
            if (cost>Limit-Charge || Count>=Picks.size()) continue;
            Picks[Count++]=p;
            Charge+=cost;
        }
        return area.Read(gate)!=nullptr;
    }
};
}
