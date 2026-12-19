// Portable replay. The obstacle bounds come from Core's GENESIS_CHANNEL_ROCK
// in 109-ForestD, 112-Passage31A and 112-Passage109A, respectively.
// Add Source/UnwrittenLands to the include path for the Biosphere fixture.
// No Unreal actor, HISM, collision, live weather or camera.
#include "../../Source/UnwrittenLands/Wildlife/WildCove.h"
#include "../../Source/UnwrittenLands/Verdant/Terra/BoulderSupport.h"
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../Source/UnwrittenLands/Hydrology/Section.h"
#include "../Verdant/Biosphere/StockFixture.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Assertions must be enabled
#endif

namespace C=Wilds::Cove;
namespace V=Terra::Valley;
namespace A=V::Arrival;

static void Replay(unsigned seed,int supported,const Coast::ChannelRock& obstacle);

int main()
{
    using namespace Unwritten::Expedition;
    for (int r=-1;r<=10;++r)
    {
        assert(HasHabitat(r)==(r==7));
        assert(C::Policy(r,false)==(r==7));
        if (r!=8) assert(C::Policy(r,true)==(r==7));
    }
#ifdef WILDS_TRIAL_POLICY
    static_assert(C::Policy(8,true));
#endif
    Replay(1166,1542,{-41.000477936350,-47.441166782811,.938264733435,
        -.345918039413,1.318825640280,.900620121611,12.876583133586});
    Replay(31,1329,{13.735055751801,-50.220348636715,.843057007359,
        .537824211376,.371344502558,.228100956815,7.342127542321});
    Replay(109,1339,{26.390271464203,-40.922265885876,.613849804067,
        -.789422838565,1.563186980789,1.368409714007,8.024540416376});
}

