#pragma once
#include "ProvincePassage.h"
#include "ProvinceSections.h"

// Worker nomination on the already retained SurveySpur. No generation,
// new spawn, crossing, water surface, change of current reach or save.
namespace Terra::Province::Landing
{
using XY=Verdant::Province::Point;
using Chart=Verdant::Province::Chart;
inline constexpr double BankOffsetM=11.,GradeLimit=.35;
struct Approach
{
    std::uint64_t Layout{},Terrain{};
    int Reach=-1,Hand=0,Intervals=0;
    Fall Drop{};
    Site Entry{},Look{},Wall{};
    double WalkM=0.,MaxGrade=0.,MinBankM=4096.;
    double StageFallM=0.,BedFallM=0.,MinChordM=4096.,SightM=4096.;
    XY Low{Half,Half},High{-Half,-Half};

    // Inclusive square required for this inspection only. Include the
    // full course widths from one station upstream through Tail, the
    // camera rays, wall and lane, with a two-metre neighbour allowance.
    bool Fits(XY centre,double halfM) const
    {
        return Terrain && halfM>0. && Low.X>=centre.X-halfM && Low.Y>=centre.Y-halfM &&
               High.X<=centre.X+halfM && High.Y<=centre.Y+halfM;
    }
    XY At(int i) const
    {
        const double t=double(i)/Intervals;
        return {Entry.X+t*(Look.X-Entry.X),Entry.Y+t*(Look.Y-Entry.Y)};
    }
};

// Hand is +1 left looking downstream, -1 right. The same two centred
// station normals locate both ends without choosing points by camera.
inline std::optional<Approach> Inspect(const Ground& g,const Chart& chart,int reach,
                                       int hand=1,double eyeM=1.58)
{
    if (!g.Valid() || chart.Seed!=g.Seed() || chart.Signature()!=g.ChartSignature() ||
        (hand!=1 && hand!=-1) || !(eyeM>=.5 && eyeM<=2.5)) return {};
    const auto d=g.Drop(reach);
    const auto line=g.Course(reach);
    if (!d || d->Upper<1 || d->Lower!=d->Upper+1 || d->Pool<=d->Lower ||
        d->Tail<=d->Pool || d->Tail+1>=int(line.size())) return {};
    Approach a{};
    a.Layout=g.ChartSignature();a.Terrain=g.Digest();
    a.Reach=reach;a.Hand=hand;a.Drop=*d;
    const auto include=[&](double x,double y,double r){
        a.Low.X=std::min(a.Low.X,x-r-2.);a.High.X=std::max(a.High.X,x+r+2.);
        a.Low.Y=std::min(a.Low.Y,y-r-2.);a.High.Y=std::max(a.High.Y,y+r+2.);
    };
    const auto offset=[&](int i)->std::optional<Site>{
        const double x=line[i+1].X-line[i-1].X,y=line[i+1].Y-line[i-1].Y;
        const double len=std::hypot(x,y);
        if (!(len>.001)) return {};
        return g.Sample(line[i].X-hand*BankOffsetM*y/len,line[i].Y+hand*BankOffsetM*x/len);
    };
    const auto entry=offset(d->Tail),look=offset(d->Pool);
    if (!entry || !look) return {};
    a.Entry=*entry;a.Look=*look;
    a.WalkM=std::hypot(entry->X-look->X,entry->Y-look->Y);
    if (!(a.WalkM>=8. && a.WalkM<=32.)) return {};
    a.Intervals=int(std::ceil(2.*a.WalkM));
    // One-metre discs no more than .5 m apart enclose a .96 m radius
    // along the full chord. Clearance encloses the widest bank of each
    // segment and all reaches. Design clearance never certifies dryness.
    for (int i=0;i<=a.Intervals;++i)
    {
        const auto p=a.At(i);
        const auto floor=g.Footprint(p.X,p.Y,1.);
        const auto site=g.Sample(p.X,p.Y);
        if (!floor || !site || site->Reach!=reach || site->CrossM*hand<=0. ||
            floor->MinCoastM<=0. || floor->MaxGrade>GradeLimit || floor->MinBankM<=1. ||
            floor->ElevationM-floor->DropM<=site->StageM) return {};
        a.MaxGrade=std::max(a.MaxGrade,floor->MaxGrade);
        a.MinBankM=std::min(a.MinBankM,floor->MinBankM);
        include(p.X,p.Y,1.);
    }

    const auto& lip=line[d->Upper];const auto& toe=line[d->Lower];
    const double run=toe.AlongM-lip.AlongM;
    if (!(run>0. && run<=12.)) return {};
    const auto top=g.Sample(lip.X,lip.Y),bottom=g.Sample(toe.X,toe.Y);
    if (!top || !bottom) return {};
    a.StageFallM=lip.StageM-toe.StageM;
    a.BedFallM=top->ElevationM-bottom->ElevationM;
    if (!(a.StageFallM>.35 && a.BedFallM>0.)) return {};
    for (int i=d->Upper-1;i<=d->Tail;++i)
    {
        const auto& p=line[i];
        const auto& q=line[std::min(i+1,d->Tail)];
        const double radius=std::max({p.LeftM,p.RightM,q.LeftM,q.RightM});
        include(p.X,p.Y,radius);include(q.X,q.Y,radius);
        if (i==d->Tail) break;
        if (!(p.StageM>q.StageM)) return {};
        const auto section=Sections::Trace(g,{p.X,p.Y,p.StageM},{q.X,q.Y,q.StageM});
        if (!section || section->MinimumM<=0.) return {};
        a.MinChordM=std::min(a.MinChordM,section->MinimumM);
    }
    // Exact terrain-only line tests to design datums. Core must test
    // the current wet vertices and occluders independently.
    for (int i:{d->Upper,d->Lower,d->Pool})
    {
        const auto& p=line[i];
        const auto ray=Sections::Trace(g,{look->X,look->Y,look->ElevationM+eyeM},{p.X,p.Y,p.StageM});
        if (!ray || ray->MinimumM<=.10) return {};
        a.SightM=std::min(a.SightM,ray->MinimumM);
    }
    // Report a real steep, exposed near-bank face separately from the
    // grade under the player. Integer vertices use Ground's +1 face.
    const int u=int(std::floor(lip.X)),v=int(std::floor(lip.Y));
    const double dx=(toe.X-lip.X)/run,dy=(toe.Y-lip.Y)/run;
    for (int j=v-15;j<=v+15;++j) for (int i=u-15;i<=u+15;++i)
    {
        const double x=i-lip.X,y=j-lip.Y;
        const double side=hand*(y*dx-x*dy),along=x*dx+y*dy;
        if (side<6. || side>10. || along<0. || along>10.) continue;
        const auto p=g.At(i,j);
        if (p && p->Reach==reach && p->BankM>=1. && p->ElevationM-p->StageM>=.4 &&
            p->Bedrock>=.65 && p->Grade>a.Wall.Grade) a.Wall=*p;
    }
    if (a.Wall.Grade<1.) return {};
    include(a.Wall.X,a.Wall.Y,1.);
    return a;
}

// Recompute the nomination from the frozen owner and verify the complete
// lane at a current Surface/Water revision. Reuse the exact registered
// section and all-source water readers from Passage::Check. Separately
// sweep live bodies, clear rights and recheck each actual movement.
struct Checked { Approach Route; Upper::Key Source; double GapM; };
template<class Read,class Bound,class Current>
std::optional<Checked> Check(const Ground& g,const Chart& chart,int reach,int hand,
                             double eyeM,Upper::Key k,XY centre,double halfM,double clearanceM,
                             const Read& read,const Bound& bound,const Current& current)
{
    if (!k.Matches(g) || current(k)!=true || !(clearanceM>=0.)) return {};
    const auto a=Inspect(g,chart,reach,hand,eyeM);
    if (!a || !a->Fits(centre,halfM)) return {};
    double gap=1.e6;
    for (int i=0;i<=a->Intervals;++i)
    {
        const auto p=a->At(i);
        const auto q=Passage::Check(g,k,p.X,p.Y,p.X,p.Y,1.,read,bound,current);
        if (!q || q->MaxGrade>GradeLimit || !q->Dry(k,clearanceM)) return {};
        gap=std::min(gap,q->GapM);
    }
    if (current(k)!=true) return {};
    return Checked{*a,k,gap};
}
}
