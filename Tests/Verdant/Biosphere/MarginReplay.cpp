// Core 0585fa59. Replay the integrated 118 masks on both real Wildwood routes.
// No terrain edits, mesh writer or executable UE dependency.
#include "InitialFloor.h"
#ifdef BIOSPHERE_ARETES
#include "Verdant/Terra/CorriesFloor.h"
#include "ValeContacts.h"
#endif
#include "Verdant/Biosphere/AdvanceGrowth.h"
#include "Verdant/Biosphere/BankRead.h"
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4505) // Standalone checks in Terra's UplandsFixture.
#endif
#include "../Terra/BankMesh.inl"
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#include <fstream>
#include <iomanip>
#include <memory>
#ifdef BIOSPHERE_TAPER
#include "GrassTaperTest.h"
#endif

namespace
{
namespace Bank=W::FreshBank;
#ifdef BIOSPHERE_ARETES
// Private Terra study only. Explicit survey rights and an empty external
// collection in this fixture cannot grant admission to a live island.
using Trial=T::CorriesFloor<Vec>;
auto Stage(V::World& w)
{
    assert(!w.TrialFloor && V::Aretes::Matches(w.Field,8,w.Producer,w.Digest));
    TerrainCheck::River fit(w);
    T::CorriesJob<Vec> job;
    job.Input={{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,T::AreteRevision,1,1,1,0,888,8,.9918332990},3,4,0};
    job.Selected=job.Input.Base;
    job.Selected.Layout=0x0b17c1a0u;
    job.Rights={{true,true,true},true,true,true};
    job.Boxes.emplace();
    job.Tiles=T::Stock::TorTiles(w);
    assert(job.Tiles.size()==64 && job.Capture(w,fit.Course,fit.Budget));
    fit.Stock(w);
    const Mesh mesh(w,fit);
    assert(job.Stage(w,fit.Course,mesh.Faces,mesh.P));
    assert(job.Ready->Stats().Cells==5817 && job.Ready->Stats().Shape==0xf63f6d30u);
    w.TrialFloor=job.Ready;
    return job.Ready;
}

// Diagnostics only. If one final triangle contains the expanded support
// square, the entire support lies on that plane by convexity. The maximum
// absolute residual is attained at a corner. SourceSlot is insufficient.
bool SingleFace(const W::World& w,const Trial& trial,const W::Bud& b,double z)
{
    const auto p=w.At(b.X,b.Y);
    if (!p || !W::Usable(*p) || p->ChannelM<10. || p->CoastM<2. ||
        std::abs(p->ElevationM-z)>.00001 || !trial.Roots(b.X,b.Y,b.RadiusM,1.)) return false;
    const auto centre=trial.SampleCm(100.*b.X,100.*b.Y);
    if (!centre || !(centre->NZ>0.) || std::abs(.01*centre->HeightCm-z)>.00001) return false;
    const double a=-centre->NX/centre->NZ,c=-centre->NY/centre->NZ;
    if (std::hypot(a,c)>b.MaxGrade) return false;
    const double r=b.SupportM+.0001;
    for (double u:{-r,r}) for (double v:{-r,r})
    {
        const auto q=trial.SampleCm(100.*(b.X+u),100.*(b.Y+v));
        if (!q || q->Slot!=centre->Slot ||
            std::abs(.01*q->HeightCm-z-a*u-c*v)>b.ReliefM) return false;
    }
    return true;
}

void Seats(const InitialFloor& s,const Trial& trial)
{
    assert(s.Identity==0x9d1649c3ad0c67aaull && s.Parents.size()==1437 && s.Boulders==1901 &&
           s.Stones.size()==1901+956);
    int bodies=0,mixed=0;
    for (const auto& p:s.Parents)
    {
        const auto* shape=Art::Find(p.Form);
        const auto seat=trial.SampleCm(p.X*100.,p.Y*100.);
        assert(shape && seat && std::abs(.01*seat->HeightCm-p.Z)<1.e-6);
        bodies+=shape->Intent==Art::Collision::ExistingProxy;
        mixed+=!trial.Preserved(p.X,p.Y,shape->RootM*p.Scale);
    }
    assert(bodies==1358 && mixed==14);
    int fine=0;
    for (const auto& p:s.Roots117)
    {
        const auto seat=trial.SampleCm(p.X*100.,p.Y*100.);
        assert(seat && std::abs(.01*seat->HeightCm-s.Ground(p.X,p.Y))<.00005);
        fine+=seat->Refined;
    }
    std::printf("seats=%zu refined=%d berry=%zu moss=%zu\n",s.Roots117.size(),fine,s.Bilberry.size(),s.Moss.size());
    assert(s.Roots117.size()==16290 && fine==1718 && s.Captured.size()==12344 &&
        s.Bilberry.size()==1735 && s.Moss.size()==610 && s.Spikes==631);
    Roots::Check(s);
    static constexpr Roots::Tip fruit[]={
#include "WhortleFullTips.inl"
    };
    static constexpr Roots::Tip mats[]={
#include "LowbushTips.inl"
    };
    Roots::CheckRoots(s,fruit,s.Bilberry,1,[](unsigned){return std::pair{0u,1};});
    Roots::CheckRoots(s,mats,s.Moss,1,[](unsigned){return std::pair{1u,0};});
}
#endif
struct Receipt
{
    std::uint64_t Hash=14695981039346656037ull;
    int Count=0;
    void Add(const W::Bud& b)
    {
        Hash=((Hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
        ++Count;
    }
    bool operator==(const Receipt&) const=default;
};

// SupportsRootCone with identity rotation, unit scale, and minimum drop 1.
// Gaps on the half-open positive edge of an occupied triangle still veto.
bool Cone(const InitialFloor& s,const W::Bud& b)
{
    const auto cell=[](double p){return int(std::floor(p*.25+128.));};
    for (int j=cell(b.Y-b.RadiusM);j<=cell(b.Y+b.RadiusM);++j)
    for (int i=cell(b.X-b.RadiusM);i<=cell(b.X+b.RadiusM);++i)
    {
        if (i<8 || j<8 || i>=248 || j>=248 || s.Node((i-128)*16,(j-128)*16)) return false;
        const int k=i+257*j;
        const auto dx=s.Grid[k+1],dy=s.Grid[k+257],lo=s.Grid[k],hi=s.Grid[k+258];
        if (std::hypot(dx-lo,dy-lo)>400. || std::hypot(hi-dy,hi-dx)>400.) return false;
    }
    return true;
}

auto Study(const W::World& w,unsigned units
#ifdef BIOSPHERE_ARETES
           ,const Trial& trial
#endif
           )
{
    const auto owner=std::make_unique<InitialFloor>(w,true);
    const auto& s=*owner;
#ifdef BIOSPHERE_ARETES
    assert(w.TrialFloor.get()==&trial && trial.Valid());
    if (units==16) Seats(s,trial);
#endif
    TerrainCheck::River channel(w);
    channel.Stock(w);
    W::Canopy canopy;
    W::Regeneration prior;
    W::Thicket brush;
    W::AdvanceGrowth young;
    constexpr std::uint64_t token=300;
    for (const auto& p:s.Parents) assert(canopy.Add(p));
    assert(canopy.Freeze(w) && prior.Begin(canopy,w,token,s.Prior.size()));
    for (const auto& p:s.Prior) assert(prior.Keep(p.X,p.Y,p.R));
    while (!prior.Ready()) assert(prior.Step(canopy,w,token,units));
    assert(brush.Begin(canopy,w,token,prior));
    while (!brush.Ready()) assert(brush.Step(canopy,w,token,prior,units));
    assert(young.Begin(canopy,w,token,prior,brush));
    while (!young.Ready()) assert(young.Step(canopy,w,token,prior,brush,units));
    const auto small=prior.Resolve(canopy,w,token);
    const auto shrub=brush.Resolve(canopy,w,token,prior);
    const auto growth=young.Resolve(canopy,w,token,prior,brush);
    assert(small && shrub && growth);
    std::ofstream csv;
    if (units==16)
    {
#ifdef BIOSPHERE_ARETES
        csv.open("Aretes204.csv");
#else
        csv.open("Margins"+std::to_string(w.Field.Seed)+".csv");
#endif
        csv<<std::setprecision(17)<<"Id,Code,X,Y,Z,Yaw,Size,East,North,Radius,Residual\n";
    }
    std::vector<W::Bud> kept;
    const auto pose=[&](const W::Bud& b,const W::Fit& fit){
        if (units==16) csv<<b.Id<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<fit.Z<<','<<b.Yaw<<','
            <<b.Size<<','<<fit.East<<','<<fit.North<<','<<b.RadiusM<<','<<fit.Residual<<'\n';
    };
    const auto screen=[&](const auto& offered){
        Receipt r;
        int changed=0;
#ifdef BIOSPHERE_ARETES
        std::map<unsigned,int> single;
#endif
        for (const auto& b:offered)
        {
            const auto z=s.Ground(b.X,b.Y);
            if (s.OnStone(b.X,b.Y,b.RadiusM) || s.Floodplain(b.X,b.Y,z) ||
                z<=1.2+b.MaxGrade*b.SupportM*1.415+b.ReliefM || !Cone(s,b)) continue;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (w.TrialFloor && !w.TrialFloor->Preserved(b.X,b.Y,b.RadiusM))
            {
                ++changed;
#ifdef BIOSPHERE_ARETES
                if (SingleFace(w,trial,b,z)) ++single[b.Code];
#endif
                continue;
            }
#endif
            const auto fit=W::DryContact(w,b,z,true);
            if (!fit) continue;
            r.Add(b);
            if (b.Code>=441 && b.Code<=444)
            {
                pose(b,*fit);
                kept.push_back(b);
            }
        }
        std::printf("dry %d/%zu %016llx veto_relief=%d\n",r.Count,offered.size(),r.Hash,changed);
#ifdef BIOSPHERE_ARETES
        int inside=0;
        for (const auto& [code,n]:single)
        {
            std::printf("single %u=%d\n",code,n);
            inside+=n;
        }
        if (offered.data()==small->data()) assert(changed==85 && inside==45);
        else if (offered.data()==growth->data()) assert(changed==2 && inside==2 && single.at(443)==2);
        else assert(!changed && !inside);
#endif
        return r;
    };
    const auto first=screen(*small),second=screen(*shrub),third=screen(*growth);
    const auto read=[&](int i,int j)->std::optional<Bank::Node>{
        const auto it=channel.Nodes.find({i,j});
        if (it==channel.Nodes.end()) return Bank::Node{};
        const auto& v=it->second;
        return Bank::Packed(float((v.Bed+v.Depth)*100.),float(v.Depth*100.),v.Gravel,v.Wet,
                            s.Base(.25*i,.25*j)<.69);
    };
    const auto clear=[&](double x,double y,double r){
        const double edge=r+.04;
        if (!brush.ClearMargin(prior,x,y,edge) || s.OnStone(x,y,r) ||
            s.Floodplain(x,y,s.Ground(x,y))) return false;
        double gap;
        s.Cover(x,y,gap);
        if (gap<edge+.25) return false;
        for (const auto& b:kept) if (std::hypot(x-b.X,y-b.Y)<=edge+b.RadiusM) return false;
        return true;
    };
    Bank::Reader reader;
    assert(reader.Capture(w,token,channel.Course,channel.Mouth));
    while (!reader.Ready()) assert(reader.Step(w,canopy,token,units,read,clear));
    const auto count=reader.Count(w,canopy,token);
    assert(count && *count);
    Receipt last;
    for (std::size_t k=0;k<*count;++k)
    {
        const auto offer=reader.Get(w,canopy,token,k);
        assert(offer);
        const auto& b=offer->Plant;
        const auto* form=Verdant::Arbor::Wetland::Find(b.Code);
        assert(form && Bank::Seat(read,b.X,b.Y,*form,b.Size)==offer->Plane);
        assert(clear(b.X,b.Y,b.RadiusM) && std::abs(s.Ground(b.X,b.Y)-offer->Plane.Z)<=1.e-5);
        for (double rain:{0.,1.})
        {
            assert(Submerged(s,offer->WitnessX,offer->WitnessY,rain));
            assert(!Submerged(s,b.X,b.Y,rain));
        }
        pose(b,offer->Plane);
        last.Add(b);
    }
    if (units==16) {csv.close();assert(csv);}
    std::printf("bank %d %016llx\n",last.Count,last.Hash);
#ifdef BIOSPHERE_TAPER
    if (units==16) TaperTest::Test(s,w,canopy,token,reader,last.Hash);
#endif
    return std::array{first,second,third,last};
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
#ifdef BIOSPHERE_ARETES
    auto w=V::Aretes::Generate({204,512.,84.});
    const auto floor=Stage(w);
    const std::array<Receipt,4> expected{{
        {0x2850cdf7e5ba5b75ull,6340},{0x3dd3f13e9320d184ull,306},
        {0xa2896f6c2b8b7856ull,194},{0xee45e26cd112e554ull,30}}};
    assert(Study(w,16,*floor)==expected);
    assert(Study(w,1,*floor)==expected);
#else
    // WILDWOOD_REGROWTH / COPSE / EXTRA juvenile / EXTRA wetland, respectively.
    const auto verify=[](const W::World& w,const std::array<Receipt,4>& expected){
        assert(Study(w,16)==expected);
        assert(Study(w,1)==expected);
    };
    verify(V::Drumlins::Generate({204,512.,84.}),{{
        {0x0ef2fa39f77a9418ull,7121},{0x0e6c006cc7e1ab8dull,328},
        {0xf2d44a499bf48a63ull,201},{0xee45e26cd112e554ull,30}}});
    verify(V::Corries::Generate({232,512.,84.}),{{
        {0xe70442f97960024full,4674},{0x5cab9a77bdf3450full,206},
        {0x9df4eb3d10e1d4d7ull,144},{0x37d3b1bef78c2348ull,26}}});
#endif
}