static void Replay(unsigned seed,int supported,const Coast::ChannelRock& obstacle)
{
    using namespace Wilds;
    auto world=V::GenerateCove({seed,512.,84.});
    const auto& field=world.Field;
    assert(C::Reference(&world,1) && !C::Reference(nullptr,1) && !C::Reference(&world,2));
    world.Producer=V::Revision;
    assert(!C::Reference(&world,1));
    world.Producer=V::CoveRevision;
    world.Digest^=1u;
    assert(!C::Reference(&world,1));
    world.Digest^=1u;
    world.Field.Seed++;
    assert(!C::Reference(&world,1));
    world.Field.Seed--;
    for (const auto& other:A::Candidates)
    {
        world.Digest=other.Digest;
        assert(C::Reference(&world,1)==(other.Seed==seed));
    }
    const auto* trial=A::Find(field,8);
    assert(trial);
    world.Digest=trial->Digest;
    world.Field.Radius=256.;
    assert(!C::Reference(&world,1));
    world.Field.Radius=512.;
    world.Field.Relief=85.;
    assert(!C::Reference(&world,1));
    world.Field.Relief=84.;
    assert(C::Reference(&world,1));
    assert(!C::Read(world,0.,0.,{4.,0.,0.,1.,false}));
    assert(!C::Read(world,0.,0.,{4.,0.,-1.,1.,true}));
    assert(!C::Read(world,0.,0.,{4.,NAN,0.,1.,true}));
    assert(!C::Read(world,513.,0.,{4.,0.,0.,1.,true}));
    assert(!C::Fitted(1,0,.2) && !C::Fitted(2,-1,.2) && !C::Fitted(3,2,.2));
    assert(!C::Fitted(3,1,0.) && !C::Fitted(3,0,NAN));
    assert(C::Shade(.8)==.56 && C::Shade(6.6)==0.);

    const auto cm=[&](int i){return world.HeightCm(i);};
    const auto ground=[&](double x,double y){return world.At(x,y)->ElevationM;};
    int kept=0,unsupported=0;
    for (int j=-93;j<93;++j)
    for (int i=-93;i<93;++i)
    {
        Coast::StoneSite rock;
        if (!Coast::BoulderAt(field,i,j,true,cm,rock)) continue;
        assert(V::BoulderSupported(7,rock,cm));
        if (V::BoulderSupported(8,rock,cm)) ++kept;
        else ++unsupported;
    }
    assert(kept==supported && unsupported>0);

    StockFixture stand(world,[](const auto& s,const auto& z){return V::BoulderSupported(8,s,z);});
    auto& river=stand.River;
    river.FocusRapids();
    river.Rocks={&obstacle,1};
    Coast::Catchment basin;
    basin.Gather(world.Course,cm);
    Coast::Discharge flow;
    flow.Build(field,river,ground,true,&world.Course,&basin);
    assert(A::Inspect(field,V::Recipe,world,river,flow));
    assert(river.Count==trial->FittedPoints && flow.Supply.size()==size_t(trial->Sections));
    assert(std::abs(flow.Rate-trial->OutletM3s)<.000001);
    const auto missing=Confluence::ProjectSection<Coast::RillPoint>({river.Path.data(),size_t(river.Count)},
        {},Coast::Discharge::Subdivisions,river.Path[0].X,river.Path[0].Y,0.);
    assert(!C::Fitted(river.Count,missing.Segment,missing.RateM3s));

    // Repeat the actual meadow proposals under two fixed shade limits.
    // This tests sensitivity and consistency, not a predicted population.
    int open=0,wood=0,feed=0,margin=0,banks=0,pools=0;
    const auto probe=[&](double x,double y,double shade,bool stock=false)
    {
        const auto s=world.At(x,y);
        assert(s);
        const auto v=river.Vertex(field,x,y,s->ElevationM);
        const double grade=std::hypot(s->NormalX,s->NormalY)/s->NormalZ;
        auto c=C::Read(world,x,y,{v.Bed,grade,shade,2.35,v.Depth<=0.});
        if (v.Depth>0.) {assert(!c); return c;}
        assert(c);
        const auto h=C::Regional::Describe(field,x,y,C::Regional::FromValley(*s),v.Bed,shade);
        assert(h.Ground.Valid() && h.Biome.Forest==c->Trees && c->Slope==grade);
        if (!stock && c->Trees>0. && h.Biome.Clearing>0.) ++margin;
        assert(c->Water>=0. && c->Water<=1. && c->Grass>=0. && c->Grass<=1.);
        assert(C::Read(world,x,y,{v.Bed,grade,shade,0.,true})->Grass==0.);
        return c;
    };
    int meadow=0,brush=0,shadeEdges=0,swim=0;
    for (int i=0;i<112;++i)
    {
        const double x=(i<24 ? 3. : -32.)+(i<24 ? 15. : 105.)*Coast::Unit(field.Seed,i,0,641);
        const double y=(i%2==0 ? 1. : -1.)*((i<24 ? 2. : 3.)+(i<24 ? 4. : 54.)*Coast::Unit(field.Seed,i,0,642));
        if (ground(x,y)<2.8) continue;
        const auto a=probe(x,y,0.),b=probe(x,y,.82);
        if (!a || !b) continue;
        const auto repeat=probe(x,y,0.);
        assert(repeat && Fitness(Copper,*repeat)==Fitness(Copper,*a));
        assert(Fitness(Thrush,*a)==0.);
        if (Fitness(Copper,*a)>.104 && Fitness(Copper,*a)>Fitness(Copper,*b)) ++open;
        if (Fitness(Rabbit,*a)>.071) ++feed;
        if (Fitness(Thrush,*b)>.065) ++wood;

        // Use Biosphere's retained stock roots as a third, geography-specific
        // case. Do not place trees or override a live wildlife position.
        double nearest;
        const double shade=stand.Cover(x,y,nearest);
        const auto actual=probe(x,y,shade,true);
        assert(actual);
        meadow+=int(Fitness(Copper,*actual)>.104);
        brush+=int(Fitness(Rabbit,*actual)>.071);
        shadeEdges+=int(nearest<8.5 && Fitness(Thrush,*actual)>.065);
    }
    for (int i=1;i<river.Count;++i)
    {
        const auto& a=river.Path[i-1];
        const auto& b=river.Path[i];
        const double x=.5*(a.X+b.X),y=.5*(a.Y+b.Y);
        const double d=std::hypot(a.X-b.X,a.Y-b.Y);
        assert(d>0.);
        const auto q=Confluence::ProjectSection<Coast::RillPoint>({river.Path.data(),size_t(river.Count)},
            flow.Supply,Coast::Discharge::Subdivisions,x,y,0.);
        assert(C::Fitted(river.Count,q.Segment,q.RateM3s));
        auto v=river.Vertex(field,x,y,ground(x,y));
        if (v.Bed>=1.25 && v.Depth>=.145)
        {
            assert(!probe(x,y,.5));
            ++pools;
            // Require current and the full nine-point swim envelope in
            // addition to the projection. A projected dry point has no fish.
            flow.Apply(river,v,1,river.Count-1);
            SiteConditions pool{};
            pool.Depth=v.Depth;
            pool.Current=std::hypot(v.VX,v.VY);
            bool fits=Fitness(Trout,pool)>=.075;
            for (double along:{-.59,0.,.59})
            for (double across:{-.32,0.,.32})
            {
                const double px=x+(along*(b.X-a.X)-across*(b.Y-a.Y))/d;
                const double py=y+(along*(b.Y-a.Y)+across*(b.X-a.X))/d;
                fits &= river.Vertex(field,px,py,ground(px,py)).Depth>=.115;
            }
            swim+=int(fits);
        }
        for (double side:{2.7,-2.7,3.9,-3.9})
        {
            const double px=x-side*(b.Y-a.Y)/d,py=y+side*(b.X-a.X)/d;
            const auto bank=probe(px,py,.2);
            if (bank && ground(px,py)>=1.9 && Fitness(Lantern,*bank)>.105) ++banks;
        }
    }
    assert(open>=7 && wood>=7 && feed>=3 && margin>0 && banks>=6 && pools>=7);
    assert(meadow>=7 && brush>=3 && shadeEdges>0 && swim>=7);
    // Pre-extension 3831ec02 control for the original proposal probes.
    if (seed==1166)
        assert(open==81 && wood==81 && feed==80 && margin==584 && banks==444 && pools==111);
    std::printf("PASS policy8=%d digest=%08x rocks=%d excluded=%d fitted=%d supply=%zu rate=%.6f "
        "open=%d wooded=%d feed=%d edge=%d banks=%d deep=%d\n",
        int(C::Policy(8,true)),world.Digest,kept,unsupported,river.Count,flow.Supply.size(),
        flow.Rate,open,wood,feed,margin,banks,pools);
    std::printf("seed=%u stock_meadow=%d stock_brush=%d stock_shade=%d swim=%d\n",
        seed,meadow,brush,shadeEdges,swim);
}
