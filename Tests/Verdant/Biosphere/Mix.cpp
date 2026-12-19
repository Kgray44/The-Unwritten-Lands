// Detached consumer test. WildMosaic.h at Living Wilds 55536e75.
#include "InitialFloor.h"
#include "Verdant/Biosphere/GroundMix.h"
#include "Wildlife/WildMosaic.h"
#include <fstream>
#include <sstream>
#include <numeric>

int main()
{
    using H=Mosaic::Herb;
    using Mix=W::GroundMix;
    const auto w=V::Drumlins::Generate({204,512.,84.});
    InitialFloor control(w),trial(w,true);
    assert(control.Roots117.size()==17122 && control.Roots117==trial.Roots117);
    W::Canopy canopy;
    for (const auto& p:trial.Parents) assert(canopy.Add(p));
    assert(canopy.Freeze(w));

    // Only post-screening poses from Colonies.cpp. Read the signed
    // receipt, never a viewer's loaded or culled instance buffer.
    std::ifstream input("Drumlins.csv");
    std::string line;
    assert(std::getline(input,line));
    std::vector<W::Bud> layer;
    std::uint64_t hash=14695981039346656037ull;
    while (std::getline(input,line))
    {
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line);
        W::Bud p{};
        assert(row>>p.Id>>p.Parent>>p.Code>>p.X>>p.Y);
        hash=((hash^p.Id)*1099511628211ull^p.Code)*1099511628211ull;
        layer.push_back(p);
    }
    assert(layer.size()==7396 && hash==0xf34bbd3f3cd90e35ull);
    const auto add=[](Mix& mix,const auto& p){return mix.Root(p.I,p.J,p.K,p.X,p.Y,p.Kind);};
    auto& roots=trial.Roots117;
    const auto n=roots.size()+layer.size();
    const auto start=Clock::now();
    Mix first;
    assert(first.Begin(canopy,w,91,n));
    for (const auto& p:roots) assert(add(first,p));
    for (const auto& p:layer) assert(first.Accepted(p));
    assert(!first.At(canopy,w,91,0.,0.) && first.Finish(canopy,w,91));
    const auto ms=Milliseconds(start);
    assert(!first.At(canopy,w,92,0.,0.) && !first.At(canopy,w,91,512.,0.));
    Mix second;
    std::mt19937 rng(1166);
    std::shuffle(roots.begin(),roots.end(),rng);
    std::shuffle(layer.begin(),layer.end(),rng);
    assert(second.Begin(canopy,w,92,n));
    for (const auto& p:layer) assert(second.Accepted(p));
    for (const auto& p:roots) assert(add(second,p));
    assert(second.Finish(canopy,w,92));

    Mix removed,partial,dup,unknown;
    const auto cut=std::find_if(roots.begin(),roots.end(),[](const auto& p){return p.Kind==H::Bilberry;});
    assert(cut!=roots.end());
    assert(removed.Begin(canopy,w,93,n-1));
    for (auto it=roots.begin();it!=roots.end();++it) if (it!=cut) assert(add(removed,*it));
    for (const auto& p:layer) assert(removed.Accepted(p));
    assert(removed.Finish(canopy,w,93));
    assert(partial.Begin(canopy,w,94,n) && !partial.Finish(canopy,w,94));
    assert(!partial.At(canopy,w,94,0.,0.));
    assert(dup.Begin(canopy,w,95,2) && add(dup,*cut) && !add(dup,*cut));
    auto bad=layer.front();
    bad.Code=0;
    assert(unknown.Begin(canopy,w,96,1) && !unknown.Accepted(bad));
    int sites=0,empty=0,changed=0,edible=0,graze=0,browse=0;
    unsigned total=0;
    for (int j=-43;j<=42;++j)
    for (int i=-43;i<=42;++i)
    {
        const double x=12.*i+6.,y=12.*j+6.;
        const auto a=first.At(canopy,w,91,x,y);
        const auto b=second.At(canopy,w,92,x,y);
        const auto c=removed.At(canopy,w,93,x,y);
        assert(a && b && c && a->Counts==b->Counts);
        const auto count=std::accumulate(a->Counts.begin(),a->Counts.end(),0u);
        const auto food=Wilds::AcceptedForage(*a);
        assert(food);
        const double amount=food->Flowers+food->Graze+food->Fruit+food->Browse+food->Reed;
        assert(amount>=0. && amount<=1.+1.e-9);
        if (!count) assert(amount==0.);
        if (a->Counts!=c->Counts)
        {
            assert(std::floor(cut->X/12.)==i && std::floor(cut->Y/12.)==j);
            assert(a->Counts[int(H::Bilberry)]==1+c->Counts[int(H::Bilberry)]);
            ++changed;
        }
        if (w.At(x,y)->ElevationM>0.)
        {
            ++sites;
            empty+=count==0;
            edible+=amount>0.;
            graze+=food->Graze>0.;
            browse+=food->Browse>0.;
        }
        total+=count;
    }
    assert(total==n && changed==1 && empty && graze && browse);
    Mix boundary;
    assert(boundary.Begin(canopy,w,97,3));
    assert(boundary.Root(-1,-1,0,-.001,-12.,H::Oat) && boundary.Root(-1,-1,1,0.,-12.,H::Bilberry));
    W::Bud sedge{};
    sedge.Id=(std::uint64_t(204)<<32)|0xb2000030u;
    sedge.Code=516;
    sedge.X=-12.;
    sedge.Y=-12.;
    assert(boundary.Accepted(sedge) && boundary.Finish(canopy,w,97));
    assert(Wilds::AcceptedForage(*boundary.At(canopy,w,97,-12.,-12.))->Reed==.5);
    assert(Wilds::AcceptedForage(*boundary.At(canopy,w,97,0.,-12.))->Fruit==1.);
    std::printf("mix=1 total=%u land_tiles=%d empty=%d food=%d graze=%d browse=%d changed=%d "
                "ms=%.4f bytes=%zu\n",total,sites,empty,edible,graze,browse,changed,ms,first.Bytes());
}
