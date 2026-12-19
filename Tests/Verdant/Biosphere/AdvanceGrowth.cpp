#include "InitialFloor.h"
#include "Verdant/Biosphere/AdvanceGrowth.h"
#include <fstream>
#include <iomanip>
#include <set>

using Outcome=std::vector<W::Bud>;
static Outcome Study(const InitialFloor& s,const W::World& w,unsigned budget,const char* path)
{
    W::Canopy canopy;
    W::Regeneration prior;
    W::Thicket shrubs;
    W::AdvanceGrowth young;
    constexpr std::uint64_t token=981;
    auto trees=s.Parents;
    auto retained=s.Prior;
    if (!path)
    {
        std::shuffle(trees.begin(),trees.end(),std::mt19937(11));
        std::shuffle(retained.begin(),retained.end(),std::mt19937(43));
    }
    for (const auto& t:trees) assert(canopy.Add(t));
    assert(canopy.Freeze(w) && prior.Begin(canopy,w,token,retained.size()));
    for (const auto& p:retained) assert(prior.Keep(p.X,p.Y,p.R));
    while (!prior.Ready()) assert(prior.Step(canopy,w,token,32));
    assert(shrubs.Begin(canopy,w,token,prior));
    W::AdvanceGrowth absent;
    assert(!absent.Begin(canopy,w,token,prior,shrubs));
    while (!shrubs.Ready()) assert(shrubs.Step(canopy,w,token,prior,16));
    const auto first=*prior.Resolve(canopy,w,token);
    const auto second=*shrubs.Resolve(canopy,w,token,prior);
    const Outcome saved(first.begin(),first.end()),savedBrush(second.begin(),second.end());
    double peak=0.;
    const auto begin=Clock::now();
    assert(young.Begin(canopy,w,token,prior,shrubs));
    assert(!young.Resolve(canopy,w,token,prior,shrubs));
    int steps=0;
    while (!young.Ready())
    {
        const auto start=Clock::now();
        assert(young.Step(canopy,w,token,prior,shrubs,budget));
        peak=std::max(peak,Milliseconds(start));
        ++steps;
    }
    const auto offered=young.Resolve(canopy,w,token,prior,shrubs);
    const double elapsed=Milliseconds(begin);
    assert(offered && !offered->empty() && offered->size()<=3*trees.size());
    assert(!young.Resolve(canopy,w,token+1,prior,shrubs));
    assert(!young.Resolve(canopy,w,token,prior,W::Thicket{}));
    assert(std::ranges::equal(saved,*prior.Resolve(canopy,w,token)));
    assert(std::ranges::equal(savedBrush,*shrubs.Resolve(canopy,w,token,prior)));
    if (!path)
    {
        Outcome copy(offered->begin(),offered->end());
        assert(!young.Step(canopy,w,token+1,prior,shrubs,budget));
        assert(!young.Resolve(canopy,w,token,prior,shrubs));
        return copy;
    }

    std::set<std::uint64_t> used,parents;
    for (const auto& t:trees)
    {
        parents.insert(t.Id);
        retained.push_back({t.X,t.Y,std::max(.32,Art::Find(t.Form)->RootM*t.Scale)});
    }
    for (const auto& b:first)
    {
        assert(used.insert(b.Id).second);
        retained.push_back({b.X,b.Y,b.RadiusM+.025});
    }
    for (const auto& b:second)
    {
        assert(used.insert(b.Id).second);
        retained.push_back({b.X,b.Y,b.RadiusM+.075});
    }
    std::ofstream csv(path);
    csv<<std::setprecision(17)<<"Id,Parent,Code,X,Y,Z,Yaw,Size,East,North,Radius,Sun,Moisture\n";
    std::map<std::uint64_t,unsigned> family;
    int counts[4]={};
    double sun[4]={},wet[4]={};
    std::uint64_t hash=14695981039346656037ull;
    double route=1.e5,closest=1.e5;
    int seams=0,n=0;
    for (const auto& b:*offered)
    {
        assert(parents.contains(b.Parent) && used.insert(b.Id).second && (b.Id&3)<3);
        const auto* art=Verdant::Arbor::Juvenile::Find(b.Code);
        assert(art && b.StemClass==1 && b.RadiusM==art->TiltedRadiusM*b.Size &&
               b.SupportM==art->RootM*b.Size && b.RadiusM<=.725);
        for (const auto& p:retained)
        {
            const double dx=b.X-p.X,dy=b.Y-p.Y;
            if (std::abs(dx)>5. || std::abs(dy)>5.) continue;
            const double gap=std::hypot(dx,dy)-b.RadiusM-p.R;
            assert(gap>=.055-1.e-9);
            closest=std::min(closest,gap);
        }
        retained.push_back({b.X,b.Y,b.RadiusM+.055});
        const double z=s.Ground(b.X,b.Y);
        if (!s.Clear(b.X,b.Y,b.RadiusM) || s.Floodplain(b.X,b.Y,z) ||
            z<=1.2+b.MaxGrade*b.SupportM*1.415+b.ReliefM) continue;
        const auto fit=W::DryContact(w,b,z,true);
        if (!fit) continue;
        assert(!W::DryContact(w,b,z,false));
        const auto site=*w.At(b.X,b.Y);
        const auto floor=*canopy.At(w,b.X,b.Y);
        const auto k=b.Code-441;
        ++n;
        ++counts[k];
        ++family[b.Parent];
        sun[k]+=floor.Sun;
        wet[k]+=site.Moisture;
        hash=((hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
        const double gap=std::hypot(b.X-std::clamp(b.X,0.,68.),b.Y)-b.RadiusM;
        assert(gap>3.55 && std::hypot(b.X,b.Y)-b.RadiusM>std::sqrt(45.));
        route=std::min(route,gap);
        seams+=std::floor((b.X-b.RadiusM)/12.)!=std::floor((b.X+b.RadiusM)/12.) ||
               std::floor((b.Y-b.RadiusM)/12.)!=std::floor((b.Y+b.RadiusM)/12.);
        csv<<b.Id<<','<<b.Parent<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<z<<','<<b.Yaw<<','<<b.Size<<','
           <<fit->East<<','<<fit->North<<','<<b.RadiusM<<','<<floor.Sun<<','<<site.Moisture<<'\n';
    }
    csv.close();
    assert(csv && n>0);
    const auto clusters=std::ranges::count_if(family,[](auto& pair){return pair.second>1;});
    std::printf("accepted=%d/%zu digest=%016llx families=%zu multiple=%lld seams=%d closest=%.5f route=%.4f\n",
                n,offered->size(),hash,family.size(),static_cast<long long>(clusters),seams,closest,route);
    for (int k: {0,2})
    {
        assert(counts[k]>0 && counts[k+1]>0);
        assert(sun[k]/counts[k]>sun[k+1]/counts[k+1]);
    }
    assert(clusters>0 && seams>0);
    for (int k=0;k<4;++k) std::printf(" %d=%d sun=%.3f wet=%.3f",441+k,counts[k],
        sun[k]/counts[k],wet[k]/counts[k]);
    std::printf("\nsteps=%d work=%.4f peak=%.4f bytes=%zu\n",steps,elapsed,peak,young.Bytes());
    return Outcome(offered->begin(),offered->end());
}

static void Replay(const W::World& w,const char* dest)
{
    InitialFloor s(w,true);
    const auto first=Study(s,w,16,dest);
    assert(first==Study(s,w,1,nullptr));
}

int main()
{
    Replay(V::Drumlins::Generate({204,512.,84.}),"DrumYoung.csv");
    Replay(V::Corries::Generate({232,512.,84.}),"CorriesYoung.csv");
}
