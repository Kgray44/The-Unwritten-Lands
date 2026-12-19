#include "Verdant/Zephyr/Blade.h"
#include "Verdant/Zephyr/Underlight.h"
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Journey.h"
#include "../Biosphere/WoodlandFixture.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace Z=Verdant::Zephyr;

static void ContactCases()
{
    const Z::Surface bed{1.},river{1.25,{0.,0.,1.},{-.65,.23,.6},true};
    auto leaf=Z::Shed({1,202,0.,0.,0.,1.,0.},42);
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
    site.Shade=.48;
    assert(Z::Activity(site,mild,true,false,.22)==Kind::Dust);
    site.Exposure=.8;
    site.Bedrock=.7;
    assert(Z::Activity(site,gale,true,false,.22)==Kind::Grit);
    assert(!Z::Activity(site,{{8.,1.,0.},.77,.65,.2},true,false,.22));
    Z::Pool pool;
    auto leaf=Z::Shed({1,202,0.,0.,0.,1.,0.},42);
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
    Z::Flake bead=Z::Shed({42,102,0.,0.,0.,1.,0.},18);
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

int main()
{
#ifdef _MSC_VER
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0,_WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    ContactCases();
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
    unsigned activity[10]{},contacts=0,maxContacts=0,airborneFrames=0;
    for (std::size_t k=0;k<stand.Count();++k)
    {
        const auto s=*stand.Parent(k);
        const auto f=Z::Shed(s,unsigned(k));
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
        auto floor=[&](Z::V p)->std::optional<Z::Surface>
        {
            const auto site=world.At(p.X,p.Y);
            if (!site) return {};
            return Z::Surface{site->ElevationM,{site->NormalX,site->NormalY,site->NormalZ}};
        };
        for (int i=0;i<3600;++i)
        {
            const Z::Breeze air{{3.,1.,0.},.48+.35*std::sin(i*.02),i<600 ? .95 : 0.,i<1200 ? .75 : 0.};
            const auto extras=ambient.Advance(pool,world,stand,eye,air,1./60.,floor,[]{return true;});
            auto frame=pool.Advance(stand,eye,air,1./60.,floor);
            assert(extras.Queries<=1 && extras.Reads<=216 && extras.Emitted<=1);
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
                if (f.Type==Z::Kind::Drop) assert(i<1350);
                if (Z::Visibility(f,eye)>.1) ++shown;
            }
        }
        assert(!pool.Advance(stand,eye,{},.01,[](Z::V){return std::optional<Z::Surface>{};}).Alive);
    }
    Z::Pool distant;
    distant.Delay=1.;
    auto needle=Z::Shed({1,101,0.,0.,0.,1.,0.},1);
    needle.P={6.,0.,1.};
    assert(distant.Admit(needle));
    const auto hidden=distant.Advance(stand,{}, {},.01,[](Z::V){return std::optional<Z::Surface>{};});
    assert(!hidden.Queries && !hidden.Alive);
    assert(activity[4] && airborneFrames && maxContacts<=25);
    std::printf("contacts=%u peakContacts=%u framesWithAirborneCrownMaterial=%u\n",contacts,maxContacts,airborneFrames);
    std::printf("particle frames drops=%u tufts=%u pollen=%u dust=%u grit=%u gnats=%u\n",
                activity[4],activity[5],activity[6],activity[7],activity[8],activity[9]);
    for (auto n:shapes) assert(n>0);
    unsigned reads=0;
    assert(!Z::Select(stand,{510.,510.,0.},0,reads));
    assert(stand.Snapshot()==digest && peak && shown && sheds);
    std::printf("PASS Wildwood parents=%zu maple=%u birch=%u needle=%u samara=%u frames=%u emitted=%u peakLive=%u peakReads=%u visibleParticleFrames=%u\n",
        stand.Count(),shapes[0],shapes[1],shapes[2],shapes[3],frames,sheds,peak,peakReads,shown);
}
