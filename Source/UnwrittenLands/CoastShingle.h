#pragma once

#include "CoastRill.h"

namespace Coast
{
// Metres in the island frame. Feed the same bar width and cut-bank
// asymmetry into the cosmetic shingle as the carved terrain.
struct Shingle
{
    double X,Y,Length,Width,Height,Heading;
};

template<class Visit>
void ScatterShingle(const Field& field,const Rill& course,const Visit& visit)
{
    for (int i=1;i<course.Count;++i)
    {
        const auto& a=course.Path[i-1];
        const auto& b=course.Path[i];
        const double span=b.Along-a.Along;
        const double dx=(b.X-a.X)/span,dy=(b.Y-a.Y)/span;
        const double grade=Ramp(.012,.125,(a.Z-b.Z)/span);
        for (int side : {-1,1})
        for (int j=0;j<12;++j)
        {
            auto random=[&](U32 layer){return Unit(field.Seed,i,side*(j+1),layer);};
            const double t=random(216);
            const double station=a.Along+t*span;
            const double width=Mix(course.Width[i-1],course.Width[i],t);
            const double turn=Mix(course.Turn[i-1],course.Turn[i],t);
            const double inside=std::clamp(turn*side*width*3.,-1.,1.);
            const double stone=Mix(course.Stone[i-1],course.Stone[i],t);
            const double apron=Mix(course.Apron[i-1],course.Apron[i],t);
            const double bar=std::clamp(apron*(1.+.38*inside),.19,3.);
            // Shared station noise leaves stretches bare between gravel bars.
            // Each bank has its own sequence, continuous across segment joins.
            const double pocket=field.Noise(station,side*9.,2.35,239);
            const double load=std::clamp(stone+.19*inside+.32*pocket,0.,1.);
            if (random(215)>.022+.75*load*load) continue;
            const double crest=field.Noise(station,side*9.,1.47,240);
            const double scatter=random(217)+random(228)-1.;
            const double offset=std::clamp((.16+.35*crest)*bar+
                (.26+.54*bar)*scatter,-.49*width,.81*bar);
            const double lateral=side*(width+offset);
            const double x=Mix(a.X,b.X,t)-dy*lateral;
            const double y=Mix(a.Y,b.Y,t)+dx*lateral;
            if (x*x+y*y<=36.) continue;
            // Coarser clasts along the fast thread, finer ones on the
            // upper bar. Lean the long axes toward a common local angle.
            const double toe=1.-Ramp(-.21,.64*bar,offset);
            const double energy=.45*toe+.35*grade+.20*stone;
            const double grain=random(218);
            const double size=.047+(.115+.24*energy)*grain*grain;
            const double angle=std::atan2(dy,dx)+.48*crest+(random(221)-.5)*(3.14-1.35*energy);
            visit(Shingle{x,y,size,size*(.47+.47*random(219)),size*(.23+.24*random(220)),angle});
        }
    }
}
}
