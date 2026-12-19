// Offline integration on Core 488b3c1f. Use YoungReceipt plus Probe.inl,
// StandView.inl, the uninstrumented original WoodlandFloor and Belt.h.
#include <memory>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <type_traits>
#include <string>
#include <set>
#include "InitialFloor.h"
#include "Verdant/Journey.h"
// UE reserves all three function-like macros. A local lambda called
// through one of them can silently skip a real admission calculation.
#define check(...) static_assert(false,"check macro in portable growth")
#define ensure(...) static_assert(false,"ensure macro in portable growth")
#define verify(...) static_assert(false,"verify macro in portable growth")
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Biosphere/Brakes.h"
#ifdef BIOSPHERE_GAP
#include "Verdant/Biosphere/GapSaplings.h"
#ifdef BIOSPHERE_RENEWAL
#include "Verdant/Biosphere/Renewal.h"
#ifdef BIOSPHERE_CANOPY_LAYER
#include "Verdant/Biosphere/CanopyLayer.h"
#ifdef BIOSPHERE_EVENT_PREVIEW
#include "Verdant/Biosphere/EventRights.h"
#ifdef BIOSPHERE_RELEASE134
#ifdef BIOSPHERE_SPRAYS
#include "Verdant/Biosphere/Sprays.h"
#elif defined(BIOSPHERE_PRIORITY)
#include "Verdant/Biosphere/FirstShelter.h"
#else
#include "Verdant/Biosphere/ReleaseGrowth.h"
#endif
#endif
#ifdef BIOSPHERE_COMPACT
#include "Verdant/Biosphere/CompactGrowth.h"
#endif
#endif
#ifdef BIOSPHERE_RIPARIAN
#include "Verdant/Biosphere/RiparianStand.h"
#endif
#endif
#endif
#include "Verdant/Arbor/StandMeshes.h"
#endif
#undef verify
#undef ensure
#undef check
#include "Verdant/Arbor/Underspray.h"

