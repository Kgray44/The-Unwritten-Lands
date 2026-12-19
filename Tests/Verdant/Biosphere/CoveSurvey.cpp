// Build with WalkReplay.py --pilot, the Core stand and Terra CovePatch.h.
// The replay supplies only the held inputs for this isolated test.
#include "PrecisionStand.h"
#include "Verdant/Biosphere/PilotWork.h"
#include "Verdant/Biosphere/CoveSurvey.h"
#include "BankDepth.h"
#include "Verdant/Terra/BoulderSupport.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <numbers>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

// Optional pinned Terra bed reconstruction, extracted through struct Mesh.
#ifdef BIOSPHERE_TERRA_BED
#include "CoveBed.inl"
#endif

namespace R=Verdant::Biosphere::Regional;
namespace V=Terra::Valley;
namespace C=V::Cove;
using Stage=R::SurveyStage;
using Box=C::Exclusion;
struct FixtureGrant
{
    bool Current(const R::Ticket&) const {return true;}
    bool Covers(const R::Ticket&,int halo) const {return halo==17;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};

struct Reader
{
    const PrecisionStand& Scene;
    bool Reverse=false;
    int Extra=0;
    bool Missing=false;
    R::SurveyStock Counts() const
    {
        R::SurveyStock a;
        a.Rocks[0]=int(Scene.Stones.size());
        a.Rocks[1]=Extra;
        a.Trunks=int(Scene.Trees.size());
        for (int k=0;k<31;++k) a.Plants[k]=Scene.Plants[k].Num();
        return a;
    }
    RetainedRoot Rock(int k,int i) const
    {
        if (Missing) return {};
        if (k)
        {
            // Four exact edge contacts, one near miss and coincident rows.
            constexpr RetainedRoot rows[]={{30.,5.,.80},{114.,12.,.80},{48.,-18.,.80},
                                           {70.,66.,.80},{114.000001,4.,.80}};
            return rows[i%5];
        }
        const auto& p=Scene.Stones[Reverse ? Scene.Stones.size()-1-i : i];
        return {p.X,p.Y,p.R};
    }
    RetainedRoot Trunk(int i) const
    {
        const auto& p=Scene.Trees[Reverse ? Scene.Trees.size()-1-i : i];
        return {p.X,p.Y,R::SurveyTrunk(p.SX,p.SY,p.SZ,std::abs(std::sin(p.Roll*std::numbers::pi/180.)))};
    }
    RetainedRoot PlantAt(int k,int i) const
    {
        const auto& group=Scene.Plants[k];
        return R::SurveyPlant(k,group[Reverse ? group.Num()-1-i : i]);
    }
};

static void Same(std::span<const Box> a,std::span<const Box> b)
{
    assert(a.size()==b.size());
    for (size_t i=0;i<a.size();++i)
        assert(a[i].MinX==b[i].MinX && a[i].MinY==b[i].MinY &&
            a[i].MaxX==b[i].MaxX && a[i].MaxY==b[i].MaxY);
}

// Optional independent exporter from Tests/Verdant/Terra/CoveMask.cpp.
static void CompareExport(const char* path,std::span<const Box> areas)
{
    std::ifstream file(path);
    std::vector<Box> expected;
    int k;
    double x,y,r;
    while (file>>k>>x>>y>>r) expected.push_back({x-r,y-r,x+r,y+r});
    assert(file.eof());
    std::sort(expected.begin(),expected.end(),[](const Box& a,const Box& b){
        return std::tie(a.MinX,a.MinY,a.MaxX,a.MaxY)<std::tie(b.MinX,b.MinY,b.MaxX,b.MaxY);
    });
    Same(expected,areas);
}

#ifdef BIOSPHERE_TERRA_BED
static void BoundaryTest(const V::World& world,const C::SurveyStamp& stamp,
                         const R::Ticket& ticket,const R::CoveSurvey& snapshot)
{
    using B=C::BoundarySurvey;
    Mesh bed(world);
    std::vector<C::FloorContact> contacts;
    for (int y=B::Bottom;y<B::Bottom+B::Side;++y)
    for (int x=B::Left;x<B::Left+B::Side;++x)
    {
        const double z=world.At(x,y)->ElevationM;
        // Synthetic wet/dry labels only. Live contacts come from Core.
        contacts.push_back({x,y,z*100.,z<=0. ? C::ContactKind::Wet : C::ContactKind::Dry});
    }
    const auto resolve=[&](const C::SurveyStamp& live){
        return snapshot.Resolve(R::StandSurveyKey(ticket,live,true,true));
    };
    C::SurveyInput<Vec> input{stamp,bed.Faces,bed.P,contacts,resolve(stamp),{}};
    assert(!B::Evaluate(&world,stamp,input));
    input.External=std::span<const Box>{};
    auto live=stamp;
    ++live.BuildToken;
    assert(!resolve(live) && !B::Evaluate(&world,live,input));
    live=stamp;
    const auto survey=B::Evaluate(&world,live,input);
    assert(survey && !survey->Stage<Vec>(&world,live,bed.Faces,bed.P));
    live.Base.Approved=live.Base.SurveyComplete=true;
    const auto surface=survey->Stage<Vec>(&world,live,bed.Faces,bed.P);
    assert(surface && resolve(live));
    const auto station=surface->SampleCm(live.Base,5700.,4000.);
    assert(station && station->Refined && std::abs(station->HeightCm-3709.)<1.e-8);
    std::printf("joint_stations=%zu staged_vertices=%zu faces=%zu station_cm=%.3f\n",
        contacts.size(),surface->Positions().size(),surface->Indices().size()/3,station->HeightCm);
    ++live.FootprintRevision;
    assert(!resolve(live) && !survey->Current(&world,live));
    std::vector<Box> crowded(2049-input.Stand->size(),Box{64.,35.,65.,36.});
    input.External=std::span<const Box>(crowded);
    assert(!B::Evaluate(&world,stamp,input));
}
#endif

int main(int argc,char** argv)
{
    const auto w=V::GenerateCove({1166,512.,84.});
    assert(w.Valid() && w.Digest==0x13780f7c);
    PrecisionStand scene(w,[](const auto& site,const auto& height){
        return V::BoulderSupported(8,site,height);
    });
    auto pilot=std::make_unique<R::Pilot>();
    const R::Ticket ticket{{9,7,3,1},w.Digest,1,1,1,R::Revision,w.Producer,R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    FixtureGrant grant;
    const auto contact=[&](const R::Ticket&,const auto& p){
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            const double z=scene.Ground(x,y);
            const double grade=std::hypot(scene.Ground(x+.00001,y)-z,scene.Ground(x,y+.00001)-z)*100000.;
            return R::Contact{z,grade,z>1. && !Submerged(scene,x,y,1.)};
        });
    };
    for (int i=0;i<12000 && pilot->State()!=R::Phase::Ready && pilot->State()!=R::Phase::Fallback;++i)
        pilot->Advance(ticket,w,scene,grant,contact);
    const auto* batch=pilot->Resolve(ticket,scene,grant);
    assert(batch && batch->Trees().size()==28 && batch->Physical==23 && batch->Plants().size()==872);

