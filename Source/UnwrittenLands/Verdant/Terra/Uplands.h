#pragma once
#include "Valley.h"

namespace Terra::Valley::Uplands
{
// A different producer on the existing portable 4 m grid. The digest is
// compatible with FValleyGrid. It never substitutes for a saved producer.
constexpr Coast::U32 Producer=0x54530104u;

// Continuous landform controls, in island metres except dimensionless
// ratios. They describe one island, independent of tile order and observers.
struct Plan
{
    double Mouth,Opening,Arm,AxisShift,Bend,ChannelGrade;
    double Trough,Ice,Headwall,Strike,CutSide,CutDepth;
    double Landing,Swell,Shoulder,Reach;
};
inline Plan Describe(Coast::U32 seed)
{
    const auto draw=[&](unsigned layer){return Coast::Unit(seed,0,0,8500+layer);};
    return {92.+55.*draw(0),86.+139.*draw(1),138.+141.*draw(2),30.*draw(3)-15.,
        28.*draw(4)-14.,.065+.043*draw(5),13.+34.*draw(6),draw(7),123.+90.*draw(8),
        1.18*draw(9)-.59,draw(10)<.5?-1.:1.,57.+117.*draw(11),
        7.8+5.8*draw(12),4.4*draw(13)-2.2,26.+30.*draw(14),draw(15)};
}

namespace Shape
{
// The upper trough inclines with the fold. Keep the shared spring at
// (-80,-48) and stop moving the axis before the eastern tidal cut.
inline double Axis(const Plan& p,double x)
{
    const double t=std::clamp((x+80.)/(p.Mouth+40.),0.,1.);
    return -48.+p.AxisShift*Coast::Ramp(0.,1.,t)+p.Bend*(1.-.033*std::abs(p.AxisShift))*4.*t*(1.-t)-
        p.Strike*std::max(0.,-80.-x);
}

// Differing erosion of the two arms makes a sheltered reach or a broad
// embayment. One transverse drowned valley breaks the opposite skyline.
inline double Coastline(const Plan& p,double x,double y,double side,double a,double b)
{
    using Coast::Ramp;
    const double u=x+52.+p.Strike*.42*y,v=y-p.Strike*.34*x;
    const double radius=std::hypot(u*(.92+.14*p.Reach),v*(1.11-.18*p.Reach));
    const double cross=u+86.-.48*p.Strike*v+32.*a;
    const double inlet=p.CutDepth*Ramp(125.,300.,p.CutSide*v)*(1.-Ramp(4.,96.,std::abs(cross)));
    const double rim=Coast::LandformV3::SmoothMin(411.+31.*a+12.*b-radius-inlet,
        464.-std::hypot(x,y),32.);
    const double arm=p.Arm*(side>0.?1.12-.4*p.Reach:.72+.4*p.Reach);
    const double bay=p.Mouth-x+Ramp(17.,p.Opening,std::abs(side))*(arm+39.*a+12.*b);
    return Coast::LandformV3::SmoothMin(bay,rim,35.);
}

// Each transect blends a fluvial V with a wide ice-scoured bed. A
// hanging tributary cuts obliquely through one flank and leaves a lip.
inline double Interior(const Plan& p,const Coast::Field& f,double x,double y,double side,double a,double b)
{
    using Coast::Ramp;
    using Coast::Mix;
    const double d=std::abs(side);
    const double head=Ramp(p.Headwall,p.Headwall+141.,-x);
    const double axis=p.ChannelGrade*(p.Mouth-x)+head*(28.+10.*a);
    const double floor=axis+Mix(.20,.113,p.Ice)*(std::hypot(d,3.+15.*p.Ice)-3.-15.*p.Ice);
    const double spur=x+25.*a+6.*b;
    const double across=y+p.Strike*spur+41.*f.Noise(x,y,163.,8530);
    const double ridge=1.-std::abs(f.Noise(spur,across,136.,8531));
    const double saddle=f.Noise(spur,across,201.,8532);
    const double crest=f.Relief*(.43+.52*ridge*ridge+.21*saddle+.18*a)+3.7*b;
    const double toe=p.Trough*(side>0.?1.07-.27*p.Reach:.74+.27*p.Reach);
    const double flank=Ramp(toe,toe+133.-51.*p.Ice+26.*a,d);
    const double glen=std::abs(x+97.-.48*side*p.CutSide+21.*a+36.*p.Strike);
    const double trough=(1.-Ramp(4.,43.+27.*p.Ice,glen))*Ramp(0.,55.,p.CutSide*side);
    const double shelf=Ramp(12.,44.,d)*(1.-Ramp(95.,239.,d));
    const double high=crest+11.*shelf-std::max(0.,crest-axis-8.)*.69*trough;
    return Mix(floor,high,flank)+Ramp(9.,38.,d)*(1.48*b+1.1*a);
}

inline void Sample(Erosion::Cell& c,const Plan& p,const Coast::Field& f,int x,int y)
{
    using Coast::Ramp;
    using Coast::Mix;
    const double side=y-Axis(p,x),d=std::abs(side);
    const double a=f.Noise(x,y,98.,8533),b=f.Noise(x,y,36.,8534);
    const double sea=Coastline(p,x,y,side,a,b);
    const auto exposure=Coast::LandformV3::ExposureAt(f,x,y);
    const double outer=Ramp(12.,61.,d);
    // Keep the bed independent of dry headlands. Elsewhere use the same
    // exposed rock, shelf and strand fields that drive the native coast.
    const double grade=Mix(p.ChannelGrade,Mix(.155,.055,exposure.Reach),outer);
    const double toe=3.+14.*exposure.Shelf;
    const double scarp=(14.+4.*a+2.*b)*exposure.Cliff*Ramp(toe,toe+17.,sea);
    const double strand=grade*sea+outer*scarp;
    const double ramp=Ramp(3.,132.-45.*exposure.Cliff,sea);
    const double valley=Interior(p,f,x,y,side,a,b);
    const double land=Mix(strand,valley,ramp);

    // An asymmetric moraine across the approach replaces the straight
    // constant-grade Cove apron. Lateral fall and crest vary by island.
    const double fan=f.Noise(x+.32*y,y*.36,49.,8535);
    const double width=p.Shoulder+17.+10.*a+5.*b+8.*fan;
    const double edge=std::abs(y-.044*x*p.Strike);
    const double terrace=1.-Ramp(7.,std::max(34.,width),edge);
    const double approach=terrace*Ramp(-72.,-15.,x)*Ramp(9.,29.,d)*(1.-Ramp(61.,156.,x));
    const double t=std::clamp(x/p.Mouth,-.25,1.);
    const double lobe=4.*t*(1.-t);
    const double rise=x+.38*y+3.1*a;
    const double crest=2.65*Ramp(.08,1.16,p.Swell)*Ramp(-8.,29.,rise)*(1.-Ramp(29.,87.,rise));
    const double bench=(1.-x/p.Mouth)*(p.Landing+.085*y*p.Strike)+lobe*(p.Swell+.57*b)+crest;
    const double wall=4.*approach*(1.-approach);
    const double rill=1.-Ramp(.02,.31,std::abs(fan));
    const double apron=(2.8*fan-3.2*rill+1.45*b)*wall*Ramp(4.,24.,sea)*Ramp(10.,33.,d);
    const double z=Mix(land,bench,approach)+apron;
    c.Base={z,true,true,std::max(0.,sea),d,{}};
    c.Shape=Region(f,x,y,c.Base);
    c.Pass=(1.-approach)*Ramp(8.,31.,d)*Ramp(1.,17.,sea);
    const double shaped=z+.74*c.Pass*c.Shape.OffsetM;
    const double shelf=Mix(shaped,-24.,Ramp(1.,96.,-sea));
    const double limit=std::max(std::abs(x),std::abs(y));
    c.Z=Mix(std::max(-24.,shelf),-24.,Ramp(458.,498.,limit));
}
}

// Both transport phases refresh the local drainage after the last slide.
// The final conditioned graph, trace and site fields use the same actual
// centimetres. A failed trace is unavailable, never a reseed or old Cove.
inline World DrainBasin(const Coast::Field& field,Coast::U32 producer,Erosion::Grid& grid)
{
    World w;
    w.Field=field;
    w.Producer=producer;
    for (int phase=0;phase<2;++phase)
    {
        Erosion::Drain<Width>(grid);
        for (int i=0;i<2;++i) Erosion::Move<Width,Step>(grid,Profile{},false,w.Cost);
        for (int i=0;i<2;++i) Erosion::Move<Width,Step>(grid,Profile{},true,w.Cost);
    }
    for (const auto& c:grid) w.Cost.BalanceErrorM3+=(c.Mobile-c.Scour)*Step*Step;
    w.Nodes.resize(Count);
    w.Cost.ScratchBytes=Count*(sizeof(Erosion::Cell)+sizeof(int)*3+1);
    w.Cost.TileBytes=w.Nodes.capacity()*sizeof(Node);
    if (!Detail::Connect(w,grid)) return {};
    const auto cm=[&](int k){return w.HeightCm(k);};
    w.Course=Coast::TraceCreek(field,DrainageVersion,true,cm);
    if (w.Course.Count<2) return {};
    Detail::Fields(w,grid);
    auto digest=Coast::Scramble(field.Seed^Recipe);
    for (const auto& n:w.Nodes) digest=Coast::Scramble(digest^Coast::U32(n.Cm));
    w.Digest=digest;
    return w;
}

inline World Generate(const Coast::Field& field)
{
    if (field.Radius!=Half || field.Relief!=84.) return {};
    const auto plan=Describe(field.Seed);
    Erosion::Grid grid(Count);
    for (int k=0;k<Count;++k) Shape::Sample(grid[k],plan,field,X(k),Y(k));
    return DrainBasin(field,Producer,grid);
}
}
