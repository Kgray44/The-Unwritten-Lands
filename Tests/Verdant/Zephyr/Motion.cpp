#include "Verdant/Zephyr/Blade.h"
#include "Verdant/Zephyr/Underlight.h"
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Journey.h"
#include "../Biosphere/WoodlandFixture.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace Z=Verdant::Zephyr;

namespace Seats=Verdant::Arbor::ShedPoints;

static std::uint8_t Profile(unsigned code,unsigned cycle=0)
{
    // Mock Core's display array with alternating compatible variants.
    std::vector<std::uint8_t> matches;
    for (std::size_t i=0;i<std::size(Seats::Forms);++i)
        if (Seats::Forms[i].Code==code) matches.push_back(std::uint8_t(i));
    assert(!matches.empty());
    return matches[cycle%matches.size()];
}

static void SignedSeats()
{
    unsigned samples=0;
    for (const auto& model:Seats::Forms)
    {
        assert(Seats::Find(model.Mesh)==&model);
        for (const auto& point:model.Seats)
        {
            for (double yaw:{90.,-90.,180.,0.})
            {
                const Verdant::Wildwood::Stem tree{9,model.Code,-31.,17.,4.,1.06,yaw};
                const auto p=Z::RestPoint(tree,point);
                const double x=yaw==90. ? -point.Y : yaw==-90. ? point.Y : yaw==180. ? -point.X : point.X;
                const double y=yaw==90. ? point.X : yaw==-90. ? -point.X : yaw==180. ? -point.Y : point.Y;
                assert((p-Z::V{-31.+1.06*x,17.+1.06*y,4.+1.06*point.Z}).Squared()<1.e-20);
                ++samples;
            }
        }
    }
    const Verdant::Wildwood::Stem maple{1,202,0.,0.,0.,1.,0.};
    for (std::uint8_t invalid:{std::uint8_t(255),std::uint8_t(254),Profile(101)})
        assert(!Z::Shed({maple,invalid},0).Active());
    std::printf("profiles=%zu signedSeatTransforms=%u\n",std::size(Seats::Forms),samples);
}

static void ContactCases()
{
    const Z::Surface bed{1.},river{1.25,{0.,0.,1.},{-.65,.23,.6},true};
    auto leaf=Z::Shed({{1,202,0.,0.,0.,1.,0.},Profile(202)},42);
    const auto origin=leaf.P;
    for (int n=0;n<600;++n)
    {
        Z::Move(leaf,{},1./60.);
        Z::Touch(leaf,bed);
        assert(leaf.P.X==origin.X && leaf.P.Y==origin.Y && leaf.P.Z>=bed.Height);
    }
    assert(leaf.State==Z::Phase::Rest);
    Z::Move(leaf,{{6.,0.,0.},.9,0.,.7},1./60.);
    assert(!leaf.Lifted);
    auto sheltered=leaf;
    Z::Touch(sheltered,{1.,{0.,0.,1.},{},false,.12,.0});
    Z::Move(sheltered,{{6.,0.,0.},.9},1./60.);
    assert(!sheltered.Lifted);
    Z::Touch(sheltered,{1.,{0.,0.,1.},{},false,.9,.0});
    Z::Move(sheltered,{{6.,0.,0.},.12},1./60.);
    assert(sheltered.Lifted);
    Z::Pool boot;
    boot.Slots[0]=leaf;
    boot.Brush({}, {1.,0.,0.},1.);
    assert(!boot.Slots[0].Lifted);
    boot.Brush(leaf.P,{1.,0.,0.},1.);
    assert(boot.Slots[0].Lifted && boot.Slots[0].Velocity.X>0.);
    Z::Move(leaf,{{6.,0.,0.},.9},1./60.);
    assert(leaf.Lifted && leaf.P.X>origin.X && leaf.P.Z>1.01);
    Z::Touch(leaf,river);
    const auto start=leaf.P;
    for (int n=0;n<60;++n)
    {
        Z::Move(leaf,{{11.,0.,0.},1.},1./60.);
        Z::Touch(leaf,river);
    }
    assert(leaf.State==Z::Phase::Float && (leaf.P-start-Z::V{-.65,.23,0.}).Squared()<1.e-20);
    auto retreat=leaf;
    Z::Touch(retreat,bed);
    assert(retreat.State==Z::Phase::Air && retreat.P.Z==leaf.P.Z);
    Z::Move(retreat,{},1./60.);
    assert(retreat.P.Z<leaf.P.Z && retreat.P.Z>bed.Height);
    Z::Touch(leaf,{1.26});
    assert(leaf.State==Z::Phase::Rest && leaf.Velocity.Squared()==0.);
}

