// C++20 portable integration fixture for Core. Build one real draft at a time.
// No UObjects. No claims from a prior world and no live admission.
#include "Verdant/Biosphere/SurveyGrove.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace F=Verdant::Biosphere::ForestTiles;
namespace G=F::SurveyGrove;
namespace P=Verdant::Province;
using U64=std::uint64_t;

void Require(bool ok,int line)
{
    if (!ok)
    {
        std::fprintf(stderr,"SurveyGrove failed at line %d\n",line);
        std::exit(1);
    }
}
#define GROVE_TEST(x) Require(bool(x),__LINE__)

struct Case {unsigned Seed;int X,Y;};
constexpr Case Cases[]={{232,4,3},{204,-2,-7},{17437,-6,-6}};

unsigned Study(Case sample)
{
    std::atomic_bool cancel{false};
    const auto chart=P::Make(sample.Seed);
    const auto ground=G::Ground::SurveySpur(sample.Seed,chart,cancel);
    GROVE_TEST(ground.Valid());
    const auto live=[&]{return !cancel.load();};
    // Only this fixture attests an otherwise empty contact set.
    constexpr U64 empty=0x5453545f454d5054ull;
    const auto free=[&](const F::Ticket& k,const F::Query& q)->std::optional<bool>
    {
        const auto& r=q.Candidate;
        GROVE_TEST(k.Occupancy==empty && k.Terrain==ground.Digest());
        GROVE_TEST(r.Solid && q.HighWaterRadiusM==r.HoldM()+F::WaterGapM);
        GROVE_TEST(std::hypot(chart.Start.X-r.Tree.X,chart.Start.Y-r.Tree.Y)>8.+r.HoldM());
        return true;
    };
    const G::Gate gate{chart,ground,G::Version,7ull,empty,live,free};
    const auto src=gate.Source();
    auto area=std::make_unique<G::Window>();
    GROVE_TEST(!area->Read(gate) && !area->Tile(gate,0));
    GROVE_TEST(area->Prepare(gate));
    const auto* receipt=area->Read(gate);
    GROVE_TEST(receipt && receipt->Key==gate.Key() && receipt->Generation==7);
    GROVE_TEST(receipt->X==sample.X && receipt->Y==sample.Y && !area->Tile(gate,G::Tiles));
    auto stale=gate;
    ++stale.Generation;
    GROVE_TEST(!area->Tile(stale,0));
    stale.Generation=gate.Generation;
    ++stale.Occupancy;
    GROVE_TEST(!area->Read(stale));

    unsigned seen=0,blocked=0,lost=0;
    std::array<const F::Row*,G::Tiles*F::MaxRows> rows{};
    unsigned size=0;
    for (unsigned slot=0;slot<G::Tiles;++slot)
    {
        const auto* owner=area->Tile(gate,slot);
        GROVE_TEST(owner && owner->Reader());
        const auto b=owner->Read();
        GROVE_TEST(b.X==sample.X+int(slot%2) && b.Y==sample.Y+int(slot/2));
        GROVE_TEST(b.Set==G::Trio && b.Key==receipt->Key);
        const auto& n=receipt->Competition[slot];
        blocked+=n.Blocked;
        lost+=n.Lost;
        for (std::size_t i=0;i<b.Rows.size();++i)
        {
            const auto& r=b.Rows[i];
            const auto t=b.Binding(i);
            GROVE_TEST(t && *t<=2 && r.Solid && r.Grade<=.52);
            const auto dry=ground.Footprint(r.Tree.X,r.Tree.Y,r.SweepM()+1.42);
            GROVE_TEST(dry && dry->MinBankM>0. && dry->MinCoastM>0. &&
                       dry->ElevationM-dry->DropM>.15);
            // Includes both sides and the diagonal corner, independent of owner order.
            for (unsigned j=0;j<size;++j)
                GROVE_TEST(rows[j]->Tree.Id!=r.Tree.Id && !F::Conflict(*rows[j],r));
            rows[size++]=&r;
            if (seen&(1u<<*t)) continue;
            F::MixedModels::Spruce::Mesh mesh;
            const auto offer=owner->Reader()->Emit(b.Key,src,i,2,mesh);
            GROVE_TEST(offer && unsigned(offer->Material)==*t && b.Matches(b.Key,i,mesh.Id,mesh.Key));
            seen|=1u<<*t;
        }
    }
    const auto& count=receipt->Bindings;
    GROVE_TEST(count[0]+count[1]+count[2]==size);
    std::printf("GROVE seed=%u terrain=%llx first=%d,%d trees=%u spruce=%u maple=%u birch=%u "
                "blocked=%u lost=%u signature=%llx\n",sample.Seed,
                static_cast<unsigned long long>(ground.Digest()),sample.X,sample.Y,size,
                count[0],count[1],count[2],blocked,lost,static_cast<unsigned long long>(receipt->Signature));
    if (sample.Seed==232)
    {
        GROVE_TEST(size>0);
        // Unknown prior coverage fails the whole stand. A known veto can produce a valid empty tile.
        const auto absent=[](const F::Ticket&,const F::Query&)->std::optional<bool>{return {};};
        const G::Gate missing{chart,ground,G::Version,8ull,empty+1,live,absent};
        auto failed=std::make_unique<G::Window>();
        GROVE_TEST(!failed->Prepare(missing) && !failed->Read(missing) && !failed->Tile(missing,0));
        const auto closed=[](const F::Ticket&,const F::Query&)->std::optional<bool>{return false;};
        const G::Gate denied{chart,ground,G::Version,9ull,empty+2,live,closed};
        auto none=std::make_unique<G::Window>();
        GROVE_TEST(none->Prepare(denied) && none->Read(denied));
        for (unsigned i=0;i<G::Tiles;++i)
            GROVE_TEST(none->Tile(denied,i) && none->Tile(denied,i)->Read().Rows.empty());
    }
    cancel.store(true);
    GROVE_TEST(!area->Read(gate) && !area->Tile(gate,0) && !src.Current(gate.Key()));
    return seen;
}
}

int main()
{
    unsigned species=0;
    for (const auto& sample:Cases) species|=Study(sample);
    GROVE_TEST(species==7);
}
