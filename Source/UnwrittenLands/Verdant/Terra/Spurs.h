#pragma once
#include "Crags.h"

namespace Terra::Valley::Spurs
{
// Long valley walls, broken by hanging tributaries and sloping ribs.
// Initial rock structure and ice troughs precede the additional parcel
// transport. Do not treat glacial relief as loose contemporary sediment.
inline constexpr Coast::U32 Producer=0x54530109u;

namespace Rockfall=Crags::Rockfall;
namespace Ice
{
inline void Mask(const Rockfall::Land& land,Erosion::Grid& g)
{
    // Feather in graph distance, even at an irregular drainage divide.
    for (int k=0;k<Count;++k) g[k].Clearance=land[k].Locked?0:6;
    for (int sign:{1,-1})
    for (int i=Width+1;i<Count-Width-1;++i)
    {
        const int k=sign>0?i:Count-i-1;
        if (land[k].Locked) continue;
        for (int edge:{1,Width-1,Width,Width+1})
            g[k].Clearance=std::min(g[k].Clearance,g[k-sign*edge].Clearance+1);
    }
}

inline double Structure(const Coast::Field& f,const Drumlins::Layout& p,
                        const Node& a,const Rockfall::Slope& slope,int k)
{
    using Coast::Ramp;
    const double x=X(k),y=Y(k),z=.01*a.Cm;
    const double warp=f.Noise(x,y,68.,17411);
    const double twist=f.Noise(x,y,113.,17412);
    const double along=x+p.Strike*y;
    const double across=y-p.Strike*x;
    // Interlocking long, polished backs in the ice direction. Each
    // joint cuts the lee end of a run, exposing a steeper short face.
    const double axis=across+10.*warp+13.*twist;
    const double till=f.Noise(along*.27,axis,25.,17413);
    const double shoulder=f.Noise(along*.44,axis+21.,34.,17414);
    const double lip=Ramp(-.29,.32,till+.34*shoulder);
    const double run=along+18.*twist+8.*warp;
    const double split=f.Noise(run,axis*.29,33.,17415);
    const double lee=Ramp(-.31,.09,split);
    const double ribs=(.56+.44*lee)*(lip-.47);
    // Truncate the broad wall in a separate direction. The glens
    // follow inherited joints and broaden on convergent lower slopes.
    const double joint=x+.32*y-.17*z+9.*twist;
    const double weakness=f.Noise(joint,along*.31-1.25*across,48.,17416);
    const double glen=1.-Ramp(.045,.51,std::abs(weakness-.12));
    const double stream=Ramp(5.,10.,std::log2(double(a.AreaM2)));
    const double hanging=glen*(.58+.42*stream)*(.59+.41*Ramp(.18,.54,slope.Grade));
    const double relief=Ramp(5.,22.,z)*(.31+.69*Ramp(.12,.62,slope.Grade));
    const double crust=.69+.56*a.Hardness;
    const double edge=across+.17*along+5.*warp;
    const double shoulderCut=1.-Ramp(.04,.55,std::abs(f.Noise(along*.27,edge,18.,17417)+.16));
    const double comb=15.*ribs*crust-8.6*hanging+3.2*shoulder+
        4.45*(.45-shoulderCut)*(.38+.62*lee);
    return relief*comb;
}

template<class Relief>
inline bool Shape(World& w,Rockfall::Land& land,const Relief& relief)
{
    Erosion::Grid grid(Count);
    // Preserve a real descending mesh path from each protected sample
    // all the way to sea. An uplift downstream of a flat divide could
    // otherwise backfill the protected cells during conditioning.
    for (int k=0;k<Count;++k)
    {
        if (!land[k].Locked) continue;
        int q=land[k].Next;
        while (q>=0 && !land[q].Locked)
        {
            land[q].Locked=true;
            q=land[q].Next;
        }
    }
    Mask(land,grid);
    const auto plan=Drumlins::Describe(w.Field.Seed);
    for (int k=0;k<Count;++k)
    {
        const auto& a=w.Nodes[k];
        auto& c=grid[k];
        c.Shape={0.,a.Hardness,a.Geology};
        c.Mobile=a.SedimentM;
        c.Talus=a.TalusM;
        c.Scour=a.ScourM;
        c.Z=.01*a.Cm;
        if (land[k].Locked) continue;
        c.Pass=Coast::Ramp(0.,5.,c.Clearance);
        c.Delta=c.Pass*relief(w.Field,plan,a,land[k],k);
    }
    // Smooth the displacement, not the underlying floor. This keeps
    // the long breaks connected without flattening the original crests.
    for (int k=0;k<Count;++k)
    {
        auto& c=grid[k];
        if (land[k].Locked) continue;
        const double change=.56*c.Delta+.11*(grid[k-1].Delta+grid[k+1].Delta+
            grid[k-Width].Delta+grid[k+Width].Delta);
        // Limit the relief of any single spur without creating a flat cap.
        c.Z=std::max(2.,c.Z+change/std::hypot(1.,change/16.));
    }
    std::vector<Node> old(Count);
    old.swap(w.Nodes);
    if (!Detail::Connect(w,grid)) return false;
    for (int k=0;k<Count;++k)
    {
        auto& a=w.Nodes[k];
        if (land[k].Locked && a.Cm!=old[k].Cm) return false;
        if (a.Cm!=old[k].Cm)
            grid[k].Shape=Region(w.Field,X(k),Y(k),{.01*a.Cm,true,true,old[k].CoastM,old[k].ChannelM,{}});
    }
    for (int i=0;i<w.Course.Count;++i)
    {
        const auto k=w.Course.Points[i].Index;
        if (old[k].AreaM2!=w.Nodes[k].AreaM2) return false;
    }
    Detail::FieldsForRoute(w,grid,[&](int k){return old[k].ChannelM;});
    for (int k=0;k<Count;++k)
    {
        if (grid[k].Clearance || w.Nodes[k].AreaM2!=old[k].AreaM2 || w.Nodes[k].Receiver!=old[k].Receiver) continue;
        if (old[k].Cm<=0 || (!grid[k+1].Clearance && !grid[k-1].Clearance &&
            !grid[k+Width].Clearance && !grid[k-Width].Clearance)) w.Nodes[k]=old[k];
    }
    return true;
}

inline bool Carve(World& w,Rockfall::Land& land)
{
    return Shape(w,land,Structure);
}
}

inline World Generate(const Coast::Field& field)
{
    auto w=Drumlins::Generate(field);
    if (!w.Valid() || w.Producer!=Drumlins::Producer) return {};
    Rockfall::Land land(Count);
    Rockfall::Reserve(w,land);
    if (!Ice::Carve(w,land)) return {};
    land.assign(Count,{});
    Rockfall::Reserve(w,land);
    Rockfall::Draws(w,land);
    Rockfall::Weather(w,land);
    // Avoid new thick debris on unsupported flanks. Reserve clearance
    // against each downhill neighbour after its largest permitted cut.
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (!s.Space) continue;
        int capacity=s.Space;
        for (int d:Rockfall::Edges)
        {
            const int rise=w.Nodes[k].Cm-w.Nodes[k+d].Cm+land[k+d].Loss;
            const int limit=(std::abs(d)==Width || std::abs(d)==1)?248:350;
            capacity=std::min(capacity,limit-rise);
        }
        s.Space=std::max(0,capacity);
    }
    Rockfall::Carry(w,land);
    if (!Rockfall::Rebuild(w,land)) return {};
    w.Producer=Producer;
    return w;
}
}
