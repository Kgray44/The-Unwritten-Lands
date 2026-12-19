#include "InitialFloor.h"
#include "Verdant/Biosphere/FreshBank.h"
#include "Verdant/Biosphere/Thicket.h"
#include <fstream>
#include <iomanip>
#include <set>
namespace MarginTest=W::FreshBank;
namespace WetForms=Verdant::Arbor::Wetland;

struct Channel
{
    const InitialFloor& S;
    mutable std::map<std::pair<int,int>,MarginTest::Node> Cache;
    std::optional<MarginTest::Node> operator()(int i,int j) const
    {
        if (auto it=Cache.find({i,j});it!=Cache.end()) return it->second;
        const auto ground=S.Node(i,j);
        if (!ground) return {};
        const double x=i*MarginTest::Pitch,y=j*MarginTest::Pitch;
        const auto v=S.River.Vertex(S.Field,x,y,S.Base(x,y));
        const float d=float(v.Depth*100.);
        const double rain=3.*std::round(std::clamp(d/11.f,0.f,1.f)*255.f)/255.;
        const MarginTest::Node point{*ground*.01,.01*d,.01*(d+rain),v.Gravel,v.Wet};
        if (!point.Valid()) return {};
        Cache.emplace(std::make_pair(i,j),point);
        return point;
    }
};

static void Synthetic()
{
    const auto& art=*WetForms::Find(433);
    const auto flat=[](int,int){return std::optional<MarginTest::Node>{{3.,-.03,-.03,.34,.1}};};
    assert(MarginTest::Seat(flat,-.133,.117,art,1.12));
    assert(!MarginTest::Seat(flat,.1,.1,art,1.13));
    for (int mode=0;mode<3;++mode)
    {
        // One marked interior node off the centre face. Corner-only
        // sampling could miss a protrusion, water, or absent coverage.
        auto hole=[&](int x,int y){
            auto p=flat(x,y);
            if (x==0 && y==1)
            {
                if (mode==0) p.reset();
                if (mode==1) p->Upper=.01;
                if (mode==2) p->Z+=.05;
            }
            return p;
        };
        assert(!MarginTest::Seat(hole,-.133,.117,art,1.12));
    }
}

