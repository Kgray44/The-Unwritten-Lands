#include "PrecisionStand.h"
#include "Stations.h"
#include "BankDepth.h"
#include <chrono>
#include <map>

using Group=std::vector<Plant>;
using Clock=std::chrono::steady_clock;
struct Edits:StockMasks
{
    Key Cut=0;
    bool Live=true;
    bool Current() const {return Live;}
    std::optional<bool> Removed(Key id) const {return Cut==id;}
};

static Key Digest(std::span<const Plant> plants,bool full)
{
    Key h=14695981039346656037ull;
    for (const Plant& p:plants) h=full ? PlacementDigest(h,p) : (h^p.Id)*1099511628211ull;
    return h;
}

static Group Plan(PrecisionStand& s,bool banks,bool meadow,Key removed=0,int fault=0)
{
    WalkPlan plan(banks,meadow);
    Edits edits;
    edits.Cut=removed;
    Group out;
    int steps=0,extra=0;
    double thinMs=0.;
    double total=0.,peak=0.;
    while (plan.State()!=WalkStage::Ready && plan.State()!=WalkStage::Rejected)
    {
        assert(++steps<220 && !plan.Mix(6));
        const auto stage=plan.State();
        const bool testing=stage==WalkStage::Drifts || stage==WalkStage::Thin || stage==WalkStage::CheckDrifts;
        if (fault==1 && stage==WalkStage::Thin) edits.Live=false;
        const auto start=Clock::now();
        plan.Advance(s,edits,[&](const Plant& p){
            return !(fault==2 && stage==WalkStage::CheckDrifts && plan.Checked()==plan.Count()-1) && p.Id!=0;
        });
        if (testing)
        {
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            peak=std::max(peak,ms);
            if (stage==WalkStage::Thin) thinMs+=ms;
            total+=ms;
            ++extra;
        }
    }
    const bool ok=plan.OfferAll(s,edits,[&](const auto& p){out.push_back(p);});
    if (fault==1) {assert(!ok && !plan.Mix(6));return out;}
    assert(ok && plan.WithheldDrifts()==(fault==2) && plan.BankCount()==(banks ? 21 : 0));
    const int cut=int(removed && removed<DriftKey(-32768,-32768,0));
    assert(plan.Checked()==int(out.size()) && int(out.size())==216-cut+plan.BankCount()+plan.MeadowCount());
    assert(plan.DriftFailure()==(fault==2 ? DriftStop::Validation : DriftStop::None));
    std::array<HerbMix,WalkTiles+FordTiles> expected{};
    for (const auto& p:out)
    {
        const int i=int(std::floor(p.X/TileM)),j=int(std::floor(p.Y/TileM));
        const int owner=i>=0 ? 2*i+j+1 : WalkTiles+2*(-1-i)-1-j;
        ++expected.at(owner).Counts[int(p.Kind)];
    }
    for (int i=0;i<WalkTiles+(banks ? FordTiles : 0);++i)
        assert(plan.Mix(i) && plan.Mix(i)->Revision==1 && plan.Mix(i)->Counts==expected[i].Counts);
    std::printf("banks=%d meadow=%d roots=%zu added=%d ids=%016llx full=%016llx additional_quanta=%d extra_ms=%.4f peak_ms=%.4f thin_ms=%.4f bytes=%zu\n",
        int(banks),int(meadow),out.size(),plan.MeadowCount(),Digest(out,false),Digest(out,true),extra,total,peak,thinMs,plan.Bytes());
    return out;
}

