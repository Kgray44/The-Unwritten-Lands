#pragma once
#include "ReiterationCover.h"
#include "../Ecoregions/LivingCanopy.h"

namespace Verdant::Biosphere::Woodland::ReiterationTrial
{
namespace LC=Ecoregions::LivingCanopy;
static_assert(LC::Revision==1);
struct Baseline
{
    const World& Land;
    const Canopy& Parents;
    const BeltMix& Belt;
    const LC::Index& Habitat;
    const Ecoregions::Profiles& Profiles;
    unsigned Version;
    std::uint64_t Display;
};
struct Cell
{
    int X,Y;
    bool Tip;
    double Meadow,Clearing,Sum,Opening,StemsHa; // meaningful only if Known
    bool Known=true;
    bool Clear() const {return Known && Opening<.48 && StemsHa>0.;}
};
struct Cells
{
    // Whole branch is at most 6.307 m from its donor. The 2 m grid
    // footprint with ties and pose guard fits in 9 by 9 cells.
    std::array<Cell,81> Rows{};
    unsigned Count=0;
    bool Open=false;
    std::span<const Cell> Read() const {return {Rows.data(),Count};}
    bool Sample(const Baseline& base,const Cover& shape)
    {
        Count=0;
        Open=false;
        if (!shape.Count || !base.Habitat.Ready()) return false;
        // Head first so a cell shared with the climbing stem remains
        // a tip observation. Never stop at the first known rejection.
        for (unsigned n=shape.Count;n>0;--n)
        {
            const auto& d=shape.Parts[n-1];
            const double r=d.R+C::Pad;
            const int x0=int(std::ceil((d.X-r-1.)*.5)),x1=int(std::floor((d.X+r+1.)*.5));
            const int y0=int(std::ceil((d.Y-r-1.)*.5)),y1=int(std::floor((d.Y+r+1.)*.5));
            for (int j=y0;j<=y1;++j) for (int i=x0;i<=x1;++i)
            {
                const int x=2*i,y=2*j;
                const double a=std::max(0.,std::abs(x-d.X)-1.),b=std::max(0.,std::abs(y-d.Y)-1.);
                if (a*a+b*b>r*r+1.e-12) continue;
                bool seen=false;
                for (const auto& c:Read()) if (c.X==x && c.Y==y) {seen=true;break;}
                if (seen) continue;
                if (Count==Rows.size() || std::abs(x)>496 || std::abs(y)>496) return false;
                const auto site=base.Land.At(x,y);
                if (!site) return false;
                if (site->ElevationM<=0.)
                {
                    Rows[Count++]={x,y,n==shape.Count,0.,0.,0.,0.,0.,false};
                    Open=true;
                    continue;
                }
                const auto e=Ecoregions::Sample(base.Land,x,y,*site,std::nullopt,base.Profiles);
                if (!e) return false;
                const auto s=base.Habitat.FromSite(base.Land,base.Parents,x,y,*site,*e);
                if (!s || s->Dated || s->RecentGap!=0. || s->OldGap!=0. ||
                    !(s->Opening>=0. && s->Opening<=1. && s->StemsHa>=0. && std::isfinite(s->StemsHa))) return false;
                // Preserve the float addition used by LC::Local::Evaluate.
                const auto m=e->Weight(Ecoregions::Family::Meadow),c=e->Weight(Ecoregions::Family::Clearing);
                if (!(m>=0.f && m<=1.f && c>=0.f && c<=1.f)) return false;
                const Cell cell{x,y,n==shape.Count,m,c,Unit(m+c),s->Opening,s->StemsHa};
                Rows[Count++]=cell;
                Open|=!cell.Clear();
            }
        }
        return Count>0;
    }
};

// Same conservative upper cover as the existing woodland headroom test.
// Owner still checks the registered ground, highest water and local rights.
inline bool Headroom(const World& w,const Cover& shape)
{
    for (const Disc& d:shape.Read())
    {
        const auto p=Terra::Woodland::CrownFootprint(w,d.X,d.Y,d.R+C::Pad);
        if (!p || !(d.Low-C::Pad>p->Z+p->Above+2.35)) return false;
    }
    return shape.Count!=0;
}
}
