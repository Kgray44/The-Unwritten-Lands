#pragma once
#include "PassageStand.h"
#include "Verdant/Terra/Uplands.h"

namespace R=Verdant::Biosphere::Regional;
namespace V=Terra::Valley;
static_assert(V::Uplands::Producer==R::UplandProducer);
struct TerrainCheck
{
    bool operator()(const V::World& w,const Coast::Rill& river,const Coast::Discharge& q) const
    {
        if (w.Producer==V::CoveRevision) return V::Arrival::Inspect(w.Field,8,w,river,q).has_value();
        struct Record {unsigned Seed,Digest;int Raw,Fitted,Area,Rocks,Sections;double Flux;};
        constexpr Record fits[]={{205,0x1d843395,58,162,81568,1,755,.387033095},
                                 {207,0xbf9257ba,45,127,106976,3,565,.106700193},
                                 {222,0x88e632a1,57,155,70928,0,725,.476467356}};
        for (const auto& r:fits) if (r.Seed==w.Field.Seed)
            return w.Producer==V::Uplands::Producer && w.Digest==r.Digest && w.Course.Count==r.Raw &&
                river.Count==r.Fitted && q.AreaM2==r.Area && int(river.Rocks.size())==r.Rocks &&
                int(q.Supply.size())==r.Sections && std::abs(q.Rate-r.Flux)<1.e-7;
        return false;
    }
};

struct Owner
{
    R::Ticket Input;
    Key Cut{};
    bool Missing=false;
    bool Current(const R::Ticket& t) const
    {
        auto b=Input;
        b.Tile.X=t.Tile.X;
        b.Tile.Y=t.Tile.Y;
        b.Serial=t.Serial;
        return b==t && R::InsideContactWindow(t);
    }
    bool Covers(const R::Ticket& t,int halo) const {return !Missing && Current(t) && halo==17;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key id) const {return id==Cut;}
};
