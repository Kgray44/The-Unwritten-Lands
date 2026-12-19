#pragma once
#include "Verdant/Biosphere/Succession.h"
#include "CoastRill.h"
#include <cassert>
#include <map>

namespace B=Verdant::Biosphere;
namespace R=B::Regional;
namespace V=Terra::Valley;

// Test-only owner. Real T3 coarse triangles with the existing fitted creek
// in its local corridor. Conservative dry windows, one authored disk, and
// sampled support substitute for Core's live authority and edited world.
struct Trial
{
    const V::World& Land;
    Coast::Rill River;
    mutable std::map<std::pair<int,int>,Coast::RillVertex> Nodes;
    B::Key Cut=0;
    int Halo=R::RequiredHalo;
    bool Live=true,Unknown=false,Protected=false;
    explicit Trial(const V::World& world):Land(world)
    {
        River.Build(Land.Field,Land.Course,[&](int k){return Land.HeightCm(k);},true,true,true);
        assert(River.Count>1);
    }
    R::Ticket Input(int i,int j) const
    {
        return {{1,4,2,9},Land.Digest,Cut ? 2ull : 1ull,7,12,R::Revision,V::Revision,R::Palette::Expanded,
            {Land.Field,8,i,j,1,1}};
    }
    bool Current(const R::Ticket&) const {return Live;}
    bool Covers(const R::Ticket&,int required) const {return Halo>=required;}
    std::optional<bool> Removed(B::Key id) const {return id==Cut;}
    double Ground(double x,double y) const
    {
        const auto g=Land.At(x,y);
        if (!g) return NAN;
        if (g->ChannelM>18.) return g->ElevationM;
        const auto f=Coast::RillFace(x/River.Pitch,y/River.Pitch);
        const auto node=[&](int i,int j){
            auto [it,inserted]=Nodes.try_emplace({i,j});
            if (inserted)
            {
                const double a=i*River.Pitch,b=j*River.Pitch;
                it->second=River.Vertex(Land.Field,a,b,Land.At(a,b)->ElevationM);
            }
            const auto& p=it->second;
            return .01*(float(100.*(p.Bed+p.Depth))-float(p.Depth*100.));
        };
        return f.At(node(f.X,f.Y),node(f.X+f.Step,f.Y),node(f.X,f.Y+f.Step));
    }
    std::optional<bool> Clear(double x,double y,double radius) const
    {
        if (Unknown) return {};
        if (Protected || std::hypot(x-32.,y-6.)<radius+2.) return false;
        const auto s=Land.At(x,y);
        if (!s) return {};
        return s->ChannelM>4.35+radius && s->CoastM>1.+radius && s->ElevationM>1.1+.32*radius;
    }
    std::optional<bool> Support(const R::Tree& t) const
    {
        const auto clear=Clear(t.X,t.Y,t.Root);
        if (!clear || !*clear) return clear;
        if (Land.At(t.X,t.Y)->ChannelM<5.+t.Root || t.Z<2.) return false;
        for (int j=1;j<=3;++j)
        for (int i=0;i<16;++i)
        {
            const double angle=i*.39269908169872415,r=j*t.Root/3.;
            const auto z=Ground(t.X+r*std::cos(angle),t.Y+r*std::sin(angle));
            if (!std::isfinite(z)) return {};
            if (std::abs(z-t.Z)>t.Relief) return false;
        }
        return true;
    }
};
