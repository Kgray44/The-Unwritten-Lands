// /std:c++20. Include a frozen Source/UnwrittenLands at 91db2937.
// Emits the immutable triangular support for CheckSpall.py, not a game run.
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/CoveScarps.h"
#include <Landscape/Scarp.h>
#include <Verdant/Terra/Valley.h>
#include <cassert>
#include <cstdio>
#include <limits>

#ifdef NDEBUG
#error Assertions required
#endif

int main()
{
    using Verdant::Aesthetica::FCoveScarps;
    const Coast::Field f{1166,512.,84.};
    auto w=Terra::Valley::GenerateCove(f);
    assert(w.Valid() && FCoveScarps::Eligible(8,&w) && !FCoveScarps::Eligible(7,&w));
    const auto bed=[&](double x,double y){return w.At(x,y).value().ElevationM;};
    struct Input {int X,Y,Index;};
    constexpr Input cells[]={{29,4,291},{26,5,301},{28,5,305},{29,5,306}};
    FCoveScarps group;
    auto observe=[&](FCoveScarps& target,Input cell,double shift)
    {
        int x=cell.X,y=cell.Y;
        double u=(x+Coast::Unit(f.Seed,x,y,985))*(512./144.);
        double v=(y+Coast::Unit(f.Seed,x,y,986))*(512./144.);
        auto b=Mosaic::Bedding(f,x,y,u,v,bed);
        assert(b.Width>0. && w.At(u,v)->ChannelM>26.);
        target.Accepted(cell.Index,x,y,u,v,bed(u,v)+shift,b);
        if (&target==&group)
            std::printf("cell %d %d %.12f %.12f %.12f %.12f %.12f %.12f %.12f\n",
                        x,y,u,v,bed(u,v),b.RiseX,b.RiseY,b.Width,b.Height);
    };
    for (auto cell:cells)
    {
        assert(!group.Resolve(8,&w,1200,bed));
        observe(group,cell,0.);
    }
    group.Accepted(17,27,5,0.,0.,0.,Mosaic::Parting{});
    auto indices=group.Resolve(8,&w,1200,bed);
    assert(indices && (*indices==std::array<int,4>{291,301,305,306}));
    auto duplicate=group;
    observe(duplicate,cells[1],0.);
    assert(!duplicate.Resolve(8,&w,1200,bed));
    for (int mode=0;mode<3;++mode)
    {
        FCoveScarps invalid;
        for (auto cell:cells)
        {
            if (mode==0) cell.Index=1;
            observe(invalid,cell,mode==1?.001:mode==2?std::numeric_limits<double>::quiet_NaN():0.);
        }
        assert(!invalid.Resolve(8,&w,1200,bed));
    }
    assert(!group.Resolve(8,&w,1199,bed) && !group.Resolve(8,&w,1201,bed));
    FCoveScarps badIndex;
    for (auto cell:cells)
    {
        if (cell.Index==306) cell.Index=1200;
        observe(badIndex,cell,0.);
    }
    assert(!badIndex.Resolve(8,&w,1200,bed));
    assert(!group.Resolve(8,&w,1200,[&](int x,int y){return bed(x,y)+(x==104 && y==24?.01:0.);}));
    ++w.Field.Seed;
    assert(!group.Resolve(8,&w,1200,bed));
    --w.Field.Seed;
    ++w.Producer;
    assert(!group.Resolve(8,&w,1200,bed));
    --w.Producer;
    ++w.Digest;
    assert(!group.Resolve(8,&w,1200,bed));
    --w.Digest;
    for (int y=12;y<=24;y+=4) for (int x=88;x<=112;x+=4)
        std::printf("node %d %d %.2f\n",x,y,bed(x,y));
}