    const C::SurveyStamp stamp{{{C::Trial,ticket.World,1,1,V::DetailRevision,.95},
        1,129673,257700*3,false,false},5,7,8,true,true,true};
    assert(stamp.Matches(&w,stamp));
    const auto key=R::StandSurveyKey(ticket,stamp,true,true);
    auto otherStamp=stamp;
    otherStamp.OriginalSolo=false;
    assert(!R::StandSurveyKey(ticket,otherStamp,true,true).Valid());
    const Reader held{scene};
    using Clock=std::chrono::steady_clock;
    const auto capture=[&](const Reader& input,bool expect,bool measure=false){
        double peak=0.,total=0.;
        R::CoveCapture work;
        assert(!work.Take(key));
        for (int step=1;step<=800;++step)
        {
            const auto start=Clock::now();
            const auto state=work.Advance(key,batch,input);
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            peak=std::max(peak,ms);
            total+=ms;
            if (state==Stage::Pending) {assert(!work.Take(key));continue;}
            assert(state==(expect ? Stage::Ready : Stage::Rejected));
            auto snapshot=work.Take(key);
            assert(bool(snapshot)==expect && !work.Take(key));
            if (measure)
                std::printf("steps=%d total_ms=%.4f peak_ms=%.4f snapshot_bytes=%zu builder=%zu\n",
                    step,total,peak,snapshot->Bytes(),sizeof(work));
            return snapshot;
        }
        std::abort();
    };
    auto snapshot=capture(held,true,true);
    const auto boxes=snapshot->Resolve(key);
    assert(boxes && boxes->size()==743);
    const auto& n=snapshot->Counts();
    C::Adapter::Mask locked{};
    assert(C::Adapter::Block(locked,*boxes));
    const int blocked=int(std::count(locked.begin(),locked.end(),true));
    std::printf("read=%d rocks=%d trunks=%d retained=%d scarps=%d trees=%d herbs=%d locked=%d/%zu\n",
        n.Read,n.Rocks,n.Trunks,n.Retained,n.Scarps,n.Trees,n.Herbs,blocked,locked.size());
    assert(n.Rocks==8 && n.Trunks==60 && n.Retained==368 && n.Trees==8 && n.Herbs==299);
    assert(blocked==100 && n.Scarps==32);
    if (argc==2) CompareExport(argv[1],*boxes);
#ifdef BIOSPHERE_TERRA_BED
    BoundaryTest(w,stamp,ticket,*snapshot);
#endif
    auto reversed=capture({scene,true},true);
    Same(*boxes,*reversed->Resolve(key));
    auto touched=capture({scene,false,5},true);
    assert(touched->Resolve(key)->size()==747);
    capture({scene,false,3000},false);
    capture({scene,false,0,true},false);
    assert(R::SurveyTrunk(1.,1.,1.,.05)==2.26 && R::SurveyTrunk(2.,2.,1.,.1)>2.26);
    assert(R::SurveyTrunk(1.,1.,2.,.5)>4.33 && R::SurveyTrunk(1.,0.,1.,.1)==0.);

