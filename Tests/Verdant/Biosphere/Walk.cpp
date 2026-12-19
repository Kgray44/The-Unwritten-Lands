#include "WalkStand.h"
#include <chrono>
#include <cstdio>
#include <set>

using namespace Verdant::Biosphere;
struct Snapshot
{
    bool Active=true;
    Key Cut=0;
    bool Current() const {return Active;}
    bool Covers(const Request&) const {return true;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key key) const {return key==Cut;}
};

struct Legacy:Snapshot
{
    List<RetainedRoot> Kept;
    Bank Channel;
    std::optional<Distances> DistancesAt(double x,double y) const {return Distances{Channel.Distance(x,y),{}};}
    std::optional<bool> Clear(double x,double y,double pad) const
    {
        if (!TrialClear(Channel.Distance(x,y),x,y,pad)) return false;
        for (auto p:Kept)
            if (std::hypot(x-p.X,y-p.Y)<pad+p.Radius) return false;
        return true;
    }
};

Bank ReachAt(const WalkStand& s,const Request& r)
{
    Bank b;
    for (int i=1;i<s.Course.Num();++i)
    {
        const auto a=s.Course[i-1]*.01,e=s.Course[i]*.01;
        assert(b.Include(r,a.X,a.Y,e.X,e.Y));
    }
    return b;
}

int main()
{
    const WalkStand s;
    WalkRoots roots;
    while (!roots.Ready()) assert(roots.Scan(s));
    std::printf("retained=%d\n",roots.Count());
    Snapshot edits;
    const auto grove=WalkTile(s.Field,3);
    Legacy old;
    old.Channel=ReachAt(s,grove);
    assert(IndexRetained(grove,5,s,old.Kept));
    Tile t;
    assert(Prepare(grove,Landscape{s,old},t)==Status::Ready);
    std::printf("single=%d\n",t.Count);
    for (int n=0;n<WalkTiles;++n)
    {
        const auto r=WalkTile(s.Field,n);
        const auto bank=ReachAt(s,r);
        assert(PrepareWalk(r,s,roots,bank,edits,t)==Status::Ready);
        std::printf("%d,%d count=%d ",r.X,r.Y,t.Count);
        for (int k=0;k<SpeciesCount;++k)
            if (t.Mix.Counts[k]) std::printf("%s=%d ",Library[k].Name,t.Mix.Counts[k]);
        std::puts("");
    }
}
