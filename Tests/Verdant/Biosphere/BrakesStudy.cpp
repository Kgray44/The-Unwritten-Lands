// Portable 22c8600d replay on the unchanged 4 m ground, with the three
// measured ShadeA Stand cameras. No extra grass, world or scene writer.
#include <string>
#include <map>
#include <memory>
#include <set>
#include <cmath>
#include <fstream>
#include <iomanip>
#include "InitialFloor.h"
#include "Verdant/Journey.h"
#include "Verdant/GroundGrass.h"
#include "Verdant/Biosphere/Brakes.h"
#include "Verdant/Arbor/Underspray.h"
#include "Hydrology/Section.h"

namespace
{
namespace Route=Verdant::CoveSelection;
#include "Probe.inl"
#include "StandView.inl"
struct Inputs
{
    W::Canopy Trees;
    W::Regeneration Prior;
    W::Thicket Shrubs;
    W::AdvanceGrowth Young;
    W::DryShade Dry;
    W::Brakes Growth;
    static constexpr std::uint64_t Token=71;
    void Plan(const InitialFloor& s,const W::World& w,bool reverse)
    {
        if (reverse)
        {
            for (auto i=s.Parents.rbegin();i!=s.Parents.rend();++i) assert(Trees.Add(*i));
        }
        else for (const auto& p:s.Parents) assert(Trees.Add(p));
        assert(Trees.Freeze(w) && Prior.Begin(Trees,w,Token,s.Prior.size()));
        if (reverse)
        {
            for (auto i=s.Prior.rbegin();i!=s.Prior.rend();++i) assert(Prior.Keep(i->X,i->Y,i->R));
        }
        else for (const auto& d:s.Prior) assert(Prior.Keep(d.X,d.Y,d.R));
        const unsigned batch=reverse ? 29 : 16;
        while (!Prior.Ready()) assert(Prior.Step(Trees,w,Token,batch));
        assert(Shrubs.Begin(Trees,w,Token,Prior));
        while (!Shrubs.Ready()) assert(Shrubs.Step(Trees,w,Token,Prior,batch));
        assert(Young.Begin(Trees,w,Token,Prior,Shrubs));
        while (!Young.Ready()) assert(Young.Step(Trees,w,Token,Prior,Shrubs,batch));
        assert(Dry.Begin(Trees,w,Token,Prior,Shrubs,Young));
        W::Brakes early;
        assert(!early.Begin(Trees,w,Token,Prior,Shrubs,Young,Dry));
        while (!Dry.Ready()) assert(Dry.Step(Trees,w,Token,Prior,Shrubs,Young,batch));
        const auto start=Clock::now();
        assert(Growth.Begin(Trees,w,Token,Prior,Shrubs,Young,Dry));
        assert(!Growth.Resolve(Trees,w,Token,Prior,Shrubs,Young,Dry));
        std::vector<double> ms;
        while (!Growth.Ready())
        {
            const auto tick=Clock::now();
            assert(Growth.Step(Trees,w,Token,Prior,Shrubs,Young,Dry,s,reverse ? 17 : 1));
            ms.push_back(Milliseconds(tick));
        }
        const double elapsed=Milliseconds(start);
        if (!reverse)
        {
            std::sort(ms.begin(),ms.end());
            std::printf("work=%.3f p95=%.4f peak=%.4f bytes=%zu\n",elapsed,ms[ms.size()*95/100],ms.back(),Growth.Bytes());
        }
    }
    std::span<const W::Bud> Rows(const W::World& w) const
    {
        return Growth.Resolve(Trees,w,Token,Prior,Shrubs,Young,Dry).value();
    }
};

void Study(const char* name,const Route::FEntry& route,View eye,Receipt control)
{
    const auto w=Route::ForestFor({std::uint32_t(route.Seed),512.,84.},route.Digest);
    assert(w.Valid() && w.Digest==route.Digest && Route::MatchesProducer(w.Field,8,w.Producer,w.Digest));
    auto stand=std::make_unique<InitialFloor>(w,true);
    const auto& s=*stand;
    const StaticScene scene(s);
    Inputs first,second;
    first.Plan(s,w,false);
    second.Plan(s,w,true);
    const auto rows=first.Rows(w),again=second.Rows(w);
    assert(!rows.empty() && rows.size()<=W::Brakes::MaxRows);
    assert(std::equal(rows.begin(),rows.end(),again.begin(),again.end()));
    const auto& c=first.Trees;
    const auto& prior=first.Prior;
    const auto& brush=first.Shrubs;
    const auto& young=first.Young;
    const auto& shade=first.Dry;
    const auto token=first.Token;
    assert(!first.Growth.Resolve(c,w,token,prior,brush,young,second.Dry));
    auto& r=second;
    assert(!r.Growth.Step(r.Trees,w,token+1,r.Prior,r.Shrubs,r.Young,r.Dry,s,1));
    assert(!r.Growth.Resolve(r.Trees,w,token,r.Prior,r.Shrubs,r.Young,r.Dry));
    Receipt old,added;
    std::map<std::pair<int,int>,std::vector<Stand::Rock>> occupied;
    std::set<std::uint64_t> unique;
    auto hold=[&](double x,double y,double d){occupied[Stand::KeyAt(x,y)].push_back({x,y,d});};
    for (const auto& p:s.Parents) hold(p.X,p.Y,std::max(.32,Art::Find(p.Form)->RootM*p.Scale));
    for (const auto& root:s.Prior) hold(root.X,root.Y,root.R);
    auto reserve=[&](std::span<const W::Bud> held,double gap){
        for (const auto& p:held)
        {
            assert(unique.insert(p.Id).second);
            hold(p.X,p.Y,p.RadiusM+gap);
        }
    };
    reserve(prior.Resolve(c,w,token).value(),.025);
    reserve(brush.Resolve(c,w,token,prior).value(),.075);
    reserve(young.Resolve(c,w,token,prior,brush).value(),.055);
    const auto fixed=shade.Resolve(c,w,token,prior,brush,young).value();
    reserve(fixed,W::DryShade::Gap);
    for (const auto& p:fixed) if (Fit(s,w,p)==Keep) old.Add(p);
    assert(old==control);
    struct Blocked
    {
        bool OnStone(double,double,double) const {return true;}
    } blocked;
    W::Brakes canceled;
    assert(canceled.Begin(c,w,token,prior,brush,young,shade));
    assert(canceled.Step(c,w,token,prior,brush,young,shade,s,1));
    assert(!canceled.Step(c,w,token,prior,brush,young,shade,blocked,1));
    assert(!canceled.Resolve(c,w,token,prior,brush,young,shade));

    int crossing=0,peak=0,visible=0,middle=0;
    std::array<unsigned long long,4> tris{};
    std::map<unsigned,unsigned> forms;
    std::map<std::pair<int,int>,int> tiles;
    std::map<std::uint64_t,unsigned> mothers,groups,kept;
    std::ofstream csv(std::string(name)+"Brakes.csv");
    csv<<"id,parent,code,x,y,z,east,north,yaw,scale,radius,fit,stand,moisture,duff,shade,sun,soil\n"<<std::setprecision(17);
    for (const auto& row:rows)
    {
        const auto [u,v]=Stand::KeyAt(row.X,row.Y);
        const double edge=row.RadiusM+W::Brakes::Gap;
        for (int j=v-1;j<=v+1;++j) for (int i=u-1;i<=u+1;++i)
        for (const auto& other:occupied[{i,j}])
            assert(std::hypot(row.X-other.X,row.Y-other.Y)>edge+other.R);
        hold(row.X,row.Y,edge);
        assert(row.X< -edge || row.X>68.+edge || std::abs(row.Y)>3.55+edge);
        assert(row.X<43.-edge || row.X>61.+edge || row.Y< -edge || row.Y>7.+edge);
        assert(std::hypot(row.X,row.Y)>std::sqrt(45.)+edge);
        assert(unique.insert(row.Id).second && (row.Id&0xf8000000u)==0xb8000000u && (row.Id>>32)==w.Field.Seed);
        const auto group=(row.Id&~1023ull)+(row.Id&1023ull)/W::Brakes::Trials;
        const auto cell=(row.Id&0x7ffffffu)>>10;
        assert(cell%308u+1==(row.Parent&65535u) && cell/308u+1==((row.Parent>>16)&65535u));
        const auto original=(row.Id&1023ull)/W::Brakes::Trials;
        assert(original<=W::Brakes::Windows);
        if (original<W::Brakes::Windows)
        {
            const auto id=(row.Id&0xffffffff00000000ull)|0xb7000000ull|
                ((((row.Parent>>16)&65535u)*512u+(row.Parent&65535u))<<6)|original;
            assert(unique.contains(id));
        }
        ++groups[group];
        assert(++mothers[row.Parent]<=W::Brakes::PerParent);
        const auto p=w.At(row.X,row.Y).value();
        const auto f=c.At(w,row.X,row.Y).value();
        assert(p.ChannelM>=18. && p.CoastM>=8. && p.Moisture>.148 && p.Moisture<.69 && p.Soil>.32);
        assert(f.Duff>.28 && f.Shade>.18 && f.Sun<.69 && f.Sun>.038);
        const unsigned* cost=nullptr;
        double height=0.;
        if (row.Code==441)
        {
            const auto& a=*Verdant::Arbor::Underspray::Find(row.Code);
            assert(row.Size>=a.MinScale && row.Size<=a.MaxScale && f.Needles>.24 && p.Moisture>=.18);
            assert(row.StemClass==a.StemClass && row.RadiusM==a.TiltedRadiusM*row.Size);
            cost=a.Triangles;
            height=a.HeightM;
        }
        else if (row.Code==521)
        {
            const auto& a=*Verdant::Biosphere::Copse::Find(row.Code);
            assert(row.Size>=.8 && row.Size<=1.08 && f.Sun>.24 && f.Drainage>.26);
            assert(row.StemClass==a.StemClass && row.RadiusM==a.TiltedM*row.Size);
            cost=a.Triangles;
            height=a.HeightM;
        }
        else
        {
            const auto& a=*Verdant::Biosphere::Vale::Find(row.Code);
            assert((row.Code==503 || (row.Code==504 && p.Moisture>.32)) && row.Size>=.54 && row.Size<=1.4384);
            assert(row.StemClass==3 && row.RadiusM==a.TiltedRadiusM*row.Size);
            cost=a.Triangles;
            height=row.Code==503 ? .20 : .33;
        }
        const auto mount=W::DryContact(w,row,p.ElevationM,true).value();
        const auto fit=Fit(s,w,row);
        const Point at(row.X,row.Y,s.Ground(row.X,row.Y)+.6*height*row.Size);
        const int hit=eye.In(row.X,row.Y)?eye.Pixel(at,s,scene):-1;
        csv<<row.Id<<','<<row.Parent<<','<<row.Code<<','<<row.X<<','<<row.Y<<','<<s.Ground(row.X,row.Y)<<','
           <<mount.East<<','<<mount.North<<','<<row.Yaw<<','<<row.Size<<','<<row.RadiusM<<','<<Reasons[fit]<<','
           <<hit<<','<<p.Moisture<<','<<f.Duff<<','<<f.Shade<<','<<f.Sun<<','<<p.Soil<<'\n';
        if (fit!=Keep) continue;
        ++kept[group];
        ++forms[row.Code];
        added.Add(row);
        auto& tile=tiles[{int(std::floor(row.X/12.)),int(std::floor(row.Y/12.))}];
        peak=std::max(peak,++tile);
        crossing+=std::abs(std::remainder(row.X,12.))<edge || std::abs(std::remainder(row.Y,12.))<edge;
        for (int l=0;l<4;++l) tris[l]+=cost[l];
        if (hit>=0)
        {
            std::printf("  stand %u %.3f %.3f h=%.2f hit=%d\n",row.Code,row.X,row.Y,height*row.Size,hit);
            visible+=hit==0;
            middle+=hit==0 && height*row.Size>=.44;
        }
    }
    if (w.Digest==Route::Wildwood.Digest)
    {
        assert(visible>=5 && middle>=1);
        assert((added==Receipt{3285,0x68073a2815ca17feull}));
    }
    if (w.Digest==Route::Corrie.Digest) assert((added==Receipt{1894,0x29bf351850a91e7full}));
    if (w.Digest==Route::Ridge.Digest) assert((added==Receipt{2781,0x90922c19e8026011ull}));
    csv.close();
    assert(csv);
    int coherent=0;
    for (const auto& [key,n]:groups)
    {
        assert(n>=2 && n<=W::Brakes::PerPatch);
        if (kept[key]>=3) ++coherent;
    }
    std::printf("%s proposed=%zu kept=%u ids=%016llx forms",name,rows.size(),added.Count,added.Hash);
    for (const auto& [code,n]:forms) std::printf(" %u=%u",code,n);
    std::printf(" clumps=%d/%zu seam=%d tiles=%zu peak=%d clear=%d middle=%d\n",coherent,groups.size(),crossing,tiles.size(),peak,visible,middle);
    std::printf("tier costs=%llu/%llu/%llu/%llu\n",tris[0],tris[1],tris[2],tris[3]);
}
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Study("Wildwood",Route::Wildwood,{{-156.6215,-8.5578,45.3485},{-156.,-4.,44.47}},{1453,0xe4e574ee6f7d4059ull});
    Study("Corrie",Route::Corrie,{{12.4856,141.0195,54.1296},{8.,140.,52.97}},{597,0xf51e83a9ee56e2fcull});
    Study("Ridge",Route::Ridge,{{-339.3644,139.137,13.6866},{-336.,136.,13.86}},{1146,0xdb42e83bf294250cull});
}
