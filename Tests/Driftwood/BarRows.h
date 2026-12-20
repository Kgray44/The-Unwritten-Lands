#pragma once
#include "../../Source/UnwrittenLands/Driftwood/BarMargins.h"
#include <cstdio>

// Write only to a caller-owned diagnostic stream after a complete
// snapshot passes the same BAR2 checks. Read with the local BarView
// file picker. Hex IDs remain strings in JavaScript. Use the C locale.
namespace Driftwood::Bar
{
template<class Ground>
bool writeRows(std::FILE* file,const Ground& g,const Frame& now,std::span<const Row> rows,std::span<const Cut> cuts={})
{
    if (!file) return false;
    const bool withCuts=!cuts.empty();
    if (withCuts ? !margins(g,now,rows,cuts,[](const Row&,const Span&){}) :
        !visit(g,now,rows,[](const Link&){})) return false;
    const auto form=g.Bar();
    const auto id=[](std::uint64_t x){return static_cast<unsigned long long>(x);};
    if (!form || std::fprintf(file,"%s,%016llx%016llx,%016llx,%016llx,%016llx,%.17g,%d,%d,%d\n",
        withCuts ? "BAR2C":"BAR2",id(now.WorldHigh),id(now.WorldLow),id(now.Layout),id(now.Terrain),id(now.Water),
        now.Seconds,form->Split,form->Rejoin,form->Hand)<0) return false;
    for (const auto& r:rows)
    {
        if (std::fprintf(file,"%d,%d,%.17g,%.17g,%.17g",r.MainIndex,r.SideIndex,r.Combined,r.Trunk,r.Branch)<0)
            return false;
        for (const auto& p:{r.Main,r.Side})
        {
            if (std::fprintf(file,",%016llx,%016llx,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g",
                id(p.Vertex),id(p.Prior),p.X,p.Y,p.Z,p.DepthM,p.U,p.V)<0) return false;
        }
        if (withCuts)
        {
            const auto& c=cuts[r.SideIndex];
            const char type=c.Type==Shape::Shared?'S':c.Type==Shape::DryBar?'D':'W';
            if (std::fprintf(file,",%c,%.17g,%.17g",type,c.FromMainM,c.FromSideM)<0) return false;
        }
        if (std::fputc('\n',file)==EOF) return false;
    }
    return !std::ferror(file);
}
}
