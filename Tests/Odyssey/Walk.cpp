#include "Odyssey/Forest.h"
#include "Odyssey/Ordinary.h"
#include "Odyssey/Watershed.h"
#include "Odyssey/View.h"
#include "Odyssey/Places.h"
#include "Odyssey/Coverage.h"
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cassert>
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
#undef assert
#define assert(test) do { if(!(test)) {std::fprintf(stderr,"Failed %s:%d: %s\n",__FILE__,__LINE__,#test); std::exit(1);} } while(false)

namespace
{
using namespace Odyssey;
namespace Tiles=Verdant::Biosphere::ForestTiles;
using Clock=std::chrono::steady_clock;
double Ms(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}

bool Populate(const Chart& c,const Ground& g,const Grid& grid,Forest& trees,bool reverse=false,const Bank::Draft* extra=nullptr)
{
    std::atomic_bool cancel=false;
    const auto& f=grid.Fall;
    const U64 prior=f?0x535652590200ull+2*f->Reach+(f->Hand>0):0x434c45415201ull;
    const auto test=[&](const Tiles::Ticket&,const Tiles::Query& q)->std::optional<bool>{
        if(!f) return true;
        const auto& r=q.Candidate;
        return Gap({f->Entry.X,f->Entry.Y},{f->Look.X,f->Look.Y},{r.Tree.X,r.Tree.Y})>1.+r.HoldM();};
    const Grove::Gate gate{c,g,Grove::Version,7ull,prior,[]{return true;},test};
    if(extra) return trees.Extend(gate,*extra,cancel);
    for(bool upper:{reverse,!reverse})
    {
        if(upper && !f) continue;
        Point p=upper?Point{f->Look.X,f->Look.Y}:c.Start;
        if(upper && (std::abs(p.X)>864. || std::abs(p.Y)>864. ||
           std::max(std::abs(p.X-c.Start.X),std::abs(p.Y-c.Start.Y))<256.)) continue;
        auto w=std::make_unique<Grove::Window>();
        if(!w->PrepareAt(gate,p) || !trees.Add(*w,gate)) return false;
    }
    return true;
}
#include "Contact.inl"
#include "Replay.inl"
#include "Field.inl"
void Test(unsigned seed)
{
    std::atomic_bool cancel=false;
    const auto begin=Clock::now();
    const auto c=Verdant::Province::Make(seed);
    const auto g=Ground::SurveySpur(seed,c,cancel);
    std::printf("seed=%u layout=%llx terrain=%llx start=%.2f,%.2f gen_ms=%.2f\n",
        seed,c.Signature(),g.Digest(),c.Start.X,c.Start.Y,Ms(begin));
    if(g.Valid())
    {
        const auto off=g.At(0,0);
        std::printf("off_route_origin_z=%.3f ground_bytes=%llu routing_bytes=%llu\n",
            off?off->ElevationM:-999.,g.Stats().ResidentBytes,g.Stats().RoutingBytes);
    }
    if(seed==204) assert(g.Valid() && g.Digest()==0x0a58ac216a7ca09full);
    if(!g.Valid()){std::puts("rejected invalid SurveySpur");return;}
    Grid base{};base.Select(g,c);
    if(base.Fall)
    {
        const auto water=Trace(g,*base.Fall,cancel);
        assert(!Intake(g,water,[](int,int,unsigned){return std::optional<double>();}));
        if(water.Connected)
        {
            const auto zero=Intake(g,water,[](int,int,unsigned){return std::optional<double>(0.);});
            assert(zero && *zero==0.);
        }
        std::printf("water connected=%d toSea=%d run=%.2f segments=%d firstDry=%d:%d gross=%.2f poolDepth=%.2f width=%.2f transects=%d\n",
            int(water.Connected),int(water.ToSea),water.OutletRunM,water.Segments,water.DryArm,water.FirstDry,
            water.GrossM,water.PoolDepthM,water.MaxWidthM,water.WidthSamples);
        const auto& f=*base.Fall;
        std::printf("fall reach=%d hand=%d look=%.2f,%.2f drop=%.3f fine=%d\n",f.Reach,f.Hand,f.Look.X,f.Look.Y,f.StageFallM,base.Fine);
    }
    Forest forest;
    if(!Populate(c,g,base,forest)){assert(seed!=204);std::puts("rejected forest");return;}
    const Snapshot id{{c.Signature(),g.Digest(),1,Grove::StaticWater},1,Grove::Version,forest.Signature(),forest.Prior(),1,7};
    const auto current=[&](Snapshot k){return k==id;};
    const auto open=[&](Point a,Point b){return forest.Clear(a,b);};
    Grid grid{};
    const auto work=Clock::now();
    const auto r=Prepare(g,c,base,grid,id,cancel,open,current);
    std::printf("forest=%llx stems=%u direct=%d at=%.2f,%.2f d=%.2f missing=%d at=%.2f,%.2f d=%.2f\n",
        id.Forest,forest.Stems,int(r.Direct.Why),r.Direct.Where.X,r.Direct.Where.Y,r.Direct.AtM,
        int(r.FirstMissing.Why),r.FirstMissing.Where.X,r.FirstMissing.Where.Y,r.FirstMissing.AtM);
    std::printf("reject=%d stopped=%d nodes=%d excluded=%d count=%zu bank=%d m=%.2f near=%.2f grade=%.3f grid=%d new=%d ms=%.2f\n",
        int(r.Rejected.Why),int(r.Work.Why),r.Work.Popped,r.Work.Excluded,r.Feet.size(),r.Bank,r.LengthM,r.NearWaterM,r.PeakGrade,r.OldFine,r.NewFine,Ms(work));
    if(seed==204) assert(r.Ready());
    if(!r.Ready()) return;
    assert(r.Feet.front()==c.Start && grid.Fine>=base.Fine && grid.Fine*289+33400<=420000);
    for(size_t i=0;i<base.Base.size();++i) assert(base.Base[i]<0 || grid.Base[i]==0);
    ContactTest(g,c,grid,forest,r);
    Path::Trail trial{};
    trial.Finish=Path::End::Pool;trial.Layout=c.Signature();trial.Terrain=g.Digest();
    trial.Bank=r.Bank;trial.Entry=r.Entry;trial.Pool=int(r.Feet.size())-1;trial.Points=r.Feet;
    const auto local=Bank::Prepare(g,c,trial,grid,cancel,Bank::Radius::Local,0.,false);
    const auto broad=Bank::Prepare(g,c,trial,grid,cancel,Bank::Radius::Broad,0.,false);
    assert(local && broad);
    double unknown=0.;
    for(size_t i=1;i<r.Feet.size();++i)
        if(!forest.Covered(r.Feet[i-1],r.Feet[i])) unknown+=Path::Range(r.Feet[i-1],r.Feet[i]);
    std::printf("uncovered=%.2f local=%zu blocks=%d broad=%zu blocks=%d\n",unknown,
        local->Tiles.size(),local->Required,broad->Tiles.size(),broad->Required);
    const auto start=Clock::now();
    if(!Populate(c,g,base,forest,false,&*broad)){assert(seed!=204);std::puts("owner extension refused");return;}
    Snapshot more=id;more.Forest=forest.Signature();
    const auto covered=[&](Point a,Point b){return forest.Covered(a,b) && forest.Clear(a,b);};
    Grid revised{};
    const auto full=Prepare(g,c,base,revised,more,cancel,covered,[&](auto k){return more==k;});
    std::printf("full tiles=%zu stems=%u sign=%llx reason=%d explored=%d fine=%d length=%.2f bank=%.2f elapsed_ms=%.2f\n",
        forest.Tiles(),forest.Stems,more.Forest,int(full.Rejected.Why),full.Work.Popped,full.NewFine,full.LengthM,full.NearWaterM,Ms(start));
    if(seed==204) assert(full.Ready() && full.LengthM>=1000. && full.LengthM<=2000.);
    if(full.Ready())
    {
        ContactTest(g,c,revised,forest,full);
        Field(g,c,revised,forest,full,cancel);
        if(seed==204) Replay(g,c,base,*broad,forest,full,revised);
    }
}
}
int main(int argc,char** argv)
{
    assert(argc==2);
    Controls();
    const auto start=Clock::now();
    Test(unsigned(std::strtoul(argv[1],nullptr,10)));
    PROCESS_MEMORY_COUNTERS process{};
    assert(GetProcessMemoryInfo(GetCurrentProcess(),&process,sizeof(process)));
    std::printf("process_peak_bytes=%zu elapsed_ms=%.2f\n",process.PeakWorkingSetSize,Ms(start));
}
