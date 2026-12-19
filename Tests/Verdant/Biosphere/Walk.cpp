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

using Clock=std::chrono::steady_clock;
using Group=std::vector<Plant>;
using Route=std::array<Group,WalkTiles>;
static Key Hash(const Group& points)
{
    Key digest=14695981039346656037ull;
    for (const auto& p:points) digest=(digest^p.Id)*1099511628211ull;
    return digest;
}

static Group Build(WalkStand& s,Snapshot snapshot,int cutAfter=-1)
{
    WalkPlan plan;
    Group output;
    int slices=0;
    double total=0.,peak=0.;
    while (plan.State()!=WalkStage::Ready && plan.State()!=WalkStage::Rejected)
    {
        assert(++slices<=180);
        const auto start=Clock::now();
        const int before=plan.Checked();
        plan.Advance(s,snapshot,[&](const Plant& p){
            return p.Id && plan.Checked()!=cutAfter; // inject rejected live sample
        });
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        total+=ms;
        peak=std::max(peak,ms);
        assert(!plan.Mix(0) && plan.Checked()-before<=12 && output.empty());
        if (cutAfter==-2 && slices==4) snapshot.Active=false;
        if (cutAfter==-3 && slices==1) s.Plants[5].push_back({});
    }
    if (cutAfter==-3) s.Plants[5].pop_back();
    if (cutAfter==-4) snapshot.Active=false;
    const auto append=[&](const Plant& p){output.push_back(p);};
    const bool offered=plan.OfferAll(s,snapshot,append);
    assert(!plan.OfferAll(s,snapshot,append));
    if (cutAfter!=-1)
    {
        assert(!offered && output.empty() && !plan.Mix(0) && plan.State()==WalkStage::Rejected);
        return output;
    }
    assert(offered && int(output.size())==plan.Checked() && plan.Checked()==plan.Count());
    int sum=0;
    for (int i=0;i<WalkTiles;++i)
    {
        const auto* mix=plan.Mix(i);
        assert(mix && mix->Revision==1);
        for (auto n:mix->Counts) sum+=n;
    }
    assert(sum==plan.Count() && !plan.Mix(WalkTiles));
    std::printf("walk count=%zu hash=%016llx quanta=%d total_ms=%.4f peak_ms=%.4f plan_bytes=%zu\n",
        output.size(),Hash(output),slices,total,peak,plan.Bytes());
    return output;
}

int main(int argc,char**)
{
    WalkStand s;
    Snapshot edits;
    const auto grove=WalkTile(s.Field,3);
    Legacy old;
    old.Channel=ReachAt(s,grove);
    assert(IndexRetained(grove,5,s,old.Kept));
    Tile t;
    assert(Prepare(grove,Landscape{s,old},t)==Status::Ready && t.Count==24);
    std::printf("single=%d\n",t.Count);
    // Cold here means only the first route pass after creating the stock
    // snapshot. Clear the fixture's own lazy vertex cache between passes.
    s.Nodes.clear();
    const auto first=Build(s,edits);
    const auto again=Build(s,edits);
    assert(!first.empty() && again==first);
    WalkRoots roots;
    while (!roots.Ready()) assert(roots.Scan(s,97));
    std::printf("retained=%d\n",roots.Count());
    Route tiles;
    std::set<Key> ids;
    int nearSeams=0,shaded=0;
    double closest=100.,bloom=100.;
    for (int n:{11,3,1,5,9,6,4,0,8,10,2,7})
    {
        const auto r=WalkTile(s.Field,n);
        WalkSurvey survey;
        assert(survey.Advance(r,s,roots,edits,t,Cells+2)==Status::Ready);
        List<RetainedRoot> brute;
        assert(IndexRetained(r,5,s,brute));
        tiles[n].assign(t.Plants().begin(),t.Plants().end());
        std::printf("tile=%d,%d count=%d ",r.X,r.Y,t.Count);
        for (int k=0;k<SpeciesCount;++k)
            if (t.Mix.Counts[k]) std::printf("%s=%d ",Library[k].Name,t.Mix.Counts[k]);
        std::puts("");
        for (const auto& p:t.Plants())
        {
            assert(ids.insert(p.Id).second);
            double nearRoot;
            const auto shade=s.Cover(p.X,p.Y,nearRoot);
            if (shade>.5 && nearRoot<2.5) ++shaded;
            assert(int(std::floor(p.X/12.))==r.X && int(std::floor(p.Y/12.))==r.Y);
            for (const auto& other:brute)
                assert(std::hypot(p.X-other.X,p.Y-other.Y)>=p.Space+other.Radius);
            assert(OutsideMapleRoots(p.X,p.Y,p.Space) && !s.OnStone(p.X,p.Y,p.Space));
            assert(s.BankDistance(p.X,p.Y)>4.35+p.Space && Access(p.X,p.Y,p.Space));
            closest=std::min(closest,std::abs(p.Y)-p.Space);
            bloom=std::min(bloom,std::hypot(p.X-62.145,p.Y-1.773)-p.Space);
            if (argc>1)
                std::printf("plant,%d,%d,%016llx,%s,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
                    r.X,r.Y,p.Id,Library[int(p.Kind)].Name,p.X,p.Y,p.Z,p.East,p.North,
                    p.YawDegrees,p.Scale,p.Height,p.Pad,p.Space);
        }
    }
    Group ordered;
    for (const auto& tile:tiles)
        for (const auto& p:tile)
        {
            for (const auto& q:ordered)
            {
                assert(!Overlap(p,q));
                if ((std::floor(p.X/12.)!=std::floor(q.X/12.) || std::floor(p.Y/12.)!=std::floor(q.Y/12.)) &&
                    std::hypot(p.X-q.X,p.Y-q.Y)<3.) ++nearSeams;
            }
            ordered.push_back(p);
        }
    assert(shaded && nearSeams && ordered==first && closest>=1.45 && bloom>=.65);
    for (auto& group:s.Plants) std::reverse(group.begin(),group.end());
    assert(Build(s,edits)==first);
    edits.Cut=first.front().Id;
    const auto altered=Build(s,edits);
    assert(altered==Group(first.begin()+1,first.end()));
    edits.Cut=0;
    for (const int failure:{-2,-3,-4,int(first.size())-1}) Build(s,edits,failure);
    Key full=14695981039346656037ull;
    for (const auto& p:first) full=PlacementDigest(full,p);
    WalkSurvey partial;
    assert(partial.Advance(grove,s,roots,edits,t,1)==Status::Pending && !t.Mix.Revision && !t.Count);
    assert(partial.Advance(WalkTile(s.Field,8),s,roots,edits,t,2)==Status::Unsupported && !t.Mix.Revision);
    std::printf("full=%016llx shaded=%d ",full,shaded);
    std::printf("PASS seam_pairs=%d path_space=%.5f bloom_space=%.5f\n",nearSeams,closest,bloom);
}
