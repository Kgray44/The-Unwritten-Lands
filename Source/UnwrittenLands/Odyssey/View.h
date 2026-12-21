#pragma once
#include "Forest.h"

namespace Odyssey
{
struct Summit
{
    int Massif=-1;
    Point Centre{};
    double Z{},ProminenceM{},BenchM{};
};

// Refine a signed massif on the same one metre surface. A second
// approach to the same massif retains its chart locator.
inline Summit Peak(const Ground& g,const Chart& c,int i)
{
    Summit best{};
    if(i<0 || i>=int(c.Peaks.size()) || c.Signature()!=g.ChartSignature()) return best;
    Point focus=c.Peaks[i].Centre;
    for(int step:{16,4,1})
    {
        for(int y=-6;y<=6;++y) for(int x=-6;x<=6;++x)
        {
            Point p{std::round(focus.X)+x*step,std::round(focus.Y)+y*step};
            const auto f=g.Face(p.X,p.Y);
            if(!f) continue;
            const double z=f->Height(p.X,p.Y);
            if(z>best.Z) best={i,p,z,0.};
        }
        focus=best.Centre;
    }
    // Conservative local relief, relative to the highest of eight shoulders.
    double high=-1.e6;
    for(int y=-1;y<=1;++y) for(int x=-1;x<=1;++x)
    {
        if(!x && !y) continue;
        const Point p{focus.X+32*x,focus.Y+32*y};
        const auto f=g.Face(p.X,p.Y);
        if(!f) return {};
        high=std::max(high,f->Height(p.X,p.Y));
    }
    best.ProminenceM=best.Z-high;
    best.BenchM=c.Peaks[i].PlateauM;
    return best;
}

struct RayBudget
{
    const std::atomic_bool& Cancel;
    int Used{},Cap=180000;
    bool More() const{return !Cancel.load() && Used<Cap;}
};
// Full terrain ray in <=24 m sections to avoid missing a spur or
// treating the world edge as sky. Return first hit distance in metres.
inline std::optional<double> Scan(const Ground& g,Point a,double z,Point b,double end,RayBudget& cost)
{
    const double d=Path::Range(a,b);
    if(!(d>0. && d<=2900.)) return {};
    const int n=int(std::ceil(d/24.));
    const auto at=[&](int i){
        const double t=double(i)/n;
        const Point p=Mix(a,b,t);
        return Land::Sections::Level{p.X,p.Y,z+(end-z)*t};};
    for(int i=0;i<n;++i)
    {
        if(!cost.More()) return {};
        ++cost.Used;
        const auto section=Land::Sections::Trace(g,at(i),at(i+1));
        if(!section) return {};
        if(section->FirstDryM) return i*d/n+*section->FirstDryM;
        if(section->MinimumM<=0.) return i*d/n;
    }
    return d;
}

// A broad summit can hide its own central survey pin. Retain the
// physical top tenth of this massif, including its near-facing rim.
// Choose the highest angular silhouette in a bounded cross section
// before tracing it against intervening terrain. No raised target.
inline std::optional<bool> Rim(const Ground& g,Point p,double eye,const Summit& peak,
                               double lateral,RayBudget& cost)
{
    const double distance=Path::Range(p,peak.Centre);
    if(!(distance>peak.BenchM*2.5 && peak.BenchM>0.)) return {};
    const double x=(peak.Centre.X-p.X)/distance,y=(peak.Centre.Y-p.Y)/distance;
    Point chosen{};
    double highest=-1.e6,z=0.;
    for(int i=0;i<=48;++i)
    {
        if(!cost.More()) return {};
        const double along=peak.BenchM*i/24.;
        const Point q{peak.Centre.X-x*along-y*lateral,peak.Centre.Y-y*along+x*lateral};
        const auto f=g.Face(q.X,q.Y);
        if(!f) return {};
        const double h=f->Height(q.X,q.Y);
        if(h<.9*peak.Z) continue;
        const double tangent=(h-eye)/Path::Range(p,q);
        if(tangent>highest){highest=tangent;chosen=q;z=h;}
    }
    if(highest< -1.e5) return false;
    // 10 cm sampling tolerance on the selected surface, not an
    // arbitrary lift of the centre point above the plateau.
    const auto hit=Scan(g,p,eye,chosen,z+.1,cost);
    if(!hit) return {};
    return *hit>=Path::Range(p,chosen)-1.e-6;
}

struct Frame
{
    Point Stand{};
    double TravelM{},HeadingRad{},Open=-1.,DepthSpreadM=-1.,Sky=-1.,Crowns=-1.,HorizonRange=-1.;
    double ImpactM=-1.,Fall=-1.,Water=-1.,PeakFraction=-1.,BearingRad{},ElevationRad{};
    int Directions{},Stems=-1;
};

// Terrain-only proxies. No synthetic third-person transform, no
// assumptions about audibility or final rendered pixels. Caller can
// provide a separate measured eye and horizontal FOV per camera.
struct Eye {Point XY;double Z,HeadingRad,FovRad;};
inline Frame Measure(const Ground& g,const Forest& forest,const Land::Landing::Approach& a,
                     const Summit& peak,Frame s,Eye eye,RayBudget& cost)
{
    if(!(eye.FovRad>0. && eye.FovRad<3.14) || !cost.More()) return s;
    const auto p=eye.XY;
    std::array<double,13> depths{};
    int valid=0,sky=0,open=0;
    double low=10.,high=-10.;
    for(int i=-6;i<=6;++i)
    {
        const double angle=eye.HeadingRad+eye.FovRad*i/12.;
        const Point q{p.X+80.*std::cos(angle),p.Y+80.*std::sin(angle)};
        const auto hit=Scan(g,p,eye.Z,q,eye.Z,cost);
        if(!hit) continue;
        const auto up=Scan(g,p,eye.Z,q,eye.Z+46.188,cost);
        if(!up) continue;
        depths[valid++]=*hit;
        open+=*hit>=Path::Range(p,q)-1.e-6;
        sky+=*up>=Path::Range(p,q)-1.e-6;
        double horizon=-10.;
        for(int j=1;j<=10;++j)
        {
            const Point u=Mix(p,q,j/10.);
            const auto f=g.Face(u.X,u.Y);
            if(f) horizon=std::max(horizon,std::atan2(f->Height(u.X,u.Y)-eye.Z,j*8.));
        }
        low=std::min(low,horizon);high=std::max(high,horizon);
    }
    if(valid==13)
    {
        std::sort(depths.begin(),depths.end());
        s.Open=open/13.;s.Sky=sky/13.;s.DepthSpreadM=depths[11]-depths[1];s.HorizonRange=high-low;
    }
    if(forest.Known(p,20.))
    {
        int covered=0;
        s.Stems=0;
        std::array<bool,25> mask{};
        forest.Each(p,20.,[&](const Stem& t){
            if(Path::Range(t.Position,p)<=12.) ++s.Stems;
            for(int i=0;i<25;++i)
            {
                const Point u{p.X+(i%5-2)*1.5,p.Y+(i/5-2)*1.5};
                if(t.Z+t.Height>eye.Z && Path::Range(t.Position,u)<t.Crown) mask[i]=true;
            }
            return true;});
        for(bool occupied:mask) covered+=occupied;
        s.Crowns=covered/25.;
    }
    for(int i=0;i<8;++i)
    {
        const double angle=i*.7853981633974483;
        Point q{p.X+2.*std::cos(angle),p.Y+2.*std::sin(angle)};
        if(forest.Clear(p,q) && Path::Chord(g,p,q,[](Point,Point,const Land::Support&){return true;})) ++s.Directions;
    }
    const auto visible=[&](Point q,double z)->int{
        const auto hit=Scan(g,p,eye.Z,q,z,cost);
        if(!hit) return -1;
        return *hit>=Path::Range(p,q)-1.e-6?1:0;};
    const auto line=g.Course(a.Reach);
    const auto& impact=line[a.Drop.Pool];
    s.ImpactM=Path::Range(p,{impact.X,impact.Y});
    int seen=0;
    for(int i:{a.Drop.Upper,a.Drop.Lower,a.Drop.Pool})
    {
        if(s.ImpactM>180.) {seen=-1;break;}
        const auto& t=line[i];
        const int v=visible({t.X,t.Y},t.StageM);
        if(v<0) {seen=-1;break;}
        seen+=v;
    }
    if(seen>=0) s.Fall=seen/3.;
    if(const auto site=g.Sample(p.X,p.Y))
    {
        auto course=g.Course(site->Reach);
        const auto at=std::lower_bound(course.begin(),course.end(),site->AlongM,
            [](const Land::Station& t,double d){return t.AlongM<d;});
        if(at!=course.end()) s.Water=visible({at->X,at->Y},at->StageM);
    }
    if(peak.Massif>=0)
    {
        s.BearingRad=std::atan2(peak.Centre.Y-p.Y,peak.Centre.X-p.X);
        s.ElevationRad=std::atan2(peak.Z-eye.Z,Path::Range(p,peak.Centre));
        int count=0;
        for(int j=-2;j<=2;++j)
        {
            const auto v=Rim(g,p,eye.Z,peak,j*peak.BenchM*.3,cost);
            if(!v) {count=-1;break;}
            count+=int(*v);
        }
        if(count>=0) s.PeakFraction=count/5.;
    }
    return s;
}

struct Recognition
{
    Summit Target{},Similar{};
    int Samples{},Seen{},Interruptions{};
    double SpanM{},TurnRadians{};
};
// Prefer a repeated, separated bearing to raw height. Keep each massif
// once even if many path nodes see it. This never changes a player start.
inline Recognition Recognize(const Ground& g,const Chart& c,const Route& route,RayBudget& cost)
{
    Recognition best{};
    if(!route.Ready() || route.Id.Source.Terrain!=g.Digest()) return best;
    double rank=-1.;
    for(int i=0;i<int(c.Peaks.size());++i)
    {
        const auto peak=Peak(g,c,i);
        if(peak.Massif<0 || peak.ProminenceM<=0.) continue;
        Recognition candidate{};candidate.Target=peak;
        double first=-1.,bearing=0.,travel=0.,next=0.;
        int dark=0;
        for(size_t j=1;j<route.Feet.size();++j)
        {
            if(!cost.More()) return {};
            const auto p=route.Feet[j];
            travel+=Path::Range(p,route.Feet[j-1]);
            if(travel<next) continue;
            next=travel+20.;
            const auto f=g.Face(p.X,p.Y);
            if(!f) continue;
            const auto hit=Rim(g,p,f->Height(p.X,p.Y)+1.61,peak,0.,cost);
            if(!hit) continue;
            ++candidate.Samples;
            if(!*hit){++dark;continue;}
            const double angle=std::atan2(peak.Centre.Y-p.Y,peak.Centre.X-p.X);
            if(first<0.) {first=travel;bearing=angle;}
            else if(dark>=2) ++candidate.Interruptions;
            dark=0;
            ++candidate.Seen;
            candidate.SpanM=travel-first;
            candidate.TurnRadians=std::max(candidate.TurnRadians,std::abs(std::remainder(angle-bearing,6.28318530718)));
        }
        const double score=10000.*(candidate.SpanM>=150. && candidate.Interruptions>0) +
            candidate.SpanM+100.*candidate.TurnRadians+candidate.Seen;
        if(score>rank){rank=score;candidate.Similar=best.Target;best=candidate;}
        else if(best.Similar.Massif<0 || std::abs(peak.Z-best.Target.Z)<std::abs(best.Similar.Z-best.Target.Z))
            best.Similar=peak;
    }
    return best;
}

inline double Sustained(const std::vector<Frame>& frames,size_t i)
{
    if(i<3 || i+2>=frames.size()) return -1.;
    const auto median=[](double a,double b,double c){return std::max(std::min(a,b),std::min(std::max(a,b),c));};
    for(size_t j=i-3;j<=i+2;++j)
        if(!(frames[j].Open>=0. && frames[j].Open<=1.) ||
           (j>i-3 && (frames[j].TravelM-frames[j-1].TravelM>10.01 || frames[j].TravelM<=frames[j-1].TravelM))) return -1.;
    if(frames[i+2].TravelM-frames[i].TravelM<3.9) return -1.;
    const double before=median(frames[i-3].Open,frames[i-2].Open,frames[i-1].Open);
    const double after=median(frames[i].Open,frames[i+1].Open,frames[i+2].Open);
    return std::max(0.,after-before);
}
}