static void Check(const W::World& w,const char* dest)
{
    InitialFloor s(w,true);
    assert(s.River.Divisions==16 && s.River.Pitch==MarginTest::Pitch);
    std::multimap<double,StockFixture::Rock> held;
    W::Canopy canopy;
    W::Regeneration floor;
    W::Thicket shrubs;
    constexpr std::uint64_t token=93;
    for (const auto& t:s.Parents)
    {
        assert(canopy.Add(t));
        held.emplace(t.X,StockFixture::Rock{t.X,t.Y,Art::Find(t.Form)->RootM*t.Scale});
    }
    assert(canopy.Freeze(w) && floor.Begin(canopy,w,token,s.Prior.size()));
    for (const auto& p:s.Prior)
    {
        assert(floor.Keep(p.X,p.Y,p.R));
        held.emplace(p.X,p);
    }
    while (!floor.Ready()) assert(floor.Step(canopy,w,token,16));
    assert(shrubs.Begin(canopy,w,token,floor));
    while (!shrubs.Ready()) assert(shrubs.Step(canopy,w,token,floor,16));
    for (auto plan:{floor.Resolve(canopy,w,token),shrubs.Resolve(canopy,w,token,floor)})
    {
        assert(plan);
        for (const auto& p:*plan) held.emplace(p.X,StockFixture::Rock{p.X,p.Y,p.RadiusM+.075});
    }
    for (const auto& entry:held) assert(entry.second.R+.81*1.12+.04<4.);
    int rocks=0,prior=0,low=0,checks=0;
    const auto clear=[&](double x,double y,double r)->std::optional<bool>{
        ++checks;
        if (!s.Clear(x,y,r,false)){++rocks;return false;}
        if (s.Floodplain(x,y,s.Ground(x,y))){++low;return false;}
        for (auto it=held.lower_bound(x-4.);it!=held.end() && it->first<=x+4.;++it)
        {
            const auto& p=it->second;
            if (std::hypot(p.X-x,p.Y-y)<r+p.R+.04){++prior;return false;}
        }
        return true;
    };

    std::vector<MarginTest::Station> samples;
    const int count=s.Course.Num();
    int cursor=0;
    for (unsigned k=2;k<512 && k*2.<s.River.Path[count-1].Along-4.;++k)
    {
        const auto point=Coast::Bends::Sample(s.River.Path.data(),count,cursor,k*2.);
        const auto& a=s.River.Path[cursor];
        const auto& b=s.River.Path[cursor+1];
        const double t=(point.Along-a.Along)/(b.Along-a.Along);
        const double len=std::hypot(b.X-a.X,b.Y-a.Y);
        samples.push_back({k,point.X,point.Y,(b.X-a.X)/len,(b.Y-a.Y)/len,
                          Coast::Mix(s.River.Width[cursor],s.River.Width[cursor+1],t)});
    }
    Channel read{s,{}};
    const auto collect=[&](){
        std::vector<MarginTest::Proposal> offers;
        for (const auto& sample:samples)
        {
            auto group=MarginTest::Propose(canopy,w,sample,read,clear);
            if (group) offers.insert(offers.end(),group->Rows.begin(),group->Rows.begin()+group->Count);
        }
        return offers;
    };
    const auto start=Clock::now();
    const auto rows=collect();
    const double cold=Milliseconds(start);
    std::printf("stations=%zu nodes=%zu checks=%d stones=%d prior=%d flood=%d offers=%zu cold=%.4fms\n",
                samples.size(),read.Cache.size(),checks,rocks,prior,low,rows.size(),cold);
    const auto win=[](const MarginTest::Proposal& a,const auto& all){
        return !std::ranges::any_of(all,[&](const auto& b){return MarginTest::Loses(a.Plant,b.Plant);});
    };
    std::map<std::uint64_t,W::Bud> planted;
    std::map<unsigned,int> codes;
    std::ofstream csv(dest);
    csv<<std::setprecision(17)<<"Id,Code,X,Y,Z,Yaw,Size,East,North,Radius,Above,Gravel,Wet,Residual\n";
    double residual=0.,minimum=100.;
    std::size_t probes=0;
    int seams=0;
    for (const auto& p:rows)
    {
        const auto& b=p.Plant;
        if (!win(p,rows)) continue;
        const auto& a=*WetForms::Find(b.Code);
        assert(b.StemClass==a.StemClass && b.RadiusM==a.TiltedRadiusM*b.Size);
        const auto fit=MarginTest::Seat(read,b.X,b.Y,a,b.Size);
        assert(fit && *fit==p.Plane && std::abs(fit->Z-s.Ground(b.X,b.Y))<1.e-8);
        for (const auto& [key,q]:planted)
        {
            (void)key;
            assert(std::hypot(q.X-b.X,q.Y-b.Y)>=q.RadiusM+b.RadiusM+.06);
        }
        assert(planted.emplace(b.Id,b).second);
        ++codes[b.Code];
        residual=std::max(residual,fit->Residual);
        seams+=std::floor((b.X-b.RadiusM)/12.)!=std::floor((b.X+b.RadiusM)/12.) ||
               std::floor((b.Y-b.RadiusM)/12.)!=std::floor((b.Y+b.RadiusM)/12.);
        for (int j=-6;j<=6;++j) for (int i=-6;i<=6;++i)
        {
            const double dx=i*b.SupportM/6.,dy=j*b.SupportM/6.;
            const double x=b.X+dx,y=b.Y+dy;
            const auto ground=s.Ground(x,y);
            assert(std::abs(ground-fit->Z-fit->East*dx-fit->North*dy)<=fit->Residual+1.e-8);
            const auto at=MarginTest::At(read,x,y);
            assert(at && at->Ground.Upper<-.0005);
            minimum=std::min(minimum,-at->Ground.Upper);
            ++probes;
        }
        for (double rain:{0.,1.})
        {
            assert(Submerged(s,p.WitnessX,p.WitnessY,rain));
            assert(!Submerged(s,b.X,b.Y,rain));
        }
        csv<<b.Id<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<fit->Z<<','<<b.Yaw<<','<<b.Size<<','
           <<fit->East<<','<<fit->North<<','<<b.RadiusM<<','<<p.AboveM<<','<<p.Gravel<<','
           <<p.Wet<<','<<fit->Residual<<'\n';
    }
    csv.close();
    assert(csv);
    for (const auto& [code,n]:codes) std::printf(" %u=%d",code,n);
    std::printf(" rows=%zu seams=%d checks=%zu relief=%.6fm clearance=%.6fm\n",
                planted.size(),seams,probes,residual,minimum);
    assert(!planted.empty());
    std::uint64_t hash=14695981039346656037ull;
    for (const auto& [id,p]:planted) hash=((hash^id)*1099511628211ull^p.Code)*1099511628211ull;
    std::printf("id+species=%016llx ",hash);
    std::shuffle(samples.begin(),samples.end(),std::mt19937(33));
    const auto warm=Clock::now();
    const auto shuffled=collect();
    const double second=Milliseconds(warm);
    assert(shuffled.size()==rows.size());
    // Generate independent half-open tiles, observing the complete 2 m
    // halo from the same immutable masks. No acceptance history.
    std::map<std::uint64_t,W::Bud> tiled;
    for (const auto& p:shuffled)
    {
        const double u=12.*std::floor(p.Plant.X/12.),v=12.*std::floor(p.Plant.Y/12.);
        bool lost=false;
        for (const auto& q:shuffled)
            if (q.Plant.X>=u-2. && q.Plant.Y>=v-2. && q.Plant.X<u+14. && q.Plant.Y<v+14.)
                lost|=MarginTest::Loses(p.Plant,q.Plant);
        if (!lost) assert(tiled.emplace(p.Plant.Id,p.Plant).second);
    }
    assert(tiled==planted);
    for (const auto& sample:samples)
    {
        const auto unknown=MarginTest::Propose(canopy,w,sample,read,[](double,double,double){return std::optional<bool>{};});
        assert(!unknown || !unknown->Count);
    }
    std::printf("warm=%.4fms\n",second);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Synthetic();
    const Coast::Field f{204,512.,84.};
    Check(V::Drumlins::Generate(f),"DrumBank.csv");
#if __has_include("Verdant/Terra/Corries.h")
    Check(V::Corries::Generate({232,512.,84.}),"CorriesBank.csv");
#endif
    Check(V::Till::Generate(f),"TillBank.csv");
    Check(V::Uplands::Generate({205,512.,84.}),"ShelfBank.csv");
    Check(V::Uplands::Generate({222,512.,84.}),"GorgeBank.csv");
#if __has_include("Verdant/Terra/Storm.h")
    Check(V::Storm::Generate(f),"StormBank.csv");
#endif
}
