#pragma once
#include "../Verdant/Terra/ProvinceCorridor.h"

// A nomination for a fresh ordinary world. No player movement, save,
// population or authority writes. All positions in Province metres.
namespace Odyssey
{
namespace Land=Terra::Province;
namespace Path=Land::Corridor;
using Point=Path::XY;
using Chart=Land::Landing::Chart;
using Grid=Land::Survey::Grid;
using Ground=Land::Ground;
using U64=std::uint64_t;

struct Snapshot
{
    Land::Upper::Key Source{};
    U64 World{},Profile{},Forest{},Occupancy{},Edits{},Generation{};
    bool operator==(const Snapshot&) const=default;
    bool Valid(const Ground& g,const Chart& c) const
    {
        return Source.Matches(g) && c.Signature()==Source.Layout && c.Seed==g.Seed() &&
            World && Profile && Forest && Occupancy && Edits && Generation;
    }
};

inline Point Mix(Point a,Point b,double t){return {a.X+t*(b.X-a.X),a.Y+t*(b.Y-a.Y)};}
inline double Gap(Point a,Point b,Point p)
{
    const double x=b.X-a.X,y=b.Y-a.Y,d=x*x+y*y;
    return Path::Range(p,Mix(a,b,d>0.?std::clamp(((p.X-a.X)*x+(p.Y-a.Y)*y)/d,0.,1.):0.));
}
enum class Problem {None,Stale,NoLanding,Outside,Sea,Bank,Slope,Flood,Obstruction,Coarse,Search,Limit,Live};
struct Failure
{
    Problem Why{};
    Point Where{};
    double AtM{};
};
inline Problem Floor(const Ground& g,Point p,double radius)
{
    const auto s=g.Footprint(p.X,p.Y,radius);
    if (!s) return Problem::Outside;
    if (s->MinCoastM<1.) return Problem::Sea;
    if (s->MinBankM<1.42) return Problem::Bank;
    if (s->MaxGrade>.65) return Problem::Slope;
    if (s->ElevationM-s->DropM<.15) return Problem::Flood;
    return Problem::None;
}
inline bool Dense(const Grid& grid,Point p,double pad)
{
    const auto cell=[](double a){return int(std::floor((a+Land::Half)/Grid::B));};
    for(int y=cell(p.Y-pad);y<=cell(p.Y+pad);++y)
        for(int x=cell(p.X-pad);x<=cell(p.X+pad);++x)
            if(!grid.Dense(x,y)) return false;
    return true;
}

// Reproduce the first obstruction on the straight line that the
// stock survey refines. This diagnostic does not choose the final path.
template<class Clear>
Failure Straight(const Ground& g,const Grid& grid,Point a,Point b,const Clear& clear,const std::atomic_bool& cancel)
{
    const double length=Path::Range(a,b);
    const int n=std::max(1,int(std::ceil(length*4.)));
    Point prev=a;
    for(int i=1;i<=n;++i)
    {
        if(cancel) return {Problem::Stale,prev,length*(i-1)/n};
        const Point q=Mix(a,b,double(i)/n),mid=Mix(prev,q,.5);
        const double radius=.44+.5*Path::Range(prev,q);
        Problem why=Floor(g,mid,radius);
        if(why==Problem::None && !Dense(grid,mid,radius)) why=Problem::Coarse;
        if(why==Problem::None && (clear(prev,q)!=true || clear(q,prev)!=true)) why=Problem::Obstruction;
        if(why!=Problem::None) return {why,mid,length*(i-.5)/n};
        prev=q;
    }
    return {};
}
struct Route
{
    Snapshot Id{};
    Failure Direct{},FirstMissing{},Rejected{};
    Path::Effort Work{};
    std::vector<Point> Feet;
    int OldFine{},NewFine{},Bank=-1,Entry=-1;
    double LengthM{},NearWaterM{},PeakGrade{};
    bool Ready() const {return Rejected.Why==Problem::None && Feet.size()>1;}
};

// One ordered search per leg using Terra's existing two metre search
// and exact contact refinement. Never use an outstanding one-way edge.
template<class Clear>
bool Join(const Ground& g,Point to,const std::atomic_bool& cancel,const Clear& clear,
          Path::Effort& total,std::vector<Point>& feet,int limit=65000)
{
    if(feet.empty() || feet.size()>4096) return false;
    const auto free=[&](Point a,Point b){return clear(a,b)==true && clear(b,a)==true;};
    const auto close=[&](Point p){
        return Path::Range(p,to)<=2.9 && free(p,to) &&
            Path::Chord(g,p,to,[](Point,Point,const Land::Support&){return true;});};
    Path::Effort leg{};
    const bool ok=Path::Search::Leg(g,feet.back(),to,close,limit,cancel,leg,feet,free);
    total.Popped+=leg.Popped;
    total.Excluded+=leg.Excluded;
    total.Why=leg.Why;
    if(!ok || feet.size()>=4096) return false;
    if(feet.back()!=to) feet.push_back(to);
    return true;
}

// Staged on a private grid copy. Call after Select, before any Build.
// Check the frozen generation again on publication. The output is a
// request to Core for coverage, not a corridor of forced movement.
template<class Clear,class Current>
Route Prepare(const Ground& g,const Chart& c,const Grid& base,Grid& proposal,Snapshot id,
              const std::atomic_bool& cancel,const Clear& clear,const Current& current)
{
    Route r{};
    r.Id=id;r.OldFine=base.Fine;
    const auto alive=[&]{return !cancel.load() && current(id)==true;};
    const auto fail=[&](Problem why,Point p){
        r.Rejected={alive()?why:Problem::Stale,p,r.LengthM};
        r.Feet.clear();return std::move(r);};
    if(!id.Valid(g,c) || !alive() || &base==&proposal) return fail(Problem::Stale,c.Start);
    if(!base.Fall) return fail(Problem::NoLanding,c.Start);
    const auto& a=*base.Fall;
    const auto check=Land::Landing::Inspect(g,c,a.Reach,a.Hand,1.61);
    if(!check || a.Layout!=id.Source.Layout || a.Terrain!=id.Source.Terrain ||
       a.Look!=check->Look || a.Entry!=check->Entry || a.Drop!=check->Drop || a.Intervals!=check->Intervals)
        return fail(Problem::Stale,c.Start);
    const Point look{a.Look.X,a.Look.Y},entry{a.Entry.X,a.Entry.Y};
    r.Direct=Straight(g,base,c.Start,look,clear,cancel);
    if(!alive()) return fail(Problem::Stale,c.Start);
    r.Feet.push_back(c.Start);
    if(!Join(g,entry,cancel,clear,r.Work,r.Feet,185000))
        return fail(r.Work.Why==Path::Stop::Limit?Problem::Limit:Problem::Search,entry);
    const int arrival=int(r.Feet.size())-1;
    r.Entry=arrival;
    for(int i=1;i<a.Intervals;++i) r.Feet.push_back(a.At(i));
    r.Feet.push_back(look);
    Grid next=base;
    int count=0;
    for(int n:base.Base)
    {
        if(n!=0 && n!=-1) return fail(Problem::Stale,c.Start);
        count+=n==0;
    }
    if(count!=base.Fine) return fail(Problem::Stale,c.Start);
    for(int j=1;j<int(r.Feet.size());++j)
    {
        const Point p=r.Feet[j-1],q=r.Feet[j];
        if(!alive()) return fail(Problem::Stale,p);
        // Stand uses a closed midpoint cover in both directions.
        const auto sample=[&](Point x,Point y,const Land::Support& s){
            const double d=Path::Range(x,y);
            const Point m=Mix(x,y,.5);
            if(clear(x,y)!=true || clear(y,x)!=true) return false;
            if(r.FirstMissing.Why==Problem::None && !Dense(base,m,.44+.5*d))
                r.FirstMissing={Problem::Coarse,m,r.LengthM};
            r.LengthM+=d;
            if(s.MinBankM<20.) {r.NearWaterM+=d;if(r.Bank<0) r.Bank=j;}
            r.PeakGrade=std::max(r.PeakGrade,s.MaxGrade);
            return true;};
        if(!Path::Chord(g,p,q,sample)) return fail(Problem::Obstruction,p);
        if(!Path::Chord(g,q,p,[](Point,Point,const Land::Support&){return true;}))
            return fail(Problem::Slope,q);
    }
    // Terra owns the fine-mask expansion, budget and neighbour band.
    Path::Trail trial{};
    trial.Finish=Path::End::Pool;trial.Layout=id.Source.Layout;trial.Terrain=id.Source.Terrain;
    trial.Bank=r.Bank;trial.Entry=arrival;trial.Pool=int(r.Feet.size())-1;
    trial.Points=r.Feet;
    if(!Path::Include(g,c,trial,next)) return fail(Problem::Limit,entry);
    if(!alive()) return fail(Problem::Stale,c.Start);
    r.NewFine=next.Fine;
    proposal=std::move(next);
    return r;
}
}
