#pragma once
#include "ProvinceSurveyGrid.h"
#include <queue>

// Worker-only nomination on an immutable metre surface. Never changes a
// vertex, station, spawn, stand or current grid. This is a terrain test,
// not a movement authority or an instruction to drive a player.
namespace Terra::Province::Corridor
{
using XY=Landing::XY;
enum class End { Unknown,NoBank,Quiet,NoLanding,Blocked,BankOnly,Pool,Rim,Cancelled };
enum class Stop { None,NoRoot,Frontier,Limit,Cancelled,Link };
struct Effort { int Popped=0,Excluded=0; Stop Why=Stop::None; };
struct Trail
{
    std::uint64_t Layout{},Terrain{};
    End Finish=End::Unknown;
    Effort River{},Falls{},Ascent{};
    std::vector<XY> Points;
    int Bank=-1,StationIndex=-1,Entry=-1,Pool=-1,Rim=-1;
    double WalkM=0.,MaxGrade=0.,MinBankM=4096.;
    bool Complete() const {return Finish==End::Pool || Finish==End::Rim;}
};

inline double Range(XY a,XY b) {return std::hypot(a.X-b.X,a.Y-b.Y);}
inline bool Firm(const Support& s)
{
    return s.MinCoastM>=1. && s.MinBankM>=1.42 && s.MaxGrade<=.65 &&
           s.ElevationM-s.DropM>=.15;
}

// Replay exactly the circumscribed support of SurveyWalk::Stand in
// quarter-metre or shorter increments. Retain the actual direction for
// sweeps. Branches are never linked across a gap.
template<class Visit>
bool Chord(const Ground& g,XY a,XY b,const Visit& visit)
{
    const double d=Range(a,b);
    if (!(d<=3.)) return false;
    const int count=std::max(1,int(std::ceil(d*4.)));
    XY p=a;
    for (int i=1;i<=count;++i)
    {
        const double t=double(i)/count;
        const XY q=i==count?b:XY{a.X+t*(b.X-a.X),a.Y+t*(b.Y-a.Y)};
        const auto s=g.Footprint(.5*(p.X+q.X),.5*(p.Y+q.Y),.44+.5*Range(p,q));
        if (!s || !Firm(*s) || !visit(p,q,*s)) return false;
        p=q;
    }
    return true;
}

namespace Search
{
// Absolute two-metre world addresses. A pair of r=1.60 m endpoint
// discs encloses the swept .44 m pawn even on the 2*sqrt(2) diagonal.
// Chord rechecks the host's individual midpoint covers after traceback.
inline constexpr int Size=Half,Total=Size*Size;
inline XY At(int k) {return {double(2*(k%Size)-Half),double(2*(k/Size)-Half)};}
inline int Nearest(XY p)
{
    if (!(std::abs(p.X)<Half-3. && std::abs(p.Y)<Half-3.)) return -1;
    return int(std::round(.5*p.X))+Half/2+Size*(int(std::round(.5*p.Y))+Half/2);
}
struct Open
{
    int Priority,Cost,Index;
    bool operator<(const Open& b) const
    {
        if (Priority!=b.Priority) return Priority>b.Priority;
        if (Cost!=b.Cost) return Cost<b.Cost;
        return Index>b.Index;
    }
};
struct Record {int Cost=0,Parent=-1;};
inline constexpr int Closed=-2,Denied=-3;
inline bool Running(const std::atomic_bool& cancel){return !cancel.load(std::memory_order_relaxed);}

// Bounded weighted A*. The first connected result is deterministic,
// without a shortest-path guarantee. Prefer a gentle escape to a steep
// shortcut. Keep the search independent of visibility and loaded tiles.
struct Unrestricted {bool operator()(XY,XY) const {return true;}};
template<class Accept,class Allow=Unrestricted>
bool Leg(const Ground& g,XY start,XY target,const Accept& accept,int limit,
         const std::atomic_bool& cancel,Effort& work,std::vector<XY>& path,const Allow& allow={})
{
    work={};
    const auto fail=[&](Stop why){work.Why=why;return false;};
    if (!Running(cancel)) return fail(Stop::Cancelled);
    const int root=Nearest(start);
    if (root<0 || Nearest(target)<0) return fail(Stop::NoRoot);
    const auto origin=At(root);
    const auto source=g.Footprint(origin.X,origin.Y,1.6);
    if (!source || !Firm(*source) || allow(start,origin)!=true) return fail(Stop::NoRoot);
    // Parent always refers to a settled node. A negative cost marks a
    // closed node while the nonnegative parent stays available to trace.
    std::vector<Record> map(Total);
    std::priority_queue<Open> queue;
    map[root]={1,root};
    queue.push({0,1,root});
    while (!queue.empty())
    {
        if (!Running(cancel)) return fail(Stop::Cancelled);
        const auto top=queue.top();queue.pop();
        const int id=top.Index;
        auto& base=map[id];
        if (base.Cost!=top.Cost) continue;
        if (++work.Popped>limit) return fail(Stop::Limit);
        base.Cost=Closed;
        const auto p=At(id);
        if (accept(p))
        {
            std::vector<XY> reverse;
            for (int j=id;j!=root;j=map[j].Parent)
            {
                if (j<0 || j>=Total || reverse.size()>=4096) return fail(Stop::Limit);
                reverse.push_back(At(j));
            }
            if (Range(origin,start)>0.) reverse.push_back(origin);
            path.insert(path.end(),reverse.rbegin(),reverse.rend());
            return true;
        }
        for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx)
        {
            if (!dx && !dy) continue;
            const int x=id%Size+dx,y=id/Size+dy;
            if (x<=0 || x>=Size || y<=0 || y>=Size) continue;
            const int j=x+y*Size;
            auto& next=map[j];
            const int units=dx&&dy?283:200;
            if (next.Cost<0 || (next.Cost && next.Cost<=top.Cost+units)) continue;
            const auto q=At(j);
            const auto s=g.Footprint(q.X,q.Y,1.6);
            if (!s || !Firm(*s))
            {
                next.Cost=Denied;++work.Excluded;continue;
            }
            // A failed sweep is directional. Another predecessor may still reach q.
            if (allow(p,q)!=true) {++work.Excluded;continue;}
            const int cost=top.Cost+units+int(std::round(64.*s->MaxGrade));
            if (next.Cost && next.Cost<=cost) continue;
            next={cost,id};
            if (queue.size()>=65536) return fail(Stop::Limit);
            queue.push({cost+int(std::round(155.*Range(q,target))),cost,j});
        }
    }
    return fail(Stop::Frontier);
}

inline bool Sees(const Ground& g,const Site& s,const Station& t)
{
    const Sections::Level from{s.X,s.Y,s.ElevationM+1.61},to{t.X,t.Y,t.StageM};
    const auto ray=Sections::Trace(g,from,to);
    return ray && ray->MinimumM>.10;
}
inline int Closest(std::span<const Station> line,int first,int last,XY x)
{
    int id=-1;
    double d=4096.;
    for (int i=first;i<=last;++i)
    {
        const auto& p=line[i];
        const double r=Range(x,{p.X,p.Y});
        if (r<d) {d=r;id=i;}
    }
    return id;
}

// A visible main-stem bend on the arrival side of the first confluence.
// The station must remain well downstream of the selected waterfall.
inline int Bend(const Ground& g,int first,int last,XY p)
{
    const auto s=g.Sample(p.X,p.Y);
    if (!s || s->Reach!=0 || !(s->BankM>2. && s->BankM<14.) || s->Grade>.35) return -1;
    const auto line=g.Course(0);
    const auto at=std::lower_bound(line.begin()+first,line.begin()+last+1,s->AlongM,
        [](const Station& a,double t){return a.AlongM<t;});
    if (at==line.begin()+first || at==line.begin()+last+1) return -1;
    const int i=int(at-line.begin());
    const int j=Closest(line,i-1,i,p);
    return j>=0 && s->ElevationM>line[j].StageM && Sees(g,*s,line[j])?j:-1;
}
}