static void Projection()
{
    const Z::Framing lens{{},{1.,0.,0.},{0.,1.,0.},{0.,0.,1.},1.};
    Z::Flake drop;
    drop.P={3.,0.,0.};
    Z::Drip(drop);
    drop.Velocity.Z=-4.;
    assert(lens.Contains(Z::Blade(drop,1.)));
    assert(!lens.Contains(Z::Blade(drop,.005)));
    drop.P={3.,0.,1.8};
    assert(!lens.Contains(Z::Blade(drop,1.)));
    drop.P={3.,3.2,0.};
    assert(!lens.Contains(Z::Blade(drop,1.)));
    drop.P={-3.,0.,0.};
    assert(!lens.Contains(Z::Blade(drop,1.)));
}

static void BendAndStrand()
{
    const Z::Surface stream{1.,{0.,0.,1.},{1.,0.,0.},true};
    const Z::Surface pool{1.,{0.,0.,1.},{},true};
    const Z::Surface shore{1.01};
    const Z::Breeze gust{{6.,0.,0.},.9};
    for (double side:{-1.,1.})
    {
        Z::Flake leaf;
        leaf.Life=12.;
        leaf.Tint=.53;
        Z::Touch(leaf,stream);
        auto bend=stream;
        bend.Current={0.,side,0.};
        Z::Touch(leaf,bend);
        assert(leaf.Angle==0. && leaf.Turn*side>1.);
        for (int n=0;n<12;++n)
        {
            Z::Move(leaf,gust,1./24.);
            Z::Touch(leaf,bend);
        }
        assert(leaf.Angle*side>.91 && std::abs(leaf.Turn)<.06);
        assert(std::abs(leaf.P.Y-side*.5)<1.e-10 && leaf.P.X==0.);
        Z::Touch(leaf,pool);
        const auto still=leaf;
        Z::Move(leaf,gust,1./24.);
        assert((leaf.P-still.P).Squared()==0. && leaf.Angle==still.Angle);
        Z::Touch(leaf,shore);
        for (int n=0;n<24;++n)
        {
            Z::Move(leaf,gust,1./24.);
            Z::Touch(leaf,shore);
        }
        assert(leaf.State==Z::Phase::Rest && !leaf.Lifted && leaf.Cling>0.);
        auto tide=stream;
        tide.Height=1.02;
        Z::Touch(leaf,tide);
        assert(leaf.State==Z::Phase::Float && leaf.Velocity.X==1.);
        Z::Touch(leaf,shore);
        for (int n=0;n<90 && !leaf.Lifted;++n)
        {
            Z::Move(leaf,gust,1./24.);
            Z::Touch(leaf,shore);
        }
        assert(leaf.Lifted && leaf.State==Z::Phase::Air && leaf.P.Z>shore.Height);
    }
}