static void Inspect(PrecisionStand& s,const Group& all,bool manifest)
{
    const std::span<const Plant> extra{all.data()+237,all.size()-237};
    std::set<Key> ids;
    std::map<Key,Group> parents;
    std::array<int,SpeciesCount> mix{};
    double path=100.,bloom=100.,retained=100.,closest=100.,flower=100.;
    int positive=0,negative=0;
    double actual=100.;
    for (const auto& t:s.Plants[5+int(Herb::Fireweed)])
    {
        flower=std::min(flower,std::hypot(.01*t.Location.X-62.145,.01*t.Location.Y-1.773));
        actual=std::min(actual,std::hypot(.01*t.Location.X-62.4438239,.01*t.Location.Y-1.64837832));
    }
    assert(actual<.001);
    for (const auto& p:all) assert(ids.insert(p.Id).second);
    for (const auto& p:extra)
    {
        assert(MeadowSpace(p.X,p.Y,p.Space) && !Submerged(s,p.X,p.Y,1.));
        assert(!s.OnStone(p.X,p.Y,p.Space) && OutsideMapleRoots(p.X,p.Y,p.Space));
        const Request r{s.Field,7,int(p.X/12.),int(std::floor(p.Y/12.)),1,1};
        List<RetainedRoot> brute;
        assert(IndexRetained(r,5,s,brute));
        for (const auto& q:brute)
            retained=std::min(retained,std::hypot(p.X-q.X,p.Y-q.Y)-p.Space-q.Radius);
        for (const auto& q:all)
            if (p.Id!=q.Id) closest=std::min(closest,std::hypot(p.X-q.X,p.Y-q.Y)-p.Space-q.Space);
        ++mix[int(p.Kind)];
        (p.Y>0. ? positive : negative)++;
        path=std::min(path,std::abs(p.Y)-p.Space);
        bloom=std::min(bloom,std::hypot(p.X-62.145,p.Y-1.773)-p.Space);
        parents[p.Id>>8].push_back(p);
        if (manifest) std::printf("meadow,%016llx,%s,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            p.Id,Library[int(p.Kind)].Name,p.X,p.Y,p.Z,p.East,p.North,p.YawDegrees,p.Scale,p.Height);
    }
    for (int k=0;k<SpeciesCount;++k) if (mix[k]) std::printf("%s=%d ",Library[k].Name,mix[k]);
    std::puts("");
    std::printf("positive=%d negative=%d protected_fireweed_m=%.6f bloom=%.4f path=%.4f retained=%.6f closest=%.6f\n",
        positive,negative,flower,bloom,path,retained,closest);
    assert(retained>=0. && closest>=0. && bloom>=2.50 && path>=2.28);
    int longer=0;
    double grove=0.,meadow=0.;
    for (const auto& p:all)
        if (p.X>=11. && p.X<24.)
            for (const auto& q:all)
                if ((p.Id>>8)==(q.Id>>8)) grove=std::max(grove,std::hypot(p.X-q.X,p.Y-q.Y));
    for (const auto& [key,group]:parents)
    {
        double length=0.;
        for (const auto& a:group)
        for (const auto& b:group)
        {
            length=std::max(length,std::hypot(a.X-b.X,a.Y-b.Y));
        }
        meadow=std::max(meadow,length);
        if (length>2.*Spread) ++longer;
        std::printf(" %llx=%zu/%.2fm",key&0xffffffff,group.size(),length);
    }
    std::printf("\nparents=%zu long=%d longest=%.3f grove=%.3f V04 ",parents.size(),longer,meadow,grove);
    assert(positive && negative && longer>=2 && grove>0. && meadow>grove);
    assert(RouteTest::Meadow.Check(s,extra)==13);
    std::puts("");
}

// Regenerate the same window with permuted parent order. Compare drier
// seed heads with moisture-seeking reeds' neighbours on this actual bed.
static void Ecology(const PrecisionStand& s,const Group& all)
{
    const std::span<const Plant> prior{all.data(),237};
    WalkRoots roots(true);
    while (!roots.Ready()) assert(roots.Scan(s,101));
    Edits edits;
    std::vector<Prospect> proposals;
    double wet=0.,dry=0.;
    int sedges=0,heads=0;
    for (int n=0;n<DriftCells;++n)
    {
        const int cell=(7*n+13)%DriftCells;
        const int i=7+cell%5,j=cell/5-2;
        const auto r=WalkTile(s.Field,2*(i/2)+(j>=0 ? 1 : 0));
        Bank channel;
        assert(IndexBank(r,s,channel));
        WalkMasks<Edits> masks{roots,channel,edits};
        WalkFloor<PrecisionStand,Edits> land{{s,masks}};
        assert(SurveyDrift(i,j,s.Field,land,prior,{},proposals)==Status::Ready);
        for (size_t k=237;k<all.size();++k)
        {
            const auto& p=all[k];
            if (p.Id>>8!=DriftKey(i,j,0)>>8) continue;
            const auto site=land.Read(p.X,p.Y);
            assert(site.Valid() && MeadowOpening(site)>0.);
            if (p.Kind==Herb::Sedge) {++sedges;wet+=MeadowMoisture(site);}
            if (p.Kind==Herb::Yarrow || p.Kind==Herb::Oat) {++heads;dry+=MeadowMoisture(site);}
        }
    }
    Group replay(prior.begin(),prior.end());
    std::array<int,31> counts{};
    for (int k=0;k<31;++k) counts[k]=s.Plants[k].Num();
    const auto finish=[&](auto& members,Group& result,int limit){
        DriftThinning work;
        Status state;
        do
        {
            const auto at=work.First;
            state=work.Advance(members,edits,result,counts,limit);
            assert(work.First-at<=24);
        } while (state==Status::Pending);
        assert(state==Status::Ready || work.Reason==DriftStop::Capacity);
        return work.Reason;
    };
    assert(finish(proposals,replay,WalkLimit)==DriftStop::None && replay==all);
    Group full;
    assert(finish(proposals,full,0)==DriftStop::Capacity && full.empty());
    assert(sedges && heads && wet/sedges>dry/heads);
    std::printf("proxy_moisture sedge=%.4f oat_yarrow=%.4f proposals=%zu\n",wet/sedges,dry/heads,proposals.size());

    // At a simulated loss of all meadow walk plants, reserve the removed
    // roots just as the plan does. Every later member must remain identical.
    Group cleared;
    std::vector<Prospect> second;
    for (int cell=0;cell<DriftCells;++cell)
    {
        const int i=7+cell%5,j=cell/5-2;
        Bank channel;
        assert(IndexBank(WalkTile(s.Field,2*(i/2)+(j>=0)),s,channel));
        WalkMasks<Edits> masks{roots,channel,edits};
        WalkFloor<PrecisionStand,Edits> land{{s,masks}};
        assert(SurveyDrift(i,j,s.Field,land,{},prior,second)==Status::Ready);
    }
    assert(finish(second,cleared,WalkLimit)==DriftStop::None);
    assert(std::equal(cleared.begin(),cleared.end(),all.begin()+237,all.end()));
}

int main(int argc,char**)
{
    PrecisionStand s;
    s.SampleGround=s.StockShade=true;
    const auto old=Plan(s,true,false);
    assert(Digest(old,true)==0xcca16c112f5ccec7ull);
    const auto all=Plan(s,true,true);
    assert(all.size()==296 && Digest(all,false)==0x8a792f54428d106eull);
    assert(Digest(all,true)==0x1dc77b6e7bd2fd0dull && std::equal(old.begin(),old.end(),all.begin()));
    Inspect(s,all,argc>1);
    Ecology(s,all);
    const auto noFord=Plan(s,false,true);
    assert(Digest(noFord,false)==0x33949a0facb6637full && Digest(noFord,true)==0x33681aa4314cda80ull);
    assert(std::equal(old.begin(),old.begin()+216,noFord.begin()));
    assert(std::equal(all.begin()+237,all.end(),noFord.begin()+216,noFord.end()));
    for (auto& group:s.Plants) std::reverse(group.begin(),group.end());
    assert(Plan(s,true,true)==all);
    auto reduced=all;
    reduced.erase(reduced.begin()+237);
    assert(Plan(s,true,true,all[237].Id)==reduced);
    reduced=all;
    reduced.erase(reduced.begin()+215);
    assert(Plan(s,true,true,all[215].Id)==reduced);
    assert(Plan(s,true,true,0,1).empty());
    assert(Plan(s,true,true,0,2)==old);
    std::puts("PASS");
}
