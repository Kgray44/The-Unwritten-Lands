// Replay the exact two survey contests. In the mixed build, link the
// fast object first. Keep the ground, gate, and contest precise in both.
#ifdef SURVEY_FAST_OBJECT
#include "CoastField.h"
using Function=double(Coast::Field::*)(double,double,double,Coast::U32) const;
Function OtherNoise() {return &Coast::Field::Noise;}
#else
#include "Verdant/Biosphere/SurveyGrove.h"
#include "Verdant/Terra/ProvinceSurveyGrid.h"
#include <cstdio>
#include <cstdlib>

namespace F=Verdant::Biosphere::ForestTiles;
namespace G=F::SurveyGrove;
namespace P=Verdant::Province;
using Word=std::uint64_t;

struct Visit {unsigned Seed;Word Editor[2],Windows[2];};
// Valley161W vs ShutterA161. Exact words, never a tolerance.
constexpr Visit Sites[]={
    {232,{0x9fd5b4e0eb90aebe,0x38ba531f3b93862a},{0x6077771c68db46be,0xb8c621f494eedeb2}},
    {204,{0x26af11fa0fe41b8b,0x2bfa824293309d0b},{0x3d88d61f628606e1,0x1dbe18f3c4ba6a71}},
    {17437,{0x7be1abe75f1a6b5c,0xe984271bb80a38c9},{0xb42b39d3a8c2cb0a,0x1faf7258e30fa9b7}}};

int main()
{
    unsigned editor=0,windows=0;
    for(const auto& site:Sites)
    {
        std::atomic_bool cancelled=false;
        const auto chart=P::Make(site.Seed);
        const auto ground=G::Ground::SurveySpur(site.Seed,chart,cancelled);
        Terra::Province::Survey::Grid grid;
        grid.Select(ground,chart);
        if(!grid.Fall) return 2;
        const auto& s=*grid.Fall;
        const auto prior=0x535652590200ull+2*s.Reach+(s.Hand>0);
        const auto clear=[&](const F::Ticket&,const F::Query& q)->std::optional<bool>{
            const auto& r=q.Candidate;
            const double x=r.Tree.X-s.Entry.X,y=r.Tree.Y-s.Entry.Y;
            const double u=s.Look.X-s.Entry.X,v=s.Look.Y-s.Entry.Y;
            const double t=std::clamp((x*u+y*v)/(u*u+v*v),0.,1.);
            return std::hypot(x-u*t,y-v*t)>r.HoldM()+1.;
        };
        const G::Gate gate{chart,ground,G::Version,1ull,prior,[]{return true;},clear};
        for(unsigned j=0;j<2;++j)
        {
            auto owner=std::make_unique<G::Window>();
            if(!owner->PrepareAt(gate,j ? P::Point{s.Look.X,s.Look.Y} : chart.Start))return 3;
            const auto* proof=owner->Read(gate);
            if(!proof)return 4;
            editor+=unsigned(site.Editor[j]==proof->Signature);
            windows+=unsigned(site.Windows[j]==proof->Signature);
            std::printf("seed=%u bank=%u stamp=%016llx\n",site.Seed,j,(unsigned long long)proof->Signature);
            for(unsigned tile=0;tile<G::Tiles;++tile)
            {
                const auto* roster=owner->Tile(gate,tile);
                if(!roster)return 5;
                for(const auto& r:roster->Read().Rows)
                    std::printf("row %llu age=%016llx exposure=%016llx\n",(unsigned long long)r.Tree.Id,
                        (unsigned long long)std::bit_cast<Word>(r.Growth.Maturity),
                        (unsigned long long)std::bit_cast<Word>(r.Growth.Exposure));
            }
        }
    }
    std::printf("matches editor=%u windows=%u\n",editor,windows);
    return editor==6 ? 0 : 1;
}
#endif