namespace
{
namespace Route=Verdant::CoveSelection;
#ifdef BIOSPHERE_CANOPY_LAYER
std::unique_ptr<W::BeltMix> mixedDeck;
#endif
#include "Probe.inl"
#include "StandView.inl"
#ifdef BIOSPHERE_COPPICE
#include "Coppice.inl"
#endif

std::vector<W::Belt::Row> reference;

[[maybe_unused]] void VerifyMix(std::span<const W::Belt::Row> next)
{
    assert(next.size()==reference.size());
    std::map<WoodlandFixture::Cell,std::vector<const W::Stem*>> index;
    unsigned changes=0;
    for (std::size_t k=0;k<next.size();++k)
    {
        const auto& r=next[k];
        const auto& old=reference[k];
        const auto& p=r.Tree;
        const auto& q=old.Tree;
        assert(p.Id==q.Id && p.X==q.X && p.Y==q.Y && p.Z==q.Z && p.Scale==q.Scale && p.Yaw==q.Yaw);
        assert(r.Slope==old.Slope && r.Original==old.Original);
        assert(r.Growth.Exposure==old.Growth.Exposure && r.Growth.Maturity==old.Growth.Maturity);
        if (p.Form!=q.Form)
        {
            assert(!r.Original && r.Slope && q.Form==101);
            const auto& a=*Art::Find(p.Form);
            assert(a.RootM<=1.15 && a.TrunkRadiusM==.16 && a.TrunkHeightM==4.67);
            assert(a.Intent==Art::Collision::ExistingProxy);
            ++changes;
        }
        index[WoodlandFixture::KeyAt(p.X,p.Y)].push_back(&p);
    }
    assert(changes);
    for (const auto& r:next)
    {
        if (!r.Slope || r.Tree.Form==101) continue;
        const auto& p=r.Tree;
        const auto& a=*Art::Find(p.Form);
        const auto [u,v]=WoodlandFixture::KeyAt(p.X,p.Y);
        for (int j=v-1;j<=v+1;++j)
        for (int i=u-1;i<=u+1;++i)
        {
            const auto it=index.find({i,j});
            if (it==index.end()) continue;
            for (const auto* q:it->second)
            {
                if (q->Id==p.Id) continue;
                const auto& b=*Art::Find(q->Form);
                const double gap=b.Intent==Art::Collision::ExistingProxy ? .46 : .36;
                assert(std::hypot(p.X-q->X,p.Y-q->Y)>=gap*(a.CrownM*p.Scale+b.CrownM*q->Scale));
            }
        }
    }
}

template<class Plan>
void Prepare(const W::World& w,WoodlandFixture& s)
{
#ifdef BIOSPHERE_CANOPY_LAYER
    static_assert(std::is_same_v<Plan,W::BeltMix>);
    mixedDeck=std::make_unique<Plan>();
    auto& plan=*mixedDeck;
#else
    Plan plan;
#endif
    const auto clear=[&](double x,double y,double r){return s.Clear(x,y,r);};
    const auto start=Clock::now();
    assert(plan.Build(w,.64f,clear,true));
    std::printf("tree_ms=%.3f ",Milliseconds(start));
    const auto rows=plan.Rows();
    std::string name=w.Digest==Route::Ridge.Digest ? "Ridge" : w.Digest==Route::Corrie.Digest ? "Corrie" : "Wildwood";
    if constexpr (std::is_same_v<Plan,W::BeltMix>)
    {
#ifdef BIOSPHERE_COPPICE
        TraceFern(w,rows);
#else
        VerifyMix(rows);
#endif
        const auto& a=plan.Stats();
        std::printf("slope=%u gale=%u vault=%u reach=%u lantern=%u widerVeto=%u\n",
                    a.Slopes,a.Gale,a.Vault,a.Reach,a.Lantern,a.WiderVeto);
        name+="Mixed";
    }
    else
    {
        reference.assign(rows.begin(),rows.end());
        name+="Slope";
    }
    std::ofstream csv(name+".csv");
    csv<<"Id,Form,X,Y,Z,Scale,Yaw,Original,Slope,HeightGrade,Exposure,Maturity,Crown,Root,Body,Moisture,ChannelM,Soil\n"
       <<std::setprecision(17);
    s.Parents.clear();
    s.Identity=14695981039346656037ull;
    for (const auto& r:rows)
    {
        const auto& p=r.Tree;
        s.Parents.push_back(p);
        const auto* crown=Art::CrownFor(p.Form,p.Id);
        const auto key=p.Form*4+(crown ? crown->Slot : 0u);
        s.Identity=((s.Identity^p.Id)*1099511628211ull^key)*1099511628211ull;
        const auto& a=*Art::Find(p.Form);
        const auto it=w.At(p.X,p.Y).value();
        csv<<p.Id<<','<<p.Form<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Scale<<','<<p.Yaw<<','
           <<r.Original<<','<<r.Slope<<','<<std::tan(it.SlopeRad)<<','<<r.Growth.Exposure<<','<<r.Growth.Maturity
           <<','<<a.CrownM*p.Scale<<','<<a.RootM*p.Scale<<','<<(a.Intent==Art::Collision::ExistingProxy)<<','
           <<it.Moisture<<','<<it.ChannelM<<','<<it.Soil<<'\n';
    }
    csv.close();
    assert(csv);
}
// Raw dry node cm in row-major order. The litter field is sampled on the
// existing 2 m grid. Neither can authorize any root or water contact.
void Fields(const std::string& name,const W::World& w,const W::Canopy& trees)
{
    std::ofstream heights(name+"Cm.bin",std::ios::binary);
    for (const auto& n:w.Nodes)
        heights.write(reinterpret_cast<const char*>(&n.Cm),sizeof(n.Cm));
    heights.close();
#ifdef BIOSPHERE_CANOPY_LAYER
    std::ofstream light(name+"Sun.rgba",std::ios::binary);
#endif
    std::ofstream grid(name+"Canopy.rgba",std::ios::binary);
    static_assert(W::TextureSide==513 && sizeof(int)==4);
    std::uint64_t hash=14695981039346656037ull;
    for (int j=0;j<W::TextureSide;++j)
    {
        std::array<std::array<std::uint8_t,4>,W::TextureSide> line;
#ifdef BIOSPHERE_CANOPY_LAYER
        decltype(line) second{};
#endif
        for (int i=0;i<W::TextureSide;++i)
        {
            const auto f=trees.At(w,i*2.-512.,j*2.-512.);
            assert(f);
            line[i]=W::Channels(*f);
#ifdef BIOSPHERE_CANOPY_LAYER
            W::Floor channels{};
            channels.Needles=f->Shade;
            channels.Leaves=f->Sun;
            channels.Moss=f->Lichen;
            channels.Disturbance=f->Regrowth;
            second[i]=W::Channels(channels);
#endif
            for (auto b:line[i]) hash=(hash^b)*1099511628211ull;
        }
#ifdef BIOSPHERE_CANOPY_LAYER
        light.write(reinterpret_cast<const char*>(second.data()),sizeof(second));
        assert(light);
#endif
        grid.write(reinterpret_cast<const char*>(line.data()),sizeof(line));
    }
    grid.close();
    assert(grid && heights);
    std::printf(" rgba=%016llx\n",hash);
}

#ifdef BIOSPHERE_SURVEY133
#include "Survey133.inl"
#endif

void Study(const std::string& name,const W::World& w,View eye,InitialFloor::PrepareStand prepare)
{
    std::printf("%s %s\n",name.c_str(),prepare ? "slope" : "control");
    auto floor=std::make_unique<InitialFloor>(w,true,nullptr,prepare);
#ifdef BIOSPHERE_SURVEY133
    ReadSurvey133(*floor,name,w);
#endif
    const auto& s=*floor;
    const StaticScene scene(s);
    W::Canopy c;
    for (const auto& tree:s.Parents) assert(c.Add(tree));
    assert(c.Freeze(w));
    int clipped=0,stand=0;
    double nearest=100.;
    for (const auto& root:s.Roots117) stand+=eye.In(root.X,root.Y);
    for (const auto& p:scene.Trunks)
    {
        const double d=std::hypot(p.A.X-eye.Eye.X,p.A.Y-eye.Eye.Y)-p.R;
        nearest=std::min(nearest,d);
        clipped+=d<=.44;
    }
    std::printf("snapshot=%016llx sprigs=%d whortle=%zu moss=%zu camera_margin=%.3f close=%d center_wood=%d\n",
        c.Snapshot(),stand,s.Bilberry.size(),s.Moss.size(),nearest-.44,clipped,int(scene.Wood(eye.Eye,eye.Target)));
    if (prepare) Fields(name,w,c);
    W::Regeneration prior;
    W::Thicket brush;
    W::AdvanceGrowth young;
    W::DryShade shade;
    W::Brakes brakes;
    constexpr std::uint64_t token=128;
    std::size_t bytes=c.Bytes();
    std::set<std::uint64_t> unique;
    auto layer=[&](const char* label,auto& plan,const auto& step,const auto& resolve){
        const auto start=Clock::now();
        double peak=0.;
        unsigned steps=0;
        while (!plan.Ready())
        {
            const auto tick=Clock::now();
            assert(step());
            peak=std::max(peak,Milliseconds(tick));
            ++steps;
        }
        const double prep=Milliseconds(start);
        const auto rows=resolve();
        assert(rows);
        std::array<unsigned,End> reasons{};
        Receipt accepted;
        unsigned window=0,nearby=0,bank=0,fern=0,green=0;
        for (const auto& r:*rows)
        {
            assert(unique.insert(r.Id).second);
            const auto mask=Fit(s,w,r);
            ++reasons[mask];
            if (mask!=Keep) continue;
            accepted.Add(r);
            const bool plants=r.Code>=411;
            green+=plants;
            fern+=r.Code>=501 && r.Code<=504;
            bank+=plants && w.At(r.X,r.Y).value().ChannelM<28.;
            if (eye.In(r.X,r.Y))
            {
                ++window;
                const Point crown(r.X,r.Y,s.Ground(r.X,r.Y)+.14*r.Size);
                nearby+=plants && !eye.Pixel(crown,s,scene);
            }
        }
        bytes+=plan.Bytes();
        std::printf(" %s proposed=%zu accepted=%u ids=%016llx plants=%u ferns=%u bank=%u sector=%u clearGreen=%u "
                    "steps=%u ms=%.3f peak=%.3f bytes=%zu",label,rows->size(),accepted.Count,accepted.Hash,
                    green,fern,bank,window,nearby,steps,prep,peak,plan.Bytes());
        for (int i=1;i<End;++i) if (reasons[i]) std::printf(" %s=%u",Reasons[i],reasons[i]);
        std::printf("\n");
    };
    assert(prior.Begin(c,w,token,s.Prior.size()));
    for (auto d:s.Prior) assert(d.R<=3. && prior.Keep(d.X,d.Y,d.R));
    layer("regrowth",prior,[&]{return prior.Step(c,w,token,16);},[&]{return prior.Resolve(c,w,token);});
    assert(brush.Begin(c,w,token,prior));
    layer("thicket",brush,[&]{return brush.Step(c,w,token,prior,16);},[&]{return brush.Resolve(c,w,token,prior);});
    assert(young.Begin(c,w,token,prior,brush));
    layer("juvenile",young,[&]{return young.Step(c,w,token,prior,brush,16);},
            [&]{return young.Resolve(c,w,token,prior,brush);});
    assert(shade.Begin(c,w,token,prior,brush,young));
    layer("shade",shade,[&]{return shade.Step(c,w,token,prior,brush,young,1);},
            [&]{return shade.Resolve(c,w,token,prior,brush,young);});
    assert(brakes.Begin(c,w,token,prior,brush,young,shade));
    layer("brakes",brakes,[&]{return brakes.Step(c,w,token,prior,brush,young,shade,s,1);},
            [&]{return brakes.Resolve(c,w,token,prior,brush,young,shade);});
#ifdef BIOSPHERE_COPPICE
    Woody(name,w,s,c,prior,brush,young,shade,brakes,scene,eye);
#endif
    std::printf("planBytes=%zu\n",bytes);
}

void Pair(const char* name,const Route::FEntry& route,View eye)
{
    const auto w=Route::ForestFor({unsigned(route.Seed),512.,84.},route.Digest);
    assert(w.Valid() && w.Digest==route.Digest && Route::MatchesProducer(w.Field,8,w.Producer,w.Digest));
#ifndef BIOSPHERE_COPPICE
    Study(name,w,eye,nullptr);
    Study(name,w,eye,Prepare<W::Belt>);
#endif
    Study(std::string(name)+"Mixed",w,eye,Prepare<W::BeltMix>);
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
#ifndef BIOSPHERE_RIDGE134_ONLY
    Pair("Wildwood",Route::Wildwood,{{-156.6215,-8.5578,45.3485},{-156.,-4.,44.47}});
    Pair("Corrie",Route::Corrie,{{12.4856,141.0195,54.1296},{8.,140.,52.97}});
#endif
    Pair("Ridge",Route::Ridge,{{-339.3644,139.137,13.6866},{-336.,136.,13.86}});
}
