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
    if (course.Count<2) return;
    const double end=course.Path[course.Count-1].Along;
    // Approximate spacing with a rolling set. No all-pairs search or
    // persistent per-stone state. The bed samples each final XY separately.
    struct Footprint { double X,Y,Radius; };
    std::array<Footprint,96> recent;
    int placed=0;
    struct Cobble { double X,Y; };
    std::array<Cobble,12> cobbles;
    int coarse=0;
    for (int source=1;source<course.Count;++source)
    for (int side : {-1,1})
    for (int j=0;j<12;++j)
    {
        auto random=[&](U32 layer){return Unit(field.Seed,source,side*(j+1),layer);};
        // Redistribute the fixed stone budget along each bank. Compressed
        // reaches form bars. Re-sample the destination across segment joins.
        const double start=Mix(course.Path[source-1].Along,course.Path[source].Along,random(216));
        const double drift=3.22*field.Noise(start,side*11.,3.45,241)
                          +.66*field.Noise(start,side*9.,1.32,242);
        // |drift| < 4 m. Fade at both ends so stations cannot pile up
        // on the spring or exit past the mouth.
        const double station=start+drift*std::min(1.,std::min(start,end-start)/4.);
        int i=source;
        while (i>1 && station<course.Path[i-1].Along) --i;
        while (i+1<course.Count && station>course.Path[i].Along) ++i;
        const auto& a=course.Path[i-1];
        const auto& b=course.Path[i];
        const double span=b.Along-a.Along;
        const double dx=(b.X-a.X)/span,dy=(b.Y-a.Y)/span;
        const double grade=Ramp(.012,.125,(a.Z-b.Z)/span);
        const double t=(station-a.Along)/span;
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
        const double offset=std::clamp((.16+.47*crest)*bar+
            (.25+.43*bar)*scatter,-.49*width,.81*bar);
        // Coarser clasts along the fast thread, finer ones on the
        // upper bar. Lean the long axes toward a common local angle.
        const double toe=1.-Ramp(-.21,.64*bar,offset);
        const double energy=.45*toe+.35*grade+.20*stone;
        const double grain=random(218);
        const double size=.047+(.115+.24*energy)*grain*grain;
        const double angle=std::atan2(dy,dx)+.48*crest+(random(221)-.5)*(3.14-1.35*energy);
        const double minor=size*(.47+.47*random(219));
        const double radius=.38*minor;
        // Fine gravel can collect in the lee of a nearby cobble. Only
        // move across this section, never off the sampled bank profile.
        double pocketOffset=offset;
        if (size<.124)
        {
            const double px=Mix(a.X,b.X,t),py=Mix(a.Y,b.Y,t);
            double closest=.46;
            for (int k=0;k<std::min(coarse,int(cobbles.size()));++k)
            {
                const double u=px-cobbles[k].X,v=py-cobbles[k].Y;
                const double downstream=u*dx+v*dy;
                const double across=side*(u*dy-v*dx)-width;
                if (downstream<.11 || downstream>=closest || std::abs(across-offset)>.55) continue;
                closest=downstream;
                pocketOffset=std::clamp(across+.32*(random(244)-.5),-.49*width,.81*bar);
            }
        }
        const double shift=(random(243)>.5 ? 1. : -1.)*(.09+minor);
        for (double move : {0.,shift,-shift})
        {
            const double settled=pocketOffset+move;
            if (settled<-.49*width || settled>.81*bar) continue;
            const double lateral=side*(width+settled);
            const double x=Mix(a.X,b.X,t)-dy*lateral;
            const double y=Mix(a.Y,b.Y,t)+dx*lateral;
            if (x*x+y*y<=36.) continue;
            bool crowded=false;
            for (int k=0;k<std::min(placed,int(recent.size()));++k)
            {
                const auto& p=recent[k];
                const double u=x-p.X,v=y-p.Y,gap=radius+p.Radius;
                if (u*u+v*v<gap*gap) { crowded=true; break; }
            }
            if (crowded) continue;
            recent[placed++ % recent.size()]={x,y,radius};
            if (size>.19) cobbles[coarse++ % cobbles.size()]={x,y};
            visit(Shingle{x,y,size,minor,size*(.23+.24*random(220)),angle});
            break;
        }
    }
}
}
