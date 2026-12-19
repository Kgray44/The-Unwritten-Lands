// Core 0585fa59. Replay the integrated 118 masks on both real Wildwood routes.
// No terrain edits, mesh writer or executable UE dependency.
#include "InitialFloor.h"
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

auto Study(const W::World& w,unsigned units)
{
    const auto owner=std::make_unique<InitialFloor>(w,true);
    const auto& s=*owner;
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
        csv.open("Margins"+std::to_string(w.Field.Seed)+".csv");
        csv<<std::setprecision(17)<<"Id,Code,X,Y,Z,Yaw,Size,East,North,Radius,Residual\n";
    }
    std::vector<W::Bud> kept;
    const auto pose=[&](const W::Bud& b,const W::Fit& fit){
        if (units==16) csv<<b.Id<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<fit.Z<<','<<b.Yaw<<','
            <<b.Size<<','<<fit.East<<','<<fit.North<<','<<b.RadiusM<<','<<fit.Residual<<'\n';
    };
    const auto screen=[&](const auto& offered){
        Receipt r;
        for (const auto& b:offered)
        {
            const auto z=s.Ground(b.X,b.Y);
            if (s.OnStone(b.X,b.Y,b.RadiusM) || s.Floodplain(b.X,b.Y,z) ||
                z<=1.2+b.MaxGrade*b.SupportM*1.415+b.ReliefM || !Cone(s,b)) continue;
            const auto fit=W::DryContact(w,b,z,true);
            if (!fit) continue;
            r.Add(b);
            if (b.Code>=441 && b.Code<=444)
            {
                pose(b,*fit);
                kept.push_back(b);
            }
        }
        std::printf("dry %d/%zu %016llx\n",r.Count,offered.size(),r.Hash);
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
}
