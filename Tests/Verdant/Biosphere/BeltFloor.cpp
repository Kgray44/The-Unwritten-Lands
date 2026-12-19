// Offline integration on Core 5f2e1d11. Use YoungReceipt plus Probe.inl,
// StandView.inl, the uninstrumented original WoodlandFloor and Belt.h.
#include <memory>
#include <fstream>
#include <string>
#include <set>
#include "InitialFloor.h"
#include "Verdant/Journey.h"
#include "Verdant/Biosphere/Belt.h"
#include "Verdant/Biosphere/Brakes.h"
#include "Verdant/Arbor/Underspray.h"

namespace
{
namespace Route=Verdant::CoveSelection;
#include "Probe.inl"
#include "StandView.inl"

void Full(const W::World& w,WoodlandFixture& s)
{
    W::Belt plan;
    const auto clear=[&](double x,double y,double r){return s.Clear(x,y,r);};
    assert(plan.Build(w,.64f,clear,true));
    s.Parents.clear();
    s.Identity=14695981039346656037ull;
    for (const auto& r:plan.Rows())
    {
        const auto& t=r.Tree;
        s.Parents.push_back(t);
        const auto* crown=Art::CrownFor(t.Form,t.Id);
        const auto key=t.Form*4+(crown ? crown->Slot : 0u);
        s.Identity=((s.Identity^t.Id)*1099511628211ull^key)*1099511628211ull;
    }
}

// Raw dry node cm in row-major order. The litter field is sampled on the
// existing 2 m grid. Neither can authorize any root or water contact.
void Fields(const std::string& name,const W::World& w,const W::Canopy& trees)
{
    std::ofstream heights(name+"Cm.bin",std::ios::binary);
    for (const auto& n:w.Nodes)
        heights.write(reinterpret_cast<const char*>(&n.Cm),sizeof(n.Cm));
    heights.close();
    std::ofstream grid(name+"Canopy.rgba",std::ios::binary);
    static_assert(W::TextureSide==513 && sizeof(int)==4);
    std::uint64_t hash=14695981039346656037ull;
    for (int j=0;j<W::TextureSide;++j)
    {
        std::array<std::array<std::uint8_t,4>,W::TextureSide> line;
        for (int i=0;i<W::TextureSide;++i)
        {
            const auto f=trees.At(w,i*2.-512.,j*2.-512.);
            assert(f);
            line[i]=W::Channels(*f);
            for (auto b:line[i]) hash=(hash^b)*1099511628211ull;
        }
        grid.write(reinterpret_cast<const char*>(line.data()),sizeof(line));
    }
    grid.close();
    assert(grid && heights);
    std::printf(" rgba=%016llx\n",hash);
}

void Study(const std::string& name,const W::World& w,View eye,InitialFloor::PrepareStand prepare)
{
    std::printf("%s %s\n",name.c_str(),prepare ? "slope" : "control");
    auto floor=std::make_unique<InitialFloor>(w,true,nullptr,prepare);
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
    std::printf("planBytes=%zu\n",bytes);
}

void Pair(const char* name,const Route::FEntry& route,View eye)
{
    const auto w=Route::ForestFor({unsigned(route.Seed),512.,84.},route.Digest);
    assert(w.Valid() && w.Digest==route.Digest && Route::MatchesProducer(w.Field,8,w.Producer,w.Digest));
    Study(name,w,eye,nullptr);
    Study(name,w,eye,Full);
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Pair("Wildwood",Route::Wildwood,{{-156.6215,-8.5578,45.3485},{-156.,-4.,44.47}});
    Pair("Corrie",Route::Corrie,{{12.4856,141.0195,54.1296},{8.,140.,52.97}});
    Pair("Ridge",Route::Ridge,{{-339.3644,139.137,13.6866},{-336.,136.,13.86}});
}