static void Conditions()
{
    Z::Patch site{.1,.9,.8,.43,13.,.3,.2,80.};
    using Z::Kind;
    const Z::Breeze mild{{3.,2.,0.},.3},gale{{8.,1.,0.},.77};
    assert(Z::Activity(site,mild,true,false,.72)==Kind::Tuft);
    assert(Z::Activity(site,mild,true,false,.22)==Kind::Pollen);
    assert(!Z::Activity(site,mild,false,false,.22));
    assert(!Z::Activity(site,{},true,false,.22));
    assert(Z::Activity(site,mild,true,true,.22)==Kind::Gnat);
    assert(!Z::Activity(site,gale,true,true,.22));
    auto lee=site;
    lee.Shelter=.8;
    lee.Shade=.74;
    lee.Moisture=.56;
    const Z::Breeze wind{{7.,1.,0.},.6,0.,.42};
    assert(Z::Activity(lee,wind,true,false,.12)==Kind::Gnat);
    assert(!Z::Activity(lee,wind,false,false,.12));
    lee.Shelter=0.;
    assert(!Z::Activity(lee,wind,true,false,.12));
    // Shifting inside one cell cannot tug a hatch along with the camera.
    assert((Z::Pocket({.1,.19,1.6},21,8)-Z::Pocket({.8,1.1,2.2},21,8)).Squared()==0.);
    Z::Flake hovering;
    hovering.Type=Kind::Gnat;
    hovering.P=hovering.Anchor={1.,2.,1.43};
    hovering.Shelter=.8;
    hovering.Life=6.;
    for (int i=0;i<96;++i)
    {
        Z::Move(hovering,wind,1./24.);
        assert((hovering.P-hovering.Anchor).Squared()<.38);
    }
    assert(hovering.Life==6.);
    Z::Move(hovering,{{7.,1.,0.},.5,.6,.62},1./24.);
    assert(hovering.Life<5.);
    site.Shade=.48;
    assert(Z::Activity(site,mild,true,false,.22)==Kind::Dust);
    assert(!Z::Activity(site,{{3.,2.,0.},.3,0.,.15},true,false,.22));
    site.Exposure=.8;
    site.Bedrock=.7;
    assert(Z::Activity(site,gale,true,false,.22)==Kind::Grit);
    assert(!Z::Activity(site,{{8.,1.,0.},.77,.65,.2},true,false,.22));
    Z::Pool pool;
    auto leaf=Z::Shed({{1,202,0.,0.,0.,1.,0.},Profile(202)},42);
    leaf.Age=1.;
    leaf.P={.7,0.,0.};
    leaf.State=Z::Phase::Rest;
    assert(pool.Admit(leaf));
    leaf.State=Z::Phase::Air;
    leaf.P={4.,0.,0.};
    assert(pool.Admit(leaf));
    leaf.P={1.,0.,0.};
    assert(pool.Admit(leaf) && pool.Admit(leaf));
    const Z::DrawList reduced(pool,{},2);
    assert(reduced.Count==2 && reduced.Items[0].Slot==2 && reduced.Items[1].Slot==3);
    assert(!Z::DrawList(pool,{},0).Count);
    assert(Z::DrawList(pool,{},24).Count==4);
    leaf.Type=Kind::Gnat;
    leaf.Parent=0;
    assert(pool.Admit(leaf));
    pool.Brush({.9,0.,0.},{1.,0.,0.},1.);
    assert(pool.Slots[4].Velocity.Z>0.);
    Z::Flake bead=Z::Shed({{42,102,0.,0.,0.,1.,0.},Profile(102)},18);
    Z::Drip(bead);
    const auto start=bead.P;
    for (int i=0;i<150 && bead.Active();++i)
    {
        Z::Move(bead,{},1./60.);
        assert(bead.P.X==start.X && bead.P.Y==start.Y && bead.P.Z<start.Z);
        Z::Touch(bead,{});
    }
    assert(!bead.Active());
}

