// A22 only. Offline replay of Underwood::Fit / StoreExtra on a3bfaf10.
// Compile with BIOSPHERE_MARGIN and BIOSPHERE_RIDGE for all three worlds.
// No detail floor, wetland reader, live component, save or display writer.
#include "InitialFloor.h"
#include "Verdant/Journey.h"
#include "Verdant/Arbor/Underspray.h"
#include "Verdant/Biosphere/AdvanceGrowth.h"
#include <fstream>
#include <iomanip>
#include <memory>
#include <set>

namespace
{
namespace Route=Verdant::CoveSelection;
struct Count
{
    unsigned N=0;
    std::uint64_t Hash=14695981039346656037ull;
    void Add(const W::Bud& b)
    {
        ++N;
        Hash=((Hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
    }
    bool operator==(const Count&) const=default;
};
struct Record
{
    Count Proposed,Accepted;
    bool operator==(const Record&) const=default;
};

enum Mask { Keep,Large,Stone,Low,Flood,Edge,Cut,Grade,Plane,Water,End };
constexpr const char* Reasons[]={"accepted","large","stone","low","flood","edge","cut","grade","plane","water"};
static_assert(std::size(Reasons)==End);

Mask Fit(const InitialFloor& s,const W::World& w,const W::Bud& b)
{
    // All three standard 4 m decks assert radius <= 3, so no large
    // override is necessary. Do not silently truncate a future larger asset.
    if (s.OnStone(b.X,b.Y,b.RadiusM)) return Stone;
    const double z=s.Ground(b.X,b.Y);
    if (z<=1.20+b.MaxGrade*b.SupportM*1.415+b.ReliefM) return Low;
    if (s.Floodplain(b.X,b.Y,z)) return Flood;
    // Water.cpp SupportsRootCone, identity basis translated down .1 cm.
    const double x=100.*b.X,y=100.*b.Y,r=100.*b.RadiusM;
    const auto cell=[](double v){return int(std::floor(v/400.+128.));};
    if (cell(x-r)<8 || cell(y-r)<8 || cell(x+r)>=248 || cell(y+r)>=248) return Edge;
    for (int j=cell(y-r);j<=cell(y+r);++j)
    for (int i=cell(x-r);i<=cell(x+r);++i)
    {
        if (s.Node((i-128)*s.River.Divisions,(j-128)*s.River.Divisions)) return Cut;
        const int k=i+257*j;
        const auto dx=s.Grid[k+1],dy=s.Grid[k+257],lo=s.Grid[k],hi=s.Grid[k+258];
        const auto square=[](double a){return a*a;};
        if (square(dx-lo)+square(dy-lo)>160000. || square(hi-dy)+square(hi-dx)>160000.) return Grade;
    }
    if (!W::DryContact(w,b,z,true)) return Plane;
    // Land-only screen. An inland dry point is outside the fitted fine
    // mesh, well above the sea. Live GUID and Confluence remain Core gates.
    const auto f=Coast::RillFace(x/(s.River.Pitch*100.),y/(s.River.Pitch*100.));
    if (s.Node(f.X,f.Y) && s.Node(f.X+f.Step,f.Y) && s.Node(f.X,f.Y+f.Step)) return Water;
    return Keep;
}

using Rows=std::array<Record,5>;
Rows Replay(const InitialFloor& s,const W::World& w,const W::Canopy& trees,unsigned budget,std::ofstream* csv)
{
    W::Regeneration prior;
    W::Thicket brush;
    W::AdvanceGrowth young;
    constexpr std::uint64_t token=126;
    assert(prior.Begin(trees,w,token,s.Prior.size()));
    for (const auto& disk:s.Prior)
        assert(disk.R<=3. && prior.Keep(disk.X,disk.Y,disk.R));
    while (!prior.Ready()) assert(prior.Step(trees,w,token,budget));
    assert(brush.Begin(trees,w,token,prior));
    while (!brush.Ready()) assert(brush.Step(trees,w,token,prior,budget));
    assert(young.Begin(trees,w,token,prior,brush));
    assert(!young.Resolve(trees,w,token,prior,brush));
    while (!young.Ready()) assert(young.Step(trees,w,token,prior,brush,budget));
    assert(!young.Resolve(trees,w,token+1,prior,brush));
    const auto small=prior.Resolve(trees,w,token);
    const auto shrub=brush.Resolve(trees,w,token,prior);
    const auto layer=young.Resolve(trees,w,token,prior,brush);
    assert(small && shrub && layer);
    std::set<std::uint64_t> ids;
    const auto screen=[&](const auto& rows){
        Count out;
        for (const auto& b:rows)
        {
            assert(ids.insert(b.Id).second);
            if (Fit(s,w,b)==Keep) out.Add(b);
        }
        return out;
    };
    const auto first=screen(*small),second=screen(*shrub);
    if (csv) std::printf("prior %u/%zu %016llx brush %u/%zu %016llx\n",
        first.N,small->size(),first.Hash,second.N,shrub->size(),second.Hash);
    Rows all{};
    for (const auto& b:*layer)
    {
        assert(ids.insert(b.Id).second && b.Code>=441 && b.Code<=444);
        const auto* form=Verdant::Arbor::Underspray::Find(b.Code);
        assert(form && form->StemClass==1 && b.StemClass==form->StemClass &&
            b.Size>=form->MinScale && b.Size<=form->MaxScale &&
            b.RadiusM==b.Size*form->TiltedRadiusM && b.SupportM==b.Size*form->RootM);
        const auto why=Fit(s,w,b);
        for (unsigned i:{b.Code-441u,4u})
        {
            all[i].Proposed.Add(b);
            if (why==Keep) all[i].Accepted.Add(b);
        }
        if (csv) *csv<<w.Digest<<','<<b.Code<<','<<b.Id<<','<<b.Parent<<','<<Reasons[why]<<','
                     <<b.X<<','<<b.Y<<','<<b.Size<<','<<b.Yaw<<','<<b.RadiusM<<'\n';
    }
    return all;
}

void Run(const char* name,const Route::FEntry& route,std::ofstream& csv)
{
    const auto w=Route::ForestFor({std::uint32_t(route.Seed),512.,84.},route.Digest);
    assert(w.Valid() && w.Digest==route.Digest && Route::MatchesProducer(w.Field,8,w.Producer,w.Digest));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    assert(!w.TrialFloor);
#endif
    auto stand=std::make_unique<InitialFloor>(w,true);
    W::Canopy trees;
    for (const auto& tree:stand->Parents) assert(trees.Add(tree));
    assert(trees.Freeze(w));
    std::printf("%s %08x/%08x canopy=%016llx\n",name,w.Producer,w.Digest,trees.Snapshot());
    const auto stats=Replay(*stand,w,trees,16,&csv);
    assert(Replay(*stand,w,trees,1,nullptr)==stats);
    for (unsigned i=0;i<stats.size();++i)
    {
        const auto& t=stats[i];
        std::printf("%s %u proposed=%u %016llx added=%u ids=%016llx\n",name,i<4?441+i:0,
            t.Proposed.N,t.Proposed.Hash,t.Accepted.N,t.Accepted.Hash);
    }
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    std::ofstream csv("Young.csv");
    csv<<"Digest,Code,Id,Parent,Mask,X,Y,Size,Yaw,Radius\n"<<std::setprecision(17);
    Run("Ridge",Route::Ridge,csv);
    Run("Wildwood",Route::Wildwood,csv);
    Run("Corrie",Route::Corrie,csv);
    csv.close();
    assert(csv);
}