// The original SurveySpur exposes a single fall without an Event field.
// On the newer API keep the original high-only rule unless the caller
// explicitly asks to inspect the stock single-drop survey.
template<class Approach>
bool FirstDrop(const Approach& a)
{
    if constexpr (requires {a.Event;}) return a.Event==0;
    return true;
}
template<class Land>
bool HasHigh(const Land& g)
{
    if constexpr (requires {g.CataractRevision();}) return g.CataractRevision()!=0;
    return false;
}

// Report a committed *prefix* only. A blocked extension cannot turn a
// river approach into a successful waterfall walk or a rim observation.
inline Trail Find(const Ground& g,const Landing::Chart& c,const Survey::Grid& grid,
                  const std::atomic_bool& cancel,bool singleSurvey=false)
{
    Trail t{};
    if (!g.Valid() || g.Seed()!=c.Seed || c.Signature()!=g.ChartSignature()) return t;
    const auto line=g.Course(0);
    const int first=g.Junction(1)+2,last=g.Mouth()-2;
    if (first<3 || last<=first || last>=int(line.size())) return t;
    t.Layout=c.Signature();t.Terrain=g.Digest();
    t.Points.push_back(c.Start);
    const auto finish=[&](End end){
        t.Finish=Search::Running(cancel)?end:End::Cancelled;
        return std::move(t);};
    const auto extend=[&](std::size_t keep){
        double dist=t.WalkM,peak=t.MaxGrade,gap=t.MinBankM;
        for (std::size_t j=keep;j<t.Points.size();++j)
        {
            const auto record=[&](XY a,XY b,const Support& s){
                dist+=Range(a,b);peak=std::max(peak,s.MaxGrade);
                gap=std::min(gap,s.MinBankM);return true;};
            if (!Search::Running(cancel) || !Chord(g,t.Points[j-1],t.Points[j],record))
            {
                t.Points.resize(keep);return false;
            }
        }
        t.WalkM=dist;t.MaxGrade=peak;t.MinBankM=gap;
        return true;};
    const int goal=Search::Closest(line,first,last,c.Start);
    if (goal<0) return finish(End::NoBank);
    int station=-1;
    const auto bank=[&](XY p){
        station=Search::Bend(g,first,last,p);
        return station>=0;};
    if (!Search::Leg(g,c.Start,{line[goal].X,line[goal].Y},bank,36000,cancel,t.River,t.Points))
        return finish(End::NoBank);
    if (t.Points.size()<2 || !extend(1))
    {
        t.River.Why=Stop::Link;return finish(End::NoBank);
    }
    t.StationIndex=station;t.Bank=int(t.Points.size())-1;
    if (!HasHigh(g) && (!singleSurvey || !g.Drop(0)))
        return finish(g.Drop(0)?End::NoLanding:End::Quiet);
    if (!grid.Fall || !FirstDrop(*grid.Fall) || grid.Fall->Reach!=0 ||
        grid.Fall->Layout!=t.Layout || grid.Fall->Terrain!=t.Terrain) return finish(End::NoLanding);
    const auto match=Landing::Inspect(g,c,0,grid.Fall->Hand,1.61);
    if (!match || match->Entry.X!=grid.Fall->Entry.X || match->Entry.Y!=grid.Fall->Entry.Y ||
        match->Look.X!=grid.Fall->Look.X || match->Look.Y!=grid.Fall->Look.Y) return finish(End::NoLanding);
    const XY entry{match->Entry.X,match->Entry.Y};
    const auto join=[&](XY p){
        return Range(p,entry)<=2.6 && Chord(g,p,entry,[](XY,XY,const Support&){return true;});};
    const auto keep=t.Points.size();
    if (!Search::Leg(g,t.Points.back(),entry,join,185000,cancel,t.Falls,t.Points))
        return finish(End::BankOnly);
    if (Range(t.Points.back(),entry)>0.) t.Points.push_back(entry);
    const int index=int(t.Points.size())-1;
    for (int i=1;i<match->Intervals;++i) t.Points.push_back(match->At(i));
    t.Points.push_back({match->Look.X,match->Look.Y});
    if (!extend(keep))
    {
        t.Falls.Why=Stop::Link;return finish(End::Blocked);
    }
    t.Entry=index;t.Pool=int(t.Points.size())-1;
    // The pool-side station already has the landing's three terrain
    // sight tests. Seek a separate safe upper shoulder, no cliff jump.
    const auto& lip=line[match->Drop.Upper];
    const XY top{lip.X,lip.Y};
    const auto rim=[&](XY p){
        if (Range(p,top)>27.) return false;
        const auto s=g.Sample(p.X,p.Y);
        const auto pad=g.Footprint(p.X,p.Y,2.);
        if (!s || !pad || !Firm(*pad) || pad->MaxGrade>.35 || pad->MinBankM<3. ||
            s->Reach!=0 || s->AlongM>lip.AlongM || s->ElevationM<lip.StageM ||
            s->CrossM*match->Hand<=0.) return false;
        return Search::Sees(g,*s,lip);};
    const auto count=t.Points.size();
    if (!Search::Leg(g,t.Points.back(),top,rim,48000,cancel,t.Ascent,t.Points))
        return finish(End::Pool);
    if (!extend(count)) {t.Ascent.Why=Stop::Link;return finish(End::Pool);}
    t.Rim=int(t.Points.size())-1;
    return finish(End::Rim);
}

