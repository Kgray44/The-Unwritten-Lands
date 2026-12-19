// Stand coverage from the three logged SurveyA eyes on 0080b3d3.
// Instrumentation is confined to the scratch fixture. No rendering or UE.
#include <string>
#include <map>
#include <memory>
#include <set>
#include <cmath>
#include <fstream>
#include <iomanip>
static void Trace(double x,double y,const char* key);
#include "InitialFloor.h"
#include "Verdant/Journey.h"
#include "Verdant/GroundGrass.h"
#include "Verdant/Biosphere/DryShade.h"
#include "Hydrology/Section.h"
namespace
{
namespace Route=Verdant::CoveSelection;
#include "Probe.inl"
struct View
{
    Point Eye,Target;
    bool In(double x,double y) const
    {
        const Point f=(Target-Eye).GetSafeNormal2D(),r(x-Eye.X,y-Eye.Y,0.);
        return Sq(r)>=9. && Sq(r)<=100. && Dot(r,f)*.885>std::abs(r.X*f.Y-r.Y*f.X);
    }
    int Pixel(Point p,const Stand& s,const StaticScene& scene) const
    {
        const Point f=(Target-Eye).GetSafeNormal(),u=Point(-f.Y,f.X,0.).GetSafeNormal();
        const Point v=f^u,d=p-Eye;
        const double k=640./std::tan(41.5*std::numbers::pi/180.)/Dot(f,d);
        const double a=640.+Dot(d,u)*k,b=360.-Dot(d,v)*k;
        if (a<0. || a>=1280. || b<0. || b>=720.) return 1;
        if (TerrainHit(s,Eye,p)) return 2;
        if (scene.Wood(Eye,p)) return 3;
        if (scene.Stone(Eye,p)) return 4;
        return 0;
    }
};
View Shot;
std::map<std::string,int> Reject;
struct Receipt
{
    unsigned Count=0;
    std::uint64_t Hash=14695981039346656037ull;
    void Add(const W::Bud& b){++Count;Hash=((Hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;}
    bool operator==(const Receipt&) const=default;
};

void Study(const char* name,const Route::FEntry& route,View camera)
{
    Shot=camera;
    Reject.clear();
    const auto w=Route::ForestFor({std::uint32_t(route.Seed),512.,84.},route.Digest);
    assert(w.Valid() && w.Digest==route.Digest && Route::MatchesProducer(w.Field,8,w.Producer,w.Digest));
    auto stand=std::make_unique<InitialFloor>(w,true);
    const auto& s=*stand;
    const StaticScene scene(s);
    W::Canopy c;
    for (const auto& t:s.Parents) assert(c.Add(t));
    assert(c.Freeze(w));
    std::printf("%s canopy=%016llx\n",name,c.Snapshot());
    W::Regeneration prior;
    W::Thicket brush;
    W::AdvanceGrowth young;
    constexpr std::uint64_t token=128;
    assert(prior.Begin(c,w,token,s.Prior.size()));
    for (const auto& d:s.Prior) assert(prior.Keep(d.X,d.Y,d.R));
    while (!prior.Ready()) assert(prior.Step(c,w,token,16));
    assert(brush.Begin(c,w,token,prior));
    while (!brush.Ready()) assert(brush.Step(c,w,token,prior,16));
    assert(young.Begin(c,w,token,prior,brush));
    while (!young.Ready()) assert(young.Step(c,w,token,prior,brush,16));
    std::map<unsigned,int> inside,clear;
    std::set<std::uint64_t> seen;
    auto measure=[&](double x,double y,unsigned code){
        if (!Shot.In(x,y)) return;
        ++inside[code];
        const int hit=Shot.Pixel({x,y,s.Ground(x,y)+.12},s,scene);
        if (!hit) ++clear[code];
    };
    for (const auto& r:s.Roots117) measure(r.X,r.Y,100+unsigned(r.Kind));
    const auto count=[&](const auto& rows){
        Receipt out;
        for (const auto& b:rows)
        {
            assert(seen.insert(b.Id).second);
            const auto check=Fit(s,w,b);
            if (check==Keep){out.Add(b);measure(b.X,b.Y,b.Code);}
            else Trace(b.X,b.Y,Reasons[check]);
        }
        std::printf("  proposed=%zu kept=%u ids=%016llx\n",rows.size(),out.Count,out.Hash);
        return out;
    };
    const auto a=count(prior.Resolve(c,w,token).value());
    const auto b=count(brush.Resolve(c,w,token,prior).value());
    const auto d=count(young.Resolve(c,w,token,prior,brush).value());
    if (w.Digest==Route::Wildwood.Digest)
    {
        assert((a==Receipt{7121,0x0ef2fa39f77a9418ull}));
        assert((b==Receipt{328,0x0e6c006cc7e1ab8dull}));
        assert((d==Receipt{201,0xf2d44a499bf48a63ull}));
    }
    std::printf("prior local/clear:");
    for (const auto& [k,n]:inside) std::printf(" %u=%d/%d",k,n,clear[k]);
    std::printf("\ndiagnostic:");
    for (const auto& [k,n]:Reject) std::printf(" %s=%d",k.c_str(),n);
    std::printf("\n");
    int samples=0,closed=0,rock=0,trunks=0,held=0,soil=0,live=0,dry=0;
    double shade=0.,sun=0.,wet=0.,duff=0.,needles=0.,dirt=0.,grade=0.;
    for (int j=-20;j<=20;++j) for (int i=-20;i<=20;++i)
    {
        const double x=Shot.Eye.X+i*.5,y=Shot.Eye.Y+j*.5;
        if (!Shot.In(x,y)) continue;
        const auto at=c.At(w,x,y).value();
        const auto p=w.At(x,y).value();
        ++samples;
        shade+=at.Shade;sun+=at.Sun;wet+=p.Moisture;duff+=at.Duff;
        needles+=at.Needles;dirt+=p.Soil;grade+=std::tan(p.SlopeRad);
        closed+=at.Sun<.16;
        dry+=p.Moisture<.3;
        constexpr double r=.25;
        bool timber=false;
        for (const auto& t:s.Parents)
        {
            const double size=std::max(.32,Art::Find(t.Form)->RootM*t.Scale);
            if (std::hypot(t.X-x,t.Y-y)<=size+r){timber=true;break;}
        }
        W::Bud q{1,1,503,3,x,y,0.,.8,.24,.04,.61,.011};
        if (s.OnStone(x,y,r)) ++rock;
        else if (timber) ++trunks;
        else if (!brush.ClearMargin(prior,x,y,r)) ++held;
        else if (Fit(s,w,q)!=Keep) ++soil;
        else ++live;
    }
    std::printf("grid=%d dark=%d dry=%d mean shade=%.3f sun=%.3f wet=%.3f duff=%.3f needles=%.3f soil=%.3f grade=%.3f "
        "rock=%d trees=%d held=%d support=%d free=%d\n",samples,closed,dry,shade/samples,sun/samples,wet/samples,
        duff/samples,needles/samples,dirt/samples,grade/samples,rock,trunks,held,soil,live);
    if (w.Digest==Route::Corrie.Digest)
    {
        assert((a==Receipt{4674,0xe70442f97960024full}));
        assert((b==Receipt{206,0x5cab9a77bdf3450full}));
        assert((d==Receipt{144,0x9df4eb3d10e1d4d7ull}));
    }
    if (w.Digest==Route::Ridge.Digest)
    {
        assert((a==Receipt{6464,0x61e30bfaf0a332eaull}));
        assert((b==Receipt{312,0x2f034c04d7e7e877ull}));
        assert((d==Receipt{198,0x3d21fe42f05b2e8bull}));
    }
    inside.clear();clear.clear();
    const auto start=Clock::now();
    W::DryShade layer;
    assert(layer.Begin(c,w,token,prior,brush,young));
    assert(!layer.Resolve(c,w,token,prior,brush,young));
    std::vector<double> times;
    while (!layer.Ready())
    {
        const auto block=Clock::now();
        assert(layer.Step(c,w,token,prior,brush,young,1));
        times.push_back(Milliseconds(block));
    }
    const double ms=Milliseconds(start);
    const auto rows=layer.Resolve(c,w,token,prior,brush,young).value();
    assert(!layer.Resolve(c,w,token+1,prior,brush,young));
    W::Canopy again;
    for (auto it=s.Parents.rbegin();it!=s.Parents.rend();++it) assert(again.Add(*it));
    assert(again.Freeze(w) && again.Snapshot()==c.Snapshot());
    W::Regeneration earlier;
    W::Thicket bushes;
    W::AdvanceGrowth shoots;
    W::DryShade revisit;
    assert(earlier.Begin(again,w,token,s.Prior.size()));
    for (auto it=s.Prior.rbegin();it!=s.Prior.rend();++it) assert(earlier.Keep(it->X,it->Y,it->R));
    while (!earlier.Ready()) assert(earlier.Step(again,w,token,earlier.MaxParents));
    assert(bushes.Begin(again,w,token,earlier));
    while (!bushes.Ready()) assert(bushes.Step(again,w,token,earlier,32));
    assert(shoots.Begin(again,w,token,earlier,bushes));
    W::DryShade premature;
    assert(!premature.Begin(again,w,token,earlier,bushes,shoots));
    while (!shoots.Ready()) assert(shoots.Step(again,w,token,earlier,bushes,32));
    assert(!layer.Resolve(again,w,token,earlier,bushes,shoots));
    assert(revisit.Begin(again,w,token,earlier,bushes,shoots));
    while (!revisit.Ready()) assert(revisit.Step(again,w,token,earlier,bushes,shoots,17));
    const auto replay=revisit.Resolve(again,w,token,earlier,bushes,shoots).value();
    assert(std::equal(rows.begin(),rows.end(),replay.begin(),replay.end()));
    assert(!revisit.Step(again,w,token+1,earlier,bushes,shoots,1) && !revisit.Ready());
    assert(!revisit.Resolve(again,w,token,earlier,bushes,shoots));
    std::sort(times.begin(),times.end());
    std::printf("shade ms=%.3f p95=%.4f peak=%.4f bytes=%zu\n",ms,times[times.size()*95/100],times.back(),layer.Bytes());
    const auto accepted=count(rows);
    std::map<unsigned,int> forms;
    std::map<std::pair<int,int>,int> tiles;
    std::map<std::uint64_t,int> mothers;
    std::set<std::uint64_t> clusters;
    std::ofstream csv(std::string(name)+".csv");
    csv<<"id,parent,code,x,y,z,yaw,scale,radius,fit,pixelX,pixelY,clearance\n"<<std::setprecision(17);
    std::array<unsigned long long,4> tris{};
    std::map<std::pair<int,int>,std::vector<Stand::Rock>> occupied;
    auto hold=[&](double x,double y,double r){occupied[Stand::KeyAt(x,y)].push_back({x,y,r});};
    for (const auto& p:s.Parents) hold(p.X,p.Y,std::max(.32,Art::Find(p.Form)->RootM*p.Scale));
    for (const auto& root:s.Prior) hold(root.X,root.Y,root.R);
    for (const auto& row:prior.Resolve(c,w,token).value()) hold(row.X,row.Y,row.RadiusM+.025);
    for (const auto& row:brush.Resolve(c,w,token,prior).value()) hold(row.X,row.Y,row.RadiusM+.075);
    for (const auto& row:young.Resolve(c,w,token,prior,brush).value()) hold(row.X,row.Y,row.RadiusM+.055);
    int seam=0;
    std::map<std::uint64_t,unsigned> shootsByDrift;
    for (const auto& row:rows)
    {
        const auto [u,v]=Stand::KeyAt(row.X,row.Y);
        const double r=row.RadiusM+W::DryShade::Gap;
        for (int j=v-1;j<=v+1;++j) for (int i=u-1;i<=u+1;++i)
        for (const auto& other:occupied[{i,j}])
            assert(std::hypot(row.X-other.X,row.Y-other.Y)>r+other.R);
        hold(row.X,row.Y,r);
        assert(std::hypot(row.X,row.Y)>std::sqrt(45.)+r);
        assert(row.X< -r || row.X>68.+r || std::abs(row.Y)>3.55+r);
        assert(row.X<43.-r || row.X>61.+r || row.Y< -r || row.Y>7.+r);
        assert((row.Id&0xff000000u)==0xb7000000u && (row.Id>>32)==w.Field.Seed);
        const auto key=(row.Id&~63ull)+(row.Id&63ull)/W::DryShade::Siblings;
        if (row.Code==414) assert(++shootsByDrift[key]<=2);
        const auto site=w.At(row.X,row.Y).value();
        assert(site.ChannelM>=18. && site.CoastM>=8. && site.Moisture>=.105 && site.Moisture<=.44);
        assert(w.At(row.X,row.Y)->Soil>=.28);
        assert(c.At(w,row.X,row.Y)->Needles>.24);
        const auto fit=Fit(s,w,row);
        const Point at(row.X,row.Y,s.Ground(row.X,row.Y)+.12);
        const Point f=(Shot.Target-Shot.Eye).GetSafeNormal(),side=Point(-f.Y,f.X,0.).GetSafeNormal();
        const Point diff=at-Shot.Eye;
        const double scale=640./std::tan(41.5*std::numbers::pi/180.)/std::max(.001,Dot(f,diff));
        const int hit=Shot.In(row.X,row.Y)?Shot.Pixel(at,s,scene):-1;
        csv<<row.Id<<','<<row.Parent<<','<<row.Code<<','<<row.X<<','<<row.Y<<','<<at.Z-.12<<','
           <<row.Yaw<<','<<row.Size<<','<<row.RadiusM<<','<<Reasons[fit]<<','
           <<640.+scale*Dot(side,diff)<<','<<360.-scale*Dot(f^side,diff)<<','<<hit<<'\n';
        if (fit!=Keep) continue;
        constexpr unsigned tips[]={3239,1790,705,430};
        const auto* cost=row.Code==414?tips:Verdant::Biosphere::Vale::Find(row.Code)->Triangles;
        for (int l=0;l<4;++l) tris[l]+=cost[l];
        seam+=std::abs(std::remainder(row.X,12.))<r || std::abs(std::remainder(row.Y,12.))<r;
        ++forms[row.Code];
        ++tiles[{int(std::floor(row.X/12.)),int(std::floor(row.Y/12.))}];
        ++mothers[row.Parent];
        clusters.insert(key);
        if (Shot.In(row.X,row.Y))
            std::printf("  local %u %.3f %.3f %.3f size %.3f\n",row.Code,row.X,row.Y,s.Ground(row.X,row.Y),row.Size);
    }
    csv.close();
    assert(csv);
    std::printf("tier costs=%llu/%llu/%llu/%llu seam=%d\n",tris[0],tris[1],tris[2],tris[3],seam);
    int peak=0;
    for (const auto& [parent,total]:mothers) assert(unsigned(total)<=W::DryShade::PerParent);
    for (const auto& [cell,n]:tiles) peak=std::max(peak,n);
    std::printf("extra=%u tiles=%zu max=%d parents=%zu drifts=%zu all/local/clear:",accepted.Count,tiles.size(),peak,mothers.size(),clusters.size());
    for (const auto& [k,n]:forms) std::printf(" %u=%d/%d/%d",k,n,inside[k],clear[k]);
    std::printf("\n");
}
}
static void Trace(double x,double y,const char* key)
{
    if (Shot.In(x,y)) ++Reject[key];
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Study("Wildwood",Route::Wildwood,{{-156.6215,-8.5578,45.3485},{-156.,-4.,44.47}});
    Study("Corrie",Route::Corrie,{{12.4856,141.0195,54.1296},{8.,140.,52.97}});
    Study("Ridge",Route::Ridge,{{-339.3644,139.137,13.6866},{-336.,136.,13.86}});
}
