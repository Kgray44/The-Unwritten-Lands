#include "PrecisionStand.h"
#include "BankDepth.h"
#include "Stations.h"
#include <chrono>

using Group=std::vector<Plant>;
using Clock=std::chrono::steady_clock;
struct Masks:StockMasks
{
    Key Cut=0;
    bool Active=true;
    bool Current() const {return Active;}
    std::optional<bool> Removed(Key id) const {return Cut==id;}
};

static Group Run(PrecisionStand& s,DuneHalo halo,int fault=0,Key cut=0)
{
    WalkPlan plan(true,true);
    Masks edits;
    edits.Cut=cut;
    if (fault==1) ++halo.Sum;
    assert(plan.EnableEdge(halo));
    int steps=0,n=0;
    double total=0.,peak=0.;
    while (plan.State()!=WalkStage::Ready && plan.State()!=WalkStage::Rejected)
    {
        assert(++steps<240 && !plan.Mix(16));
        const bool edge=plan.InEdge();
        if (edge && fault==3 && plan.State()==WalkStage::Thin) edits.Active=false;
        const auto start=Clock::now();
        plan.Advance(s,edits,[&](const Plant& p){
            return !(fault==2 && edge && plan.Checked()==plan.Count()-1) && p.Id!=0;
        });
        if (edge)
        {
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            total+=ms;
            peak=std::max(peak,ms);
            ++n;
        }
    }
    Group out;
    const bool ok=plan.OfferAll(s,edits,[&](const Plant& p){out.push_back(p);});
    if (fault==3) {assert(!ok && !plan.Mix(16) && out.empty());return out;}
    assert(ok && !plan.WithheldDrifts() && plan.BankCount()==21 && plan.MeadowCount()==59);
    assert(plan.EdgeFailure()==(fault==1 ? DriftStop::Coverage : fault==2 ? DriftStop::Validation : DriftStop::None));
    assert(plan.Checked()==int(out.size()) && int(out.size())==296+plan.EdgeCount());
    Key ids=14695981039346656037ull,full=ids;
    std::array<HerbMix,2> mix{};
    for (int k=0;k<int(out.size());++k)
    {
        const auto& p=out[k];
        ids=(ids^p.Id)*1099511628211ull;
        full=PlacementDigest(full,p);
        if (k==295) assert(ids==0x8a792f54428d106eull && full==0x1dc77b6e7bd2fd0dull);
        if (k>=296) ++mix[p.Y>=0.].Counts[int(p.Kind)];
    }
    for (int k=0;k<2;++k)
    {
        const auto* m=plan.Mix(16+k);
        if (fault) assert(!m);
        else assert(m && m->Revision==1 && m->Counts==mix[k].Counts);
    }
    std::printf("retained=%d halo=%d/%016llx added=%d ids=%016llx full=%016llx steps=%d edge_ms=%.4f peak_ms=%.4f bytes=%zu\n",
        plan.Indexed(),halo.Count,halo.Sum,plan.EdgeCount(),ids,full,n,total,peak,plan.Bytes());
    return out;
}

int main()
{
    PrecisionStand s;
    s.StockShade=s.SampleGround=true;
    WalkRoots roots(true);
    roots.EnableEdge();
    while (!roots.Ready()) assert(roots.Scan(s,83));
    const auto halo=roots.EdgeMask();
    assert(halo==ValleyHalo);
    const auto all=Run(s,halo);
    assert(all.size()==312);
    std::array<int,4> belts{};
    double path=100.,retained=100.,gap=100.;
    for (size_t i=296;i<all.size();++i)
    {
        const auto& p=all[i];
        assert(EdgeSpace(p.X,p.Y,p.Space) && !s.OnStone(p.X,p.Y,p.Space));
        const auto dry=[&](double x,double y){
            const auto z=s.Ground(x,y);
            // At these fixed interior probes, evaluate derivatives on
            // the actual bed face without spanning a diagonal.
            constexpr double d=1.e-6;
            const double grade=std::hypot(s.Ground(x+d,y)-z,s.Ground(x,y+d)-z)/d;
            assert(std::abs(grade-std::hypot(z-s.Ground(x-d,y),z-s.Ground(x,y-d))/d)<1.e-6);
            return EdgeSoil(Coast::FootSurfaceAt(s.Field,7,x,y,z,grade),z) && !Submerged(s,x,y,0.) && !Submerged(s,x,y,1.);
        };
        assert(dry(p.X,p.Y) && Rim(p,dry));
        ++belts.at(int((p.X-72.)/3.));
        path=std::min(path,std::abs(p.Y)-p.Space);
        for (int k=5;k<31;++k)
        for (const auto& t:s.Plants[k])
        {
            const double r=RetainedRadius(k,t.Scale.GetAbs());
            if (r>0.) retained=std::min(retained,std::hypot(t.Location.X*.01-p.X,t.Location.Y*.01-p.Y)-p.Space-r);
        }
        for (size_t j=0;j<i;++j)
        {
            const auto& q=all[j];
            assert(q.Id!=p.Id);
            gap=std::min(gap,std::hypot(q.X-p.X,q.Y-p.Y)-p.Space-q.Space);
        }
        std::printf("root,edge,%016llx,%s,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            p.Id,Library[int(p.Kind)].Name,p.X,p.Y,p.Z,p.East,p.North,p.YawDegrees,p.Scale,p.Height,p.Space);
    }
    std::printf("belts=%d,%d,%d,%d path=%.4f stock=%.5f gap=%.5f\n",belts[0],belts[1],belts[2],belts[3],path,retained,gap);
    assert(retained>=0. && gap>=0. && path>=3. && all.size()>296);
    const Group prior(all.begin(),all.begin()+296);
    std::vector<Prospect> proposals;
    Masks edits;
    for (int k=EdgeCells-1;k>=0;--k)
    {
        const int i=18+k%3,j=k/3-3;
        Bank channel;
        assert(IndexBank(EdgeTile(s.Field,int(j>=0)),s,channel));
        WalkMasks<Masks> masks{roots,channel,edits};
        WalkFloor<PrecisionStand,Masks> land{{s,masks}};
        assert(SurveyEdge(i,j,s.Field,land,prior,{},proposals)==Status::Ready);
    }
    Group reversed=prior;
    DriftThinning thin;
    while (thin.Advance(proposals,edits,reversed,{},WalkLimit)==Status::Pending) {}
    assert(reversed==all);
    assert(Run(s,halo,1)==prior && Run(s,halo,2)==prior && Run(s,halo,3).empty());
    reversed.erase(reversed.begin()+296);
    assert(Run(s,halo,0,all.at(296).Id)==reversed);
    s.Plants[23].Add({{9000.,0.,0.},{0.,0.,0.}});
    assert(Run(s,halo,1)==prior);
}