// Expand a not-yet-built event 0 survey on a scratch copy. Exact old
// start, fall and spine stay in place. No dropping other masks to fit.
// Apply before Grid.Build or any registration/placement address exists.
inline bool Include(const Ground& g,const Landing::Chart& c,const Trail& t,Survey::Grid& grid)
{
    if (!g.Valid() || c.Seed!=g.Seed() || t.Layout!=g.ChartSignature() ||
        t.Layout!=c.Signature() || t.Terrain!=g.Digest() || t.Bank<1 ||
        t.Bank>=int(t.Points.size()) || t.Points.front()!=c.Start ||
        t.Finish==End::Cancelled || !(t.Complete() || t.Finish==End::Quiet)) return false;
    if (t.Complete() && (!grid.Fall || !FirstDrop(*grid.Fall) || grid.Fall->Terrain!=t.Terrain ||
        t.Entry<=t.Bank || t.Entry>=t.Pool || t.Pool>=int(t.Points.size()) ||
        t.Points[t.Pool].X!=grid.Fall->Look.X || t.Points[t.Pool].Y!=grid.Fall->Look.Y)) return false;
    if (t.Finish==End::Quiet && (grid.Fall || g.Drop(0))) return false;
    using Grid=Survey::Grid;
    Grid next=grid;
    int count=0;
    for (int b:grid.Base)
    {
        if (b!=0 && b!=-1) return false;
        count+=b==0;
    }
    if (count!=grid.Fine) return false;
    XY prior=c.Start;
    for (const auto& p:t.Points)
    {
        if (!(Range(prior,p)<=3. && std::abs(p.X)<Half-6. && std::abs(p.Y)<Half-6.)) return false;
        // Half the longest edge plus a closed 3 m neighbour band.
        for (int j=int(p.Y+Half-5.)/Grid::B;j<=int(p.Y+Half+5.)/Grid::B;++j)
            for (int i=int(p.X+Half-5.)/Grid::B;i<=int(p.X+Half+5.)/Grid::B;++i)
                if (!next.Dense(i,j))
                {
                    next.Base[j*Grid::N+i]=0;
                    if (++next.Fine*289+33400>420000) return false;
                }
        prior=p;
    }
    if (next.Fine*289+33400>420000) return false;
    grid=std::move(next);
    return true;
}