static void CreekRun(const WoodlandFixture& land,const W::Canopy& stand,const W::World& world,
                     const std::set<std::uint64_t>& ids,Z::Profiles profiles)
{
    auto contact=[&](Z::V p)->std::optional<Z::Surface>
    {
        const auto r=land.River.Vertex(land.Field,p.X,p.Y,land.Base(p.X,p.Y));
        Z::Surface hit{r.Bed};
        if (r.Depth>0.)
        {
            hit.Height+=r.Depth;
            hit.Water=hit.Creek=true;
            hit.Depth=r.Depth;
            hit.Current={r.VX,r.VY,0.};
        }
        return hit;
    };
    // Mirror the survey rock and offsets of BookRoute Boil with fitted Rill
    // vertices. Only native Core can verify the triangle, sweep and actual view.
    const Z::V wake{14.7551,-46.2593,0.};
    double best=6.15;
    Z::Framing upstream;
    for (int k=3;k+3<land.Course.Num();++k)
    {
        const auto delta=land.Course[k+1]-land.Course[k-1];
        const Z::V along=Z::V{delta.X,delta.Y,0.}.Unit();
        const Z::V side{-along.Y,along.X,0.};
        const auto& path=land.River.Path[k];
        for (int j=-2;j<=2;++j)
        {
            Z::V p=Z::V{path.X,path.Y,0.}+side*(.44*j);
            const double score=(p-wake).Squared();
            if (score>=best) continue;
            const auto hit=*contact(p);
            if (hit.Depth<.055 || hit.Height<2.) continue;
            p.Z=hit.Height;
            const auto eye=p+along*2.6+side*.98+Z::V{0.,0.,1.32};
            const auto aim=(p-eye).Unit();
            const auto right=Z::V{0.,0.,1.}.Cross(aim).Unit();
            upstream={eye,aim,right,aim.Cross(right),1.};
            best=score;
        }
    }
    assert(upstream.HalfWidth>0.);
    Z::Pool channel;
    Z::Underlight riparian;
    unsigned arrived=0,framed=0;
    for (int i=0;i<1440;++i)
    {
        const Z::Breeze wind{{3.,0.,0.},.48};
        const auto extra=riparian.Advance(channel,world,stand,profiles,upstream.Eye,wind,1./24.,contact,[]{return true;});
        const auto frame=channel.Advance(stand,profiles,upstream.Eye,wind,1./24.,contact);
        assert(extra.Queries+frame.Queries<=25 && extra.Reads+frame.Reads<=432);
        arrived+=extra.WaterEntries;
        const Z::DrawList draw(channel,upstream.Eye,24);
        for (unsigned n=0;n<draw.Count;++n)
        {
            const auto& f=channel.Slots[draw.Items[n].Slot];
            if (f.State!=Z::Phase::Float) continue;
            if (upstream.Contains(Z::Blade(f,draw.Items[n].Scale))) {++framed;break;}
        }
    }
    std::printf("Fitted wake eye=%.2f,%.2f,%.2f arrived=%u projectedFrames=%u/1440\n",
                upstream.Eye.X,upstream.Eye.Y,upstream.Eye.Z,arrived,framed);
    unsigned reads=0;
    Z::Surface invalid{3.,{0.,0.,1.},{.2,.3,0.},true};
    invalid.Depth=.4;
    assert(!Z::WashIn(stand,profiles,{},invalid,123,reads).Active());
    invalid.Creek=true;
    invalid.Depth=.02;
    assert(!Z::WashIn(stand,profiles,{},invalid,123,reads).Active());
    invalid.Depth=.4;
    invalid.Current={};
    assert(!Z::WashIn(stand,profiles,{},invalid,123,reads).Active() && !reads);
    Z::Pool edge;
    Z::Flake twig;
    twig.Type=Z::Kind::Twig;
    twig.ArrivedByWater=true;
    twig.Life=6.;
    twig.P={0.,0.,3.};
    const Z::V eyeLine{4.,0.,3.},current{1.,0.,0.};
    assert(Z::EntryOpen(edge,twig.P,eyeLine,current));
    assert(!Z::EntryOpen(edge,twig.P,{2.,0.,3.},current));
    assert(!Z::EntryOpen(edge,twig.P,eyeLine,current*(-1.)));
    assert(edge.Admit(twig) && !Z::EntryOpen(edge,twig.P,eyeLine,current));
    assert(edge.Admit(twig) && edge.Admit(twig));
    assert(!Z::EntryOpen(edge,{-2.,0.,3.},eyeLine,current));
    twig.Velocity=current;
    Z::Move(twig,{{0.,9.,0.},1.},.05);
    assert(twig.Velocity.X==1. && twig.Velocity.Y==0. && twig.Velocity.Z<-.49);
    unsigned visits=0,twigs=0,foliage=0,flowFrames=0,peak=0,banked=0,entries=0;
    for (int k=5;k<land.Course.Num();k+=23)
    {
        const auto& station=land.River.Path[k];
        if (station.Z<1.2) continue;
        ++visits;
        Z::V eye{station.X,station.Y,station.Z+1.6};
        Z::Pool pool;
        Z::Underlight ambient;
        for (int n=0;n<3600;++n)
        {
            const Z::Breeze breeze{{3.,0.,0.},.48};
            const auto extra=ambient.Advance(pool,world,stand,profiles,eye,breeze,1./60.,contact,[]{return true;});
            const auto frame=pool.Advance(stand,profiles,eye,breeze,1./60.,contact);
            assert(extra.Reads<=216 && extra.Queries+frame.Queries<=25);
            banked+=frame.Settled;
            entries+=extra.WaterEntries;
            unsigned live=0;
            for (const auto& f:pool.Slots) if (f.ArrivedByWater)
            {
                ++live;
                assert(ids.contains(f.Parent));
                if (f.Age<.02)
                {
                    if (f.Type==Z::Kind::Twig) ++twigs;
                    else ++foliage;
                }
                if (f.State==Z::Phase::Float)
                {
                    const auto hit=*contact(f.P);
                    assert(hit.Water && std::abs(f.P.Z-hit.Height-.005)<1.e-8);
                    assert((hit.Current-f.Velocity).Squared()<1.e-16);
                    ++flowFrames;
                }
            }
            assert(live<=3);
            peak=std::max(live,peak);
        }
    }
    std::printf("Wildwood creek stations=%u twigs=%u otherDrift=%u floatingParticleFrames=%u peakDebris=%u settled=%u\n",
                visits,twigs,foliage,flowFrames,peak,banked);
    assert(visits>0 && twigs && foliage && flowFrames && entries==twigs+foliage);
}

