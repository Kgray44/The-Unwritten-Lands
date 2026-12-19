// Read-only example, Core 3e0b5808 plus Arbor b9248fbb or 2043dde5.
// This test supplies owner math and synthetic permissions. No UE writer.
#include "InitialFloor.h"
#include "Verdant/Biosphere/BankRead.h"
#include "Verdant/Biosphere/Thicket.h"
#include "Verdant/Terra/CorriesFloor.h"
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4505) // Unused standalone checks in Terra's UplandsFixture.
#endif
#include "../Terra/BankMesh.inl"
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#include <memory>
#include <set>

namespace
{
namespace Bank=W::FreshBank;
using Rows=std::map<std::uint64_t,W::Bud>;

void Check(W::World w,bool refine)
{
    TerrainCheck::River channel(w);
    T::CorriesJob<Vec> job;
    if (refine)
    {
        job.Input={{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,T::Revision,1,1,1,0,1,8,.99183330},1,1,0};
        job.Selected=job.Input.Base;
        job.Selected.Layout=0x8d90676au;
        job.Tiles.push_back({-4,-4,1});
        for(int y=-1;y<=1;++y) for(int x=0;x<=2;++x) job.Tiles.push_back({x,y,y==0 && x<2 ? 1 : 2});
        job.Boxes.emplace();
        job.Rights={{true,true,true},true,true,true};
        assert(job.Capture(w,channel.Course,channel.Budget));
    }
    channel.Stock(w);
    if (refine)
    {
        const Mesh m(w,channel);
        assert(job.Stage(w,channel.Course,m.Faces,m.P));
        w.TrialFloor=job.Ready;
        std::printf("coarse+refined %08x\n",job.Ready->Stats().Shape);
    }
    const auto owner=std::make_unique<InitialFloor>(w,true);
    const auto& s=*owner;
    W::Canopy canopy;
    W::Regeneration prior;
    W::Thicket brush;
    constexpr std::uint64_t token=342;
    std::multimap<double,StockFixture::Rock> held;
    const auto reserve=[&](double x,double y,double r){
        assert(r>0. && r<=3.);
        held.emplace(x,StockFixture::Rock{x,y,r});
    };
    for (const auto& t:s.Parents)
    {
        assert(canopy.Add(t));
        reserve(t.X,t.Y,std::max(.32,Art::Find(t.Form)->RootM*t.Scale));
    }
    assert(canopy.Freeze(w) && prior.Begin(canopy,w,token,s.Prior.size()));
    for (const auto& p:s.Prior)
    {
        reserve(p.X,p.Y,p.R);
        assert(prior.Keep(p.X,p.Y,p.R));
    }
    while (!prior.Ready()) assert(prior.Step(canopy,w,token,16));
    assert(brush.Begin(canopy,w,token,prior));
    while (!brush.Ready()) assert(brush.Step(canopy,w,token,prior,16));
    const auto small=prior.Resolve(canopy,w,token);
    const auto shrubs=brush.Resolve(canopy,w,token,prior);
    assert(small && shrubs);
    for (const auto& b:*small) reserve(b.X,b.Y,b.RadiusM+.075);
    for (const auto& b:*shrubs) reserve(b.X,b.Y,b.RadiusM+.075);

    const auto read=[&](int i,int j)->std::optional<Bank::Node>{
        const auto it=channel.Nodes.find({i,j});
        // This map is complete. There is no fitted triangle outside it.
        if (it==channel.Nodes.end()) return Bank::Node{};
        const auto& v=it->second;
        return Bank::Packed(float((v.Bed+v.Depth)*100.),float(v.Depth*100.),v.Gravel,v.Wet,
                            s.Base(.25*i,.25*j)<.69);
    };
    const auto clear=[&](double x,double y,double r)->std::optional<bool>{
        assert(r>0. && r+.04<1.);
        if (!s.Clear(x,y,r,false) || s.Floodplain(x,y,s.Ground(x,y))) return false;
        for (auto it=held.lower_bound(x-4.);it!=held.end() && it->first<=x+4.;++it)
        {
            const auto& p=it->second;
            if (std::hypot(p.X-x,p.Y-y)<p.R+r+.04) return false;
        }
        return true;
    };
    const auto run=[&](unsigned units){
        Bank::Reader reader;
        const auto begin=Clock::now();
        assert(reader.Capture(w,token,channel.Course,channel.Mouth));
        assert(!reader.Count(w,canopy,token));
        double peak=0.;
        while (!reader.Ready())
        {
            const auto step=Clock::now();
            assert(reader.Step(w,canopy,token,units,read,clear));
            peak=std::max(peak,Milliseconds(step));
        }
        const auto work=Milliseconds(begin);
        const auto n=reader.Count(w,canopy,token);
        assert(n && *n && !reader.Get(w,canopy,token,*n) && !reader.Get(w,canopy,token+1,0));
        if (refine)
        {
            w.TrialFloor.reset();
            assert(!reader.Count(w,canopy,token));
            w.TrialFloor=job.Ready;
        }
        Rows rows;
        std::array<int,4> counts{};
        std::array<double,4> above{};
        std::uint64_t hash=14695981039346656037ull;
        double maxResidual=0.;
        for (std::size_t k=0;k<*n;++k)
        {
            const auto offer=reader.Get(w,canopy,token,k);
            assert(offer);
            const auto& b=offer->Plant;
            const auto* art=Verdant::Arbor::Wetland::Find(b.Code);
            assert(art && b.StemClass==art->StemClass && b.RadiusM==art->TiltedRadiusM*b.Size);
            assert(std::abs(offer->Plane.Z-s.Ground(b.X,b.Y))<1.e-6);
            assert(Bank::Seat(read,b.X,b.Y,*art,b.Size)==offer->Plane && clear(b.X,b.Y,b.RadiusM).value());
            for (double rain:{0.,1.})
            {
                assert(Submerged(s,offer->WitnessX,offer->WitnessY,rain));
                assert(!Submerged(s,b.X,b.Y,rain));
            }
            for (const auto& other:rows)
            {
                const auto& p=other.second;
                assert(std::hypot(p.X-b.X,p.Y-b.Y)>=p.RadiusM+b.RadiusM+.06);
            }
            assert(rows.emplace(b.Id,b).second);
            hash=((hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
            ++counts[b.Code-431];
            above[b.Code-431]+=offer->AboveM;
            maxResidual=std::max(maxResidual,offer->Plane.Residual);
        }
        assert(hash==(w.Field.Seed==204 ? 0xe8da53083ae0e35dull : 0xa18b9dc98e27b408ull));
        assert(counts[0] && counts[2] && counts[3]);
        assert(above[3]/counts[3]>std::max(above[0]/counts[0],above[2]/counts[2]));
        if (units==4)
        {
            std::printf("bank rows=%zu hash=%016llx work=%.4f peak=%.4f bytes=%zu residual=%.5f\n",
                rows.size(),hash,work,peak,reader.Bytes(),maxResidual);
            for (unsigned k=0;k<4;++k) if (counts[k])
                std::printf("form=%u n=%d rise=%.3f\n",431+k,counts[k],above[k]/counts[k]);
        }
        return rows;
    };
    Bank::Reader invalid;
    assert(!invalid.Capture(w,token,channel.Course,channel.Course.Count));
    assert(!Bank::Packed(140.f,12.f,.45,2.,false));
    const auto tide=Bank::Packed(72.f,.6f,.4,.1,true);
    assert(tide && !tide->Valid());
    const auto rows=run(4);
    assert(rows==run(1));
    for (int mode=0;mode<3;++mode)
    {
        Bank::Reader reject;
        assert(reject.Capture(w,token,channel.Course,channel.Mouth));
        const auto gap=[&](int i,int j){return mode==0 ? std::optional<Bank::Node>{} : read(i,j);};
        const auto miss=[&](double,double,double)->std::optional<bool>{
            if (mode==1) return {};
            return false;
        };
        const bool result=reject.Step(w,canopy,token,10000,gap,miss);
        if (mode==2) assert(result && reject.Count(w,canopy,token)==0);
        else assert(!result && !reject.Count(w,canopy,token));
    }
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Check(V::Drumlins::Generate({204,512.,84.}),false);
    Check(V::Corries::Generate({232,512.,84.}),false);
    Check(V::Corries::Generate({232,512.,84.}),true);
}