template<class Read,class Bound,class Current,class Clear>
bool CheckChord(const Ground& g,XY start,XY end,Upper::Key key,
                const Read& read,const Bound& bound,const Current& current,const Clear& clear)
{
    if (!key.Matches(g) || current(key)!=true) return false;
    return Chord(g,start,end,[&](XY a,XY b,const Support&){
        const auto q=Passage::Check(g,key,a.X,a.Y,b.X,b.Y,.44,read,bound,current);
        return q && q->Dry(key,.01) && q->MaxGrade<=.65 &&
               clear(key,a,b)==true && current(key)==true;
    });
}

// Incremental bidirectional preflight. For each actual visited segment
// require the existing registered triangle and all-source upper envelope
// plus a current owner sweep (bodies, trees, terrain edits and rights).
// No positive result is cached for a different time or direction.
template<class Read,class Bound,class Current,class Clear>
bool CheckEdge(const Ground& g,const Trail& t,int from,int to,Upper::Key key,
               const Read& read,const Bound& bound,const Current& current,const Clear& clear)
{
    if (!key.Matches(g) || key.Terrain!=t.Terrain || key.Layout!=t.Layout ||
        !(t.Complete() || t.Finish==End::Quiet) || from<0 || to<0 ||
        from>=int(t.Points.size()) || to>=int(t.Points.size()) || std::abs(from-to)!=1 ||
        current(key)!=true) return false;
    return CheckChord(g,t.Points[from],t.Points[to],key,read,bound,current,clear);
}
}