    auto admitted=key;
    admitted.Permit.Approved=admitted.Permit.SurveyComplete=true;
    assert(snapshot->Resolve(admitted));
    const auto stale=[&](const auto& edit){
        auto other=key;
        edit(other);
        assert(!snapshot->Resolve(other));
        R::CoveCapture job;
        assert(job.Advance(key,batch,held)==Stage::Pending);
        assert(job.Advance(other,batch,held)==Stage::Rejected && !job.Take(key));
    };
    stale([](auto& k){k.BuildToken=0;});
    stale([](auto& k){k.FootprintRevision=0;});
    stale([](auto& k){k.CompleteStock=false;});
    stale([](auto& k){k.NoAdditionalPopulations=false;});
    stale([](auto& k){k.BuildToken+=1ull<<32;});
    stale([](auto& k){k.FootprintRevision+=1ull<<32;});
    stale([](auto& k){++k.Input.Edits;});
    stale([](auto& k){++k.Input.Epoch;});
    stale([](auto& k){++k.Input.Serial;});
    stale([](auto& k){++k.Input.World[3];});
    stale([](auto& k){++k.Input.TerrainRevision;});
    stale([](auto& k){++k.Input.Terrain;});
    stale([](auto& k){++k.Permit.Key.WorldId[0];});
    stale([](auto& k){++k.Permit.Key.Overlay;});
    stale([](auto& k){++k.Permit.Key.Exclusions;});
    stale([](auto& k){++k.Permit.Key.Version;});
    stale([](auto& k){k.Permit.Key.WalkGrade=.96;});
    stale([](auto& k){++k.Permit.Key.Patch.X;});
    stale([](auto& k){++k.Permit.GeometryRevision;});
    stale([](auto& k){++k.Permit.Vertices;});
    stale([](auto& k){k.Permit.Indices+=3;});
    R::CoveCapture changed,missing,partial;
    assert(changed.Advance(key,batch,held)==Stage::Pending);
    assert(changed.Advance(key,batch,Reader{scene,false,1})==Stage::Rejected);
    assert(missing.Advance(key,nullptr,held)==Stage::Rejected);
    auto bad=*batch;
    bad.HabitatMix.back().Revision=0;
    assert(partial.Advance(key,&bad,held)==Stage::Rejected);
    R::CoveCapture badCount,outdated;
    bad=*batch;
    ++bad.HabitatMix[4].Counts[0];
    assert(badCount.Advance(key,&bad,held)==Stage::Rejected);
    Stage state=Stage::Pending;
    for (int step=0;state==Stage::Pending && step<800;++step)
        state=outdated.Advance(key,batch,held);
    auto next=key;
    ++next.BuildToken;
    assert(state==Stage::Ready && !outdated.Take(next) && !outdated.Take(key));
    auto& slot=scene.Plants[21];
    slot.Add({{6000.,10.,10.},1.});
    capture(held,false);
    slot.clear();
    auto& floor=scene.Plants[5];
    floor.Add({{NAN,0.,0.},1.});
    capture(held,false);
    pilot.reset();
    Same(*boxes,*snapshot->Resolve(admitted));
    std::puts("Cove survey PASS");
}