#include "Response.h"

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
#ifdef _MSC_VER
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0,_WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    SignedSeats();
    ContactCases();
    Projection();
    Pollination();
    BendAndStrand();
    Conditions();
    namespace J=Verdant::CoveSelection;
    auto world=J::ForestFor({J::Wildwood.Seed,512.,84.},J::Wildwood.Digest);
    WoodlandFixture fixture(world);
    W::BeltMix belt;
    assert(belt.Build(world,double(.64f),[&](double x,double y,double r){return fixture.Clear(x,y,r);},true));
    W::Canopy stand;
    std::set<std::uint64_t> ids;
    for (const auto& row:belt.Rows())
    {
        assert(stand.Add(row.Tree));
        ids.insert(row.Tree.Id);
    }
    assert(stand.Freeze(world) && stand.Count()==8922);
    const auto digest=stand.Snapshot();
    unsigned shapes[4]{},frames=0,peak=0,peakReads=0,sheds=0,shown=0;
    std::vector<std::uint8_t> profiles(stand.Count(),255);
    const auto tree=*stand.Parent(0);
    const Z::V centre{tree.X,tree.Y,tree.Z+1.};
    unsigned misses=0;
    assert(!Z::Select(stand,{},centre,2,misses) && !misses);
    assert(!Z::Select(stand,profiles,centre,2,misses));
    profiles[0]=Profile(tree.Form);
    const auto one=Z::Select(stand,profiles,centre,2,misses);
    assert(one && one->Tree.Id==tree.Id);
    assert(!Z::Select(stand,Z::Profiles(profiles).first(1),centre,2,misses));
    for (std::size_t i=0;i<stand.Count();++i) profiles[i]=Profile(stand.Parent(i)->Form,unsigned(i));
    HabitatMinute(stand,world,profiles);
    FootContact(stand,world,profiles);
    CreekRun(fixture,stand,world,ids,profiles);
    // Use the same actual near-ground draws and weather for both climate
    // snapshots. Only the regional baseline temperature is changed.
    auto cold=Verdant::Ecoregions::Defaults;
    cold.Wildwood.OffsetC=-15.f;
    assert(cold.Valid());
    unsigned warmSites=0;
    Z::Pool vacant;
    auto surface=[&](Z::V q)->std::optional<Z::Surface>{
        const auto s=world.At(q.X,q.Y);
        if (!s) return {};
        return Z::Surface{s->ElevationM,{s->NormalX,s->NormalY,s->NormalZ}};
    };
    for (std::size_t i=0;i<stand.Count();i+=13)
    {
        const auto p=*stand.Parent(i);
        const Z::V eye{p.X,p.Y,p.Z+1.65};
        const Z::Breeze breeze{{2.,0.,0.},.25,0.,0.};
        Z::Frame a{},b{};
        const auto key=Coast::Scramble(unsigned(p.Id));
        const auto warm=Z::Nearby(world,stand,profiles,vacant,eye,breeze,true,key,surface,a);
        const auto frozen=Z::Nearby(world,stand,profiles,vacant,eye,breeze,true,key,surface,b,cold);
        assert(!frozen.Active() && a.Queries==b.Queries);
        if (warm.Active()) ++warmSites;
    }
    assert(warmSites>0);
    std::printf("Ambient field draws temperate=%u cold=0\n",warmSites);
    // World-anchored origins and vertical movement at standing camera height.
    // Test a 60 s interval at the editor route cadence with no look-dependent input.
    unsigned tufts=0,midge=0,eyeBand=0,drifted=0;
    for (std::size_t k=0;k<stand.Count();k+=401)
    {
        const auto p=*stand.Parent(k);
        const Z::V eye{p.X+.9,p.Y,p.Z+1.58};
        Z::Pool meadow;
        Z::Underlight airLife;
        for (int n=0;n<1440;++n)
        {
            const Z::Breeze wind{{3.,.5,0.},.52+.39*std::sin(n*.053),0.,0.};
            const auto activityFrame=airLife.Advance(meadow,world,stand,profiles,eye,wind,1./24.,surface,[]{return true;});
            const auto frame=meadow.Advance(stand,profiles,eye,wind,1./24.,surface);
            assert(activityFrame.Queries+frame.Queries<=25 && activityFrame.Emitted+frame.Emitted<=2);
            unsigned cluster=0;
            for (const auto& a:meadow.Slots)
            {
                if (!a.Active() || (a.Type!=Z::Kind::Tuft && a.Type!=Z::Kind::Gnat)) continue;
                if (a.Type==Z::Kind::Gnat) ++cluster;
                if (a.Age<.05)
                {
                    if (a.Type==Z::Kind::Tuft) ++tufts;
                    else ++midge;
                }
                if (std::abs(a.P.Z-eye.Z)<.42 && Z::Visibility(a,eye)>.4)
                {
                    ++eyeBand;
                    if (a.Type==Z::Kind::Tuft && a.P.X>a.Anchor.X+.45) ++drifted;
                }
            }
            assert(cluster<=4);
        }
    }
    std::printf("sheltered births tuft=%u gnat=%u eyeBand=%u downwindTufts=%u\n",tufts,midge,eyeBand,drifted);
    assert(tufts && midge && eyeBand && drifted);
    unsigned shedWet=0,shedDry=0,landed=0,settled=0,released=0,nearEye=0;
    unsigned activity[int(Z::Kind::Bee)+1]{},contacts=0,maxContacts=0,airborneFrames=0;
    for (std::size_t k=0;k<stand.Count();++k)
    {
        const auto s=*stand.Parent(k);
        const auto f=Z::Shed({s,profiles[k]},unsigned(k));
        bool occupied=false;
        for (const auto& point:Seats::Forms[profiles[k]].Seats)
            if ((Z::RestPoint(s,point)-f.P).Squared()<1.e-20) occupied=true;
        assert(occupied);
        assert(f.Parent==s.Id && f.P.Z>s.Z);
        const auto* art=Art::Find(s.Form);
        assert(std::hypot(f.P.X-s.X,f.P.Y-s.Y)<art->CrownM*s.Scale);
        ++shapes[int(f.Type)];
        const auto blade=Z::Blade(f,1.);
        for (int j=1;j<=Z::Rim;++j)
        {
            const auto& q=blade[j];
            assert(std::abs(q.Normal.Squared()-1.)<1.e-9);
            const auto area=(q.Point-blade[0].Point).Cross(blade[j%Z::Rim+1].Point-blade[0].Point);
            assert(area.Squared()>1.e-18);
        }
        if (k%743) continue;
        const Z::V eye{s.X+1.,s.Y,s.Z+1.65};
        Z::Pool pool;
        Z::Underlight ambient;
        double rain=0.;
        auto floor=[&](Z::V p)->std::optional<Z::Surface>
        {
            const auto site=world.At(p.X,p.Y);
            if (!site) return {};
            return Z::Surface{site->ElevationM,{site->NormalX,site->NormalY,site->NormalZ},{},false,-1.,rain};
        };
        for (int i=0;i<3600;++i)
        {
            // Three-second rain ramps, a wet floor after clearing, then dry gusts.
            rain=Coast::Ramp(0.,180.,i)*(1.-Coast::Ramp(600.,780.,i));
            const Z::Breeze air{{3.,1.,0.},.48+.35*std::sin(i*.02),rain,i<1800 ? .75 : 0.};
            const auto extras=ambient.Advance(pool,world,stand,profiles,eye,air,1./60.,floor,[]{return true;});
            auto frame=pool.Advance(stand,profiles,eye,air,1./60.,floor);
            assert(extras.Queries<=1 && extras.Reads<=216 && extras.Emitted<=1);
            (rain>0. ? shedWet : shedDry)+=extras.Drips;
            landed+=frame.Impacts;
            settled+=frame.Settled;
            released+=frame.Released;
            ++frames;
            contacts+=frame.Queries+extras.Queries;
            maxContacts=std::max(maxContacts,frame.Queries+extras.Queries);
            const Z::DrawList selection(pool,eye,Z::Pool::Budget);
            bool airborne=false;
            for (unsigned j=0;j<selection.Count;++j)
            {
                const auto& f=pool.Slots[selection.Items[j].Slot];
                if (f.Parent && f.Type!=Z::Kind::Drop && f.State==Z::Phase::Air) airborne=true;
            }
            airborneFrames+=unsigned(airborne);
            peak=std::max(peak,frame.Alive);
            peakReads=std::max(peakReads,frame.Reads+extras.Reads);
            sheds+=frame.Emitted+extras.Emitted;
            assert(frame.Alive<=Z::Pool::Budget && frame.Queries<=Z::Pool::Budget && frame.Reads<=216);
            for (const auto& f:pool.Slots) if (f.Active())
            {
                ++activity[int(f.Type)];
                if (f.Type<=Z::Kind::Drop) assert(ids.contains(f.Parent));
                assert(f.P.Z>=floor(f.P)->Height);
                if (f.Type==Z::Kind::Drop)
                {
                    assert(i<2750);
                    if (i>=780 && std::abs(f.P.Z-eye.Z)<.6 && Z::Visibility(f,eye)>.25) ++nearEye;
                }
                if (Z::Visibility(f,eye)>.1) ++shown;
            }
        }
        assert(!pool.Advance(stand,profiles,eye,{},.01,[](Z::V){return std::optional<Z::Surface>{};}).Alive);
    }
    std::printf("rain=%u after=%u impacts=%u settled=%u lifted=%u afterEyeBand=%u\n",
                shedWet,shedDry,landed,settled,released,nearEye);
    assert(shedWet && shedDry && landed && settled && released && nearEye);
    // Wet ground with no intercepted rain cannot generate a drip.
    Z::Pool dry;
    Z::Underlight dew;
    for (int i=0;i<1440;++i)
    {
        const Z::Breeze air{{1.,0.,0.},.7,0.,1.};
        assert(!dew.Advance(dry,world,stand,profiles,centre,air,1./24.,surface,[]{return true;}).Drips);
        dry.Advance(stand,profiles,centre,air,1./24.,surface);
    }
    // The HighFork release is outside the visible sphere until it falls.
    const auto* high=Seats::Find("SM_Folia_HighFork");
    assert(high);
    Z::Pool overhead;
    overhead.Delay=3.;
    Z::Flake drip;
    drip.Parent=1;
    drip.P=Z::RestPoint({1,202,0.,0.,0.,1.,0.},high->Seats[2]);
    Z::Drip(drip);
    assert(overhead.Admit(drip));
    const Z::V walker{drip.P.X-4.5,drip.P.Y,1.65};
    bool entered=false;
    for (int i=0;i<120;++i)
    {
        overhead.Advance(stand,profiles,walker,{},1./60.,[](Z::V){return std::optional{Z::Surface{}};});
        if (Z::DrawList(overhead,walker,24).Count) entered=true;
    }
    assert(entered && !overhead.Slots[0].Active());
    Z::Pool distant;
    distant.Delay=1.;
    auto needle=Z::Shed({{1,101,0.,0.,0.,1.,0.},Profile(101)},1);
    needle.P={6.,0.,1.};
    assert(distant.Admit(needle));
    const auto hidden=distant.Advance(stand,profiles,{}, {},.01,[](Z::V){return std::optional<Z::Surface>{};});
    assert(!hidden.Queries && !hidden.Alive);
    assert(activity[int(Z::Kind::Drop)] && airborneFrames && maxContacts<=25);
    std::printf("contacts=%u peakContacts=%u framesWithAirborneCrownMaterial=%u\n",contacts,maxContacts,airborneFrames);
    std::printf("particle frames drops=%u tufts=%u pollen=%u dust=%u grit=%u gnats=%u\n",
                activity[int(Z::Kind::Drop)],activity[int(Z::Kind::Tuft)],activity[int(Z::Kind::Pollen)],
                activity[int(Z::Kind::Dust)],activity[int(Z::Kind::Grit)],activity[int(Z::Kind::Gnat)]);
    for (auto n:shapes) assert(n>0);
    unsigned reads=0;
    assert(!Z::Select(stand,profiles,{510.,510.,0.},0,reads));
    assert(stand.Snapshot()==digest && peak && shown && sheds);
    std::printf("PASS Wildwood parents=%zu maple=%u birch=%u needle=%u samara=%u frames=%u emitted=%u peakLive=%u peakReads=%u visibleParticleFrames=%u\n",
        stand.Count(),shapes[0],shapes[1],shapes[2],shapes[3],frames,sheds,peak,peakReads,shown);
}
