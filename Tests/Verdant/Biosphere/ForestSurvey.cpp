// Offline terrain opportunity only. NO admission, water certification,
// physical permission or substitute claim provider for the live world.
#include "ForestSurvey.h"
#if defined(V3_TRIO) && !defined(V3_MODELS) && !defined(V3_BRANCHES)
#error V3_TRIO requires V3_MODELS or V3_BRANCHES
#endif
#if defined(V3_TRIO) && defined(V3_FLANK) && !defined(V3_BRANCHES)
#error V3_TRIO cannot use a spruce-only Flank export
#endif
#if (defined(V3_BRANCHES) || defined(V3_SPREAD)) && !defined(V3_FLANK)
#error V3_BRANCHES and V3_SPREAD require V3_FLANK
#endif
#include "Verdant/Terra/ProvinceGround.h"
#ifdef V3_PASSAGE
#include "PassageSurvey.h"
#endif
#ifdef V3_NURSE
#include "RecruitmentSurvey.h"
#endif
#ifdef V3_HERO
#include "IndividualSurvey.h"
#endif
#ifdef V3_MODELS
#include "ModelSurvey.h"
#endif
#ifdef V3_BIRCH
#include "BirchSurvey.h"
#endif
#ifdef V3_DISTRICTS
#include "../Ecoregions/DistrictReport.h"
#endif
#ifdef V3_FLANK
#include "FlankReplay.h"
#elif defined(V3_POCKETS)
#include "ThicketSurvey.h"
#endif
#include <charconv>
#include <string_view>

namespace S=ForestSurvey;
namespace F=Verdant::Biosphere::ForestTiles;
using Ground=Terra::Province::Ground;
struct Potential
{
    F::Ticket Key;
    const Ground& Land;
    bool Current(const F::Ticket& k) const {return k==Key;}
    std::optional<bool> Clear(const F::Ticket& k,const F::Query& q) const
    {
        if (!Current(k)) return {};
        // Terrain design margins only. No live flow, rock, host or lane grant.
        const auto& p=q.Candidate.Tree;
        const auto d=Land.Footprint(p.X,p.Y,q.HighWaterRadiusM);
        if (!d) return {};
        return d->MinBankM>0. && d->MinCoastM>0.;
    }
};

static S::Totals Study(unsigned seed,bool& complete,[[maybe_unused]] const char* output=nullptr)
{
    const auto chart=Verdant::Province::Make(seed);
    const auto land=Ground::Build(seed,chart);
    assert(land.Valid() && land.ChartSignature()==chart.Signature());
    const F::Ticket key{seed,chart.Signature(),land.Digest(),0xdead0001,0xdead0002,
                        0xdead0003ull | (std::uint64_t(F::D::Revision)<<32)};
    const Potential probe{key,land};
    const F::Surface surface{chart,land,probe};
    auto atlas=std::make_unique<S::Atlas>();
    const auto t=S::Inspect(key,surface,*atlas);
#ifdef V3_PASSAGE
    S::Walk::Crossing(key,chart,land,*atlas);
#endif
#ifdef V3_DISTRICTS
    const bool habitats=DistrictReport::Study(key,surface,*atlas);
    std::printf("district coverage=%d\n",int(habitats));
    complete=complete && habitats;
#endif
#ifdef V3_HERO
    {
        auto next=key;
        next.Ecology^=0x5500000000000000ull;
        const Potential heldHero{next,land};
        const F::Surface original{chart,land,heldHero};
        const auto heroes=S::Individuals::Inspect(next,original,*atlas);
        if (!heroes.Hero) complete=false;
    }
#endif
#ifdef V3_MODELS
    {
        auto next=key;
#ifdef V3_TRIO
        next.Ecology^=0x6356010000000000ull;
#else
        next.Ecology^=0x5601000000000000ull;
#endif
        const Potential measured{next,land};
        const F::Surface mixed{chart,land,measured};
        const auto counts=S::Mixed::Inspect(next,mixed,*atlas);
        for (const auto n:counts.Emitted) if (n!=4) complete=false;
    }
#endif
#ifdef V3_BIRCH
    {
        auto next=key;
        next.Ecology^=0x6301000000000000ull;
        const Potential proposal{next,land};
        const F::Surface withBirch{chart,land,proposal};
        if (!S::Birch::Inspect(next,withBirch,*atlas)) complete=false;
    }
#endif
#ifdef V3_FLANK
    auto grown=key;
#ifdef V3_TRIO
    grown.Ecology^=0x6356010000000000ull;
#elif defined(V3_BRANCHES)
    grown.Ecology^=0x5601000000000000ull;
#else
    grown.Ecology^=0x5500000000000000ull;
#endif
    const Potential held{grown,land};
    const F::Surface study{chart,land,held};
    FlankSurvey::Run(grown,study,*atlas,output);
#elif defined(V3_POCKETS)
    S::Lower(key,surface,*atlas);
#endif
    std::printf("POTENTIAL ONLY seed=%u layout=%016llx terrain=%016llx signature=%016llx trees=%u bodies=%u "
        "max_tile=%u steep=%u banks=%u side_neg=%u side_pos=%u root_tests=%u blocked=%u lost=%u "
        "gap=%u canopy=%u/%u hills=%u/%u cliffs=%u/%u bank_cover=%u/%u survey_ms=%.3f peak_tile_ms=%.3f\n",
        seed,key.Layout,key.Terrain,t.Signature,t.Trees,t.Bodies,t.Widest,t.Escarpment,t.NearBank,t.Left,t.Right,
        t.Suitable,t.Masked,t.Competition,t.Cohort,t.Shade,t.Dry,t.HillCover,t.EligibleHills,t.OpenCover,t.Open,
        t.BankCover,t.Bank,t.ElapsedMs,t.PeakMs);
    std::printf("uniform tiers %llu %llu %llu %llu\n",
        t.Triangles[0],t.Triangles[1],t.Triangles[2],t.Triangles[3]);
    for (unsigned code:{101u,102u,103u,201u,202u,203u,301u,302u})
        std::printf("form=%u count=%llu\n",code,t.Forms[code]);
    // Fail and report absent forms. Never plant an exception after the fact.
    for (unsigned code:{101u,102u,103u,201u,202u,203u,301u,302u})
        if (!t.Forms[code]) complete=false;
    return t;
}

int main(int argc,char** argv)
{
    const char* output=nullptr;
#ifdef V3_FLANK
    if (argc!=3 || !argv[2][0]) return 2; // exactly one seed, exclusive new binary
    output=argv[2];
    --argc;
#endif
    if (argc<2 || argc>5) return 2;
#ifdef V3_NURSE
    S::Debris::Crossing();
#endif
#ifdef V3_PASSAGE
    S::Walk::Tilt();
#endif
    bool complete=true;
    std::array<std::uint64_t,4> signatures{};
    for (int i=1;i<argc;++i)
    {
        const std::string_view arg(argv[i]);
        unsigned seed=0;
        const auto last=arg.data()+arg.size();
        const auto res=std::from_chars(arg.data(),last,seed);
        if (res.ptr!=last || res.ec!=std::errc{}) return 2;
        const auto t=Study(seed,complete,output);
        for (int j=1;j<i;++j) if (t.Signature==signatures[j-1]) complete=false;
        signatures[i-1]=t.Signature;
    }
    return complete ? 0 : 1;
}
