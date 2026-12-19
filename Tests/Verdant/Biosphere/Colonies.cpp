#include "InitialFloor.h"
#include "Verdant/Biosphere/Regeneration.h"
#include <fstream>
#include <iomanip>
#include <set>
#include <numeric>

template<class Layer=W::Colonies>
static void Prove(const W::World& w,bool vale=false,const char* dest=nullptr)
{
    InitialFloor s(w,vale);
    W::Canopy canopy,reordered;
    Layer plan,replay;
    constexpr std::uint64_t token=1009;
    for (const auto& p:s.Parents) assert(canopy.Add(p));
    assert(canopy.Freeze(w));
    const auto start=Clock::now();
    assert(plan.Begin(canopy,w,token,s.Prior.size()));
    for (const auto& p:s.Prior) assert(plan.Keep(p.X,p.Y,p.R));
    const double indexMs=Milliseconds(start);
    assert(!plan.Resolve(canopy,w,token));
    std::vector<double> steps;
    while (!plan.Ready())
    {
        const auto tick=Clock::now();
        assert(plan.Step(canopy,w,token,16));
        steps.push_back(Milliseconds(tick));
    }
    const auto resolved=plan.Resolve(canopy,w,token);
    assert(resolved && !plan.Resolve(canopy,w,token+1));
    const auto rows=*resolved;
    assert(rows.size()<=s.Parents.size()*Layer::PerParent);
    if (vale)
    {
        W::Colonies original;
        assert(original.Begin(canopy,w,token,s.Prior.size()));
        for (const auto& p:s.Prior) assert(original.Keep(p.X,p.Y,p.R));
        while (!original.Ready()) assert(original.Step(canopy,w,token,13));
        const auto prefix=original.Resolve(canopy,w,token);
        assert(prefix && prefix->size()<rows.size() && std::ranges::equal(*prefix,rows.first(prefix->size())));
        std::printf("base=%zu extra=%zu ",prefix->size(),rows.size()-prefix->size());
    }
    std::sort(steps.begin(),steps.end());
    std::printf("proposals=%zu index=%.4fms plan=%.4fms steps=%zu p95=%.4fms peak=%.4fms bytes=%zu\n",
        rows.size(),indexMs,std::accumulate(steps.begin(),steps.end(),0.),steps.size(),
        steps[steps.size()*95/100],steps.back(),plan.Bytes());
    std::mt19937 rng(109);
    std::shuffle(s.Parents.begin(),s.Parents.end(),rng);
    for (const auto& p:s.Parents) assert(reordered.Add(p));
    assert(reordered.Freeze(w));
    std::shuffle(s.Prior.begin(),s.Prior.end(),rng);
    assert(replay.Begin(reordered,w,token+1,s.Prior.size()));
    for (const auto& p:s.Prior) assert(replay.Keep(p.X,p.Y,p.R));
    while (!replay.Ready()) assert(replay.Step(reordered,w,token+1,1+rng()%31));
    const auto other=replay.Resolve(reordered,w,token+1);
    assert(other && std::ranges::equal(rows,*other));
    Layer missing,aborted;
    assert(missing.Begin(canopy,w,token,2) && missing.Keep(0.,0.,.5) && !missing.Step(canopy,w,token,8));
    assert(!aborted.Begin(canopy,w,token,W::Colonies::MaxPrior+1));
    Layer stale;
    assert(stale.Begin(canopy,w,token,0) && !stale.Step(canopy,w,token+1,1));
    // Independent sweep on X, not the production four-metre buckets.
    // Include every original grant and root, even for disjoint groups.
    std::multimap<double,StockFixture::Rock> discs;
    std::map<std::uint64_t,unsigned> species;
    W::Canopy revised;
    for (const auto& disk:s.Prior) discs.emplace(disk.X,disk);
    for (auto tree:s.Parents)
    {
        const auto r=std::max(.32,Art::Find(tree.Form)->RootM*tree.Scale);
        discs.emplace(tree.X,StockFixture::Rock{tree.X,tree.Y,r});
        species.emplace(tree.Id,tree.Form/100);
        if (tree.Id==s.Parents[0].Id) tree.Scale=tree.Scale==1. ? .95 : 1.;
        assert(revised.Add(tree));
    }
    assert(revised.Freeze(w) && !plan.Resolve(revised,w,token));
    int crossing=0;
    for (const auto& p:rows)
    {
        const auto group=species.at(p.Parent);
        if (p.Code==401 || p.Code==402 || p.Code==407 || p.Code==410) assert(group==2);
        if (p.Code==403 || p.Code==404 || p.Code==409) assert(group==3);
        if (p.Code==405 || p.Code==406 || p.Code==408) assert(group==1);
        if (p.Code==412) assert(group==2);
        if (p.Code==413) assert(group==3);
        if (p.Code==414) assert(group==1);
        const auto radius=p.RadiusM+.025;
        for (auto it=discs.lower_bound(p.X-4.);it!=discs.end() && it->first<=p.X+4.;++it)
        {
            const auto& d=it->second;
            assert(std::hypot(d.X-p.X,d.Y-p.Y)>=d.R+radius-1.e-10);
        }
        crossing+=std::floor((p.X-radius)/12.)!=std::floor((p.X+radius)/12.);
        discs.emplace(p.X,StockFixture::Rock{p.X,p.Y,radius});
    }
    assert(crossing>0);
    std::printf("seam_footprints=%d ",crossing);
    std::map<unsigned,int> forms;
    int wet=0,relief=0,rocks=0,near=0,outside=0,stands=0;
    std::uint64_t hash=14695981039346656037ull;
    std::set<std::uint64_t> ids;
    std::vector<W::Bud> accepted;
    const auto phase=Clock::now();
    for (const auto& p:rows)
    {
        if (!s.Clear(p.X,p.Y,p.RadiusM,false)){++rocks;continue;}
        const double z=s.Ground(p.X,p.Y);
        if (s.Floodplain(p.X,p.Y,z) || !s.Clear(p.X,p.Y,p.RadiusM)){++wet;continue;}
        const auto fit=W::DryContact(w,p,z,true);
        if (!fit){++relief;continue;}
        accepted.push_back(p);
    }
    const double screening=Milliseconds(phase);
    std::ofstream poses;
    if (dest)
    {
        poses.open(dest);
        assert(poses);
        poses<<std::setprecision(17)<<"Id,Parent,Code,X,Y,Z,Yaw,Size,East,North,Radius,Support,Residual\n";
    }
    for (const auto& p:accepted)
    {
        const double z=s.Ground(p.X,p.Y);
        const auto fit=W::DryContact(w,p,z,true);
        assert(fit && !W::DryContact(w,p,z+.05,true) && !W::DryContact(w,p,z,false));
        if (dest) poses<<p.Id<<','<<p.Parent<<','<<p.Code<<','<<p.X<<','<<p.Y<<','<<z<<','<<p.Yaw<<','
            <<p.Size<<','<<fit->East<<','<<fit->North<<','<<p.RadiusM<<','<<p.SupportM<<','<<fit->Residual<<'\n';
        for (int j=-4;j<=4;++j) for (int i=-4;i<=4;++i)
        {
            const double u=.25*i*p.SupportM,v=.25*j*p.SupportM;
            const double gap=s.Ground(p.X+u,p.Y+v)-fit->Z-u*fit->East-v*fit->North;
            assert(std::abs(gap)<=fit->Residual+1.e-8);
        }
        assert(ids.insert(p.Id).second && p.Parent!=p.Id);
        assert(p.X*p.X+p.Y*p.Y>9.);
        assert(p.X<0. || p.X>68. || std::abs(p.Y)>=1.06+p.RadiusM);
        hash=((hash^p.Id)*1099511628211ull^p.Code)*1099511628211ull;
        ++forms[p.Code];
        near+=p.X>=0. && p.X<68. && std::abs(p.Y)<12.;
        outside+=p.X<0. || p.X>=144. || std::abs(p.Y)>=48.;
        stands+=p.Code>=500;
    }
    if (vale) assert(forms[411] && forms[412] && forms[413] && forms[414]);
    if (dest){poses.close();assert(poses);}
    assert(!accepted.empty() && outside && stands && forms.size()>=12);
    std::printf("accepted=%zu ids=%016llx low=%d near=%d outside=%d rejected=%d/%d/%d screen=%.2fms\n",
        accepted.size(),hash,stands,near,outside,wet,rocks,relief,screening);
    for (const auto& [code,count]:forms) std::printf(" %u=%d",code,count);
    std::printf("\n");
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field field{204,512.,84.};
    Prove(V::Drumlins::Generate(field));
    Prove(V::Crags::Generate(field));
    Prove(V::Spurs::Generate(field));
    Prove<W::Regeneration>(V::Drumlins::Generate(field),true,"Drumlins.csv");
    Prove<W::Regeneration>(V::Crags::Generate(field),true,"Crags.csv");
    Prove<W::Regeneration>(V::Spurs::Generate(field),true,"Spurs.csv");
}
