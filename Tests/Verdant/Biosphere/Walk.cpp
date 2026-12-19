#include "WalkStand.h"
#include "Stations.h"
#include <chrono>
#include <cstdio>
#include <set>

using namespace Verdant::Biosphere;
struct Snapshot
{
    bool Active=true;
    Key Cut=0;
    bool MissingBank=false;
    bool Current() const {return Active;}
    bool Covers(const Request& r) const {return !MissingBank || r.X!=-2 || r.Y!=-2;}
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

// Inland branch of Creek.cpp::BedAt, using the real triangular v7 bed.
// This replay covers dry and saturated limits. Only UE can qualify the
// live surface, section supply, world GUID and actual loaded exclusions.
static bool Submerged(const WalkStand& s,double x,double y,double wetness)
{
    const auto f=Coast::RillFace(x/s.River.Pitch,y/s.River.Pitch);
    const auto depth=[&](int i,int j){
        const double a=i*s.River.Pitch,b=j*s.River.Pitch;
        const auto v=s.River.Vertex(s.Field,a,b,s.Base(a,b));
        assert(v.Bed+v.Depth>=.69);
        const float cm=float(v.Depth*100.);
        return cm+wetness*3.*std::round(std::clamp(cm/11.f,0.f,1.f)*255.f)/255.;
    };
    return f.At(depth(f.X,f.Y),depth(f.X+f.Step,f.Y),depth(f.X,f.Y+f.Step))>0.;
}

static Group Banks(WalkStand& s,const Group& walk,double wetness,int fail=-1,Key removed=0)
{
    Snapshot edits{true,removed};
    WalkPlan plan(true);
    Group result;
    int slices=0,channel=0,dry=0,checks=0;
    double total=0.,peak=0.;
    while (plan.State()!=WalkStage::Ready)
    {
        assert(++slices<900 && plan.State()!=WalkStage::Rejected);
        const auto start=Clock::now();
        const int before=plan.Checked();
        plan.Advance(s,edits,[&](const Plant& p){
            if (p.X>=0.) return true;
            assert(!Submerged(s,p.X,p.Y,wetness));
            return CheckBankContacts(s,p,[&](double x,double y,bool water){
                if (checks++==fail) return false;
                assert(Submerged(s,x,y,wetness)==water);
                if (water) ++channel; else ++dry;
                return true;
            });
        });
        const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        total+=ms;
        peak=std::max(peak,ms);
        if (before>=int(walk.size())) assert(plan.Checked()<=before+1);
        assert(!plan.Mix(0) && !plan.Mix(WalkTiles));
    }
    assert(plan.OfferAll(s,edits,[&](const Plant& p){result.push_back(p);}));
    assert(result.size()>=walk.size() && std::equal(walk.begin(),walk.end(),result.begin()));
    assert(plan.Checked()==int(result.size()) && plan.BankCount()==int(result.size()-walk.size()));
    if (fail>=0)
    {
        assert(plan.Withheld() && !plan.Mix(WalkTiles) && walk==result);
        return result;
    }
    assert(!plan.Withheld() && channel==plan.BankCount() && dry==8*channel);
    int count=0;
    for (int i=WalkTiles;i<WalkTiles+FordTiles;++i)
    {
        const auto* mix=plan.Mix(i);
        assert(mix && mix->Revision==1);
        for (int n:mix->Counts) count+=n;
    }
    assert(count==plan.BankCount() && !plan.Mix(WalkTiles+FordTiles));
    Key full=14695981039346656037ull;
    for (const auto& p:result) full=PlacementDigest(full,p);
    std::printf("wet=%.1f bank=%d channel=%d dry_rim=%d retained=%d combined=%zu ids=%016llx full=%016llx quanta=%d total_ms=%.4f peak_ms=%.4f bytes=%zu\n",
        wetness,count,channel,dry,plan.Indexed(),result.size(),Hash(result),full,slices,total,peak,plan.Bytes());
    return result;
}

static void BankFailures(WalkStand& s,const Group& walk)
{
    auto& sedges=s.Plants[5+int(Herb::Sedge)];
    const int original=sedges.Num();
    const auto planted=std::count_if(walk.begin(),walk.end(),[](const auto& p){return p.Kind==Herb::Sedge;});
    for (int fault=0;fault<3;++fault)
    {
        Snapshot edits;
        edits.MissingBank=fault==0;
        // Walk fits exactly. Even one extra sedge must withhold all four bank tiles.
        if (fault==1) sedges.resize(8192-planted,PoseSample{{0.,9900.,0.},FVector(1.)});
        WalkPlan plan(true);
        for (int i=0;i<120 && plan.State()!=WalkStage::Ready && plan.State()!=WalkStage::Rejected;++i)
            plan.Advance(s,edits,[&](const Plant& p){
                if (fault==2 && p.X<0.) edits.Active=false;
                return edits.Active;
            });
        Group result;
        const bool ok=plan.OfferAll(s,edits,[&](const Plant& p){result.push_back(p);});
        if (fault==2) assert(!ok && result.empty() && !plan.Mix(0));
        else assert(ok && plan.Withheld() && plan.Mix(0) && !plan.Mix(WalkTiles) && result==walk);
        sedges.resize(original);
    }
}

static void CheckFord(WalkStand& s,const Group& walk,bool manifest)
{
    const auto all=Banks(s,walk,0.);
    assert(all.size()==237 && Hash(all)==0x2cd7db2742090b2full);
    const std::span<const Plant> bank{all.data()+walk.size(),all.size()-walk.size()};
    if (manifest)
        for (const auto& p:bank)
            std::printf("bank,%016llx,%s,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
                        p.Id,Library[int(p.Kind)].Name,p.X,p.Y,p.Z,p.East,p.North,p.YawDegrees,p.Scale,p.Height);
    WalkRoots roots(true);
    while (!roots.Ready()) assert(roots.Scan(s,73));
    Snapshot edits;
    std::size_t offset=all.size();
    double gap=100.,nearest=100.;
    for (int n=FordTiles-1;n>=0;--n)
    {
        Tile t;
        WalkSurvey survey;
        const auto r=FordTile(s.Field,n);
        assert(survey.Advance(r,s,roots,edits,t,Cells+2)==Status::Ready);
        List<RetainedRoot> brute;
        assert(IndexRetained(r,5,s,brute));
        offset-=t.Count;
        assert(offset>=walk.size() && std::equal(t.Plants().begin(),t.Plants().end(),all.begin()+offset));
        std::printf("bank_tile=%d,%d count=%d ",r.X,r.Y,t.Count);
        for (int k=0;k<SpeciesCount;++k)
            if (t.Mix.Counts[k]) std::printf("%s=%d ",Library[k].Name,t.Mix.Counts[k]);
        std::puts("");
        for (const auto& p:t.Plants())
        {
            const double d=s.BankDistance(p.X,p.Y);
            assert(d<=6.20 && !s.OnStone(p.X,p.Y,p.Space) && Access(p.X,p.Y,p.Space));
            assert(int(std::floor(p.X/12.))==r.X && int(std::floor(p.Y/12.))==r.Y);
            gap=std::min(gap,std::hypot(p.X+5.84,p.Y+16.98)-p.Space);
            nearest=std::min(nearest,d-p.Space);
            for (const auto& a:brute) assert(std::hypot(p.X-a.X,p.Y-a.Y)>=p.Space+a.Radius);
            for (const auto& q:all)
                if (p.Id!=q.Id) assert(!Overlap(p,q));
        }
    }
    std::set<Key> IDs;
    for (const auto& p:all) assert(IDs.insert(p.Id).second);
    assert(offset==walk.size() && gap>=4.5);
    std::printf("ford_space=%.4f axis_space=%.4f V03 ",gap,nearest);
    const int seen=RouteTest::Ford.Check(s,bank);
    std::printf("V02 ");
    assert(RouteTest::Grove.Check(s,walk)==13);
    std::printf("V04 ");
    assert(RouteTest::Meadow.Check(s,walk)==13);
    std::puts("");
    assert(!bank.empty() && seen==13);
    for (auto& group:s.Plants) std::reverse(group.begin(),group.end());
    assert(Banks(s,walk,1.)==all);
    assert(Banks(s,walk,.5,0)==walk);
    assert(Banks(s,walk,.5,int(bank.size())*9-1)==walk);
    auto pruned=all;
    pruned.pop_back();
    assert(Banks(s,walk,.5,-1,bank.back().Id)==pruned);
    BankFailures(s,walk);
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
    assert(first.size()==216 && Hash(first)==0xd4249be093f4ba08ull && again==first);
    WalkRoots roots;
    while (!roots.Ready()) assert(roots.Scan(s,97));
    assert(roots.Count()==809);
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
    CheckFord(s,first,argc>1);
    std::printf("full=%016llx shaded=%d ",full,shaded);
    std::printf("PASS seam_pairs=%d path_space=%.5f bloom_space=%.5f\n",nearSeams,closest,bloom);
}
