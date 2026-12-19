#include "Verdant/ProvinceTile.h"
#include "Verdant/Terra/ProvinceGround.h"
#include "Verdant/Ecoregions/DistrictSurvey.h"
#include "Biosphere/ForestSurvey.h"
#include <cstdlib>

namespace P=Verdant::Province;
namespace D=Verdant::Ecoregions::District;
namespace FT=Verdant::Biosphere::ForestTiles;
using Land=Terra::Province::Ground;

// Deliberately empty construction/stone layer. This diagnostic measures
// potential cover, never publishes a population or grants a physical site.
struct Unbuilt
{
    FT::Ticket Key;
    const Land& Ground;
    bool Current(const FT::Ticket& k) const {return Key==k;}
    std::optional<bool> Clear(const FT::Ticket& k,const FT::Query& q) const
    {
        if(!Current(k)) return {};
        const auto& t=q.Candidate.Tree;
        const auto s=Ground.Sample(t.X,t.Y);
        return s && s->BankM>q.HighWaterRadiusM && s->CoastM>q.HighWaterRadiusM &&
            t.Z>1.3 && (s->BankM>12. || t.Z>s->StageM+.2);
    }
};

int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const unsigned seed=argc>=2 ? unsigned(std::strtoul(argv[1],nullptr,10)) : 204;
    const auto chart=P::Make(seed);
    const auto begin=ForestSurvey::Clock::now();
    const auto g=Land::Build(seed,chart);
    if(!g.Valid()){std::printf("INVALID ground %u\n",seed);return 2;}
    const auto& b=g.Stats();
    std::printf("seed=%u ground=%llx build=%.2fs resident=%llu scratch=%llu land=%u sea=%u river=%u volume=%.2f/%.2f/%.2f\n",
        seed,g.Digest(),std::chrono::duration<double>(ForestSurvey::Clock::now()-begin).count(),
        b.ResidentBytes,b.RoutingBytes,b.LandM2,b.SeaOutletM2,b.RiverM2,b.FluvialM3,b.TalusM3,b.FillM3);
    assert(b.LandM2==b.SeaOutletM2+b.RiverM2 && !g.Course(0).empty() && g.Course(0).back().AreaM2==b.RiverM2);
    for(int i=0;i<3;++i)
    {
        const auto line=g.Course(i);
        assert(line.size()>1);
        double minDepth=1.e9;
        for(const auto& a:line)
        {
            const auto s=g.Sample(a.X,a.Y);
            assert(s);
            minDepth=std::min(minDepth,a.StageM-s->ElevationM);
        }
        std::printf("reach=%d stations=%zu length=%.1f minStageGap=%.4f\n",i,line.size(),line.back().AlongM,minDepth);
        if(i)
        {
            const auto& a=line.back();
            const auto& p=g.Course(0)[g.Junction(i)];
            assert(p.X==a.X && p.Y==a.Y && p.StageM==a.StageM && p.DepthM==a.DepthM && p.HalfWidthM==a.HalfWidthM);
        }
    }
    const auto start=g.Footprint(chart.Start.X,chart.Start.Y,8.);
    assert(start && start->MaxGrade<=.25 && start->MinBankM>0.);
    const int u=int(std::floor(chart.Start.X/64.)),v=int(std::floor(chart.Start.Y/64.));
    const auto tile=P::MakeTile(chart,g,u,v,[]{return true;});
    if(!tile){std::puts("INVALID arrival mesh");return 3;}
    for(int j=0;j<=64;++j) for(int i=0;i<=64;++i)
    {
        const int x=u*64+i,y=v*64+j;
        const auto tri=g.Face(x,y);
        assert(tri && std::abs(tile->At(i,j).HeightCm*.01-tri->Height(x,y))<.00002);
    }
    unsigned cliffs=0;
    const auto inv=D::Survey([&](int x,int y)->std::optional<D::Site>{
        const auto s=g.At(x,y);
        if(!s) return {};
        if(s->Grade>1.25 && s->Bedrock>.6 && s->ElevationM>0.) ++cliffs;
        return D::At(*s,{chart.Affinity(x,y)});
    });
    if(!inv){std::puts("INVALID survey");return 4;}
    std::printf("start tile=%d/%d bank=%.2f slope=%.3f cliffs=%u hillPressure=%u/%u missing=%04x undersized=%04x\n",
        u,v,start->MinBankM,start->MaxGrade,cliffs,inv->WoodedHills,inv->Hills,inv->Missing,inv->Undersized);
    for(unsigned i=0;i<16;++i)
    {
        const auto& f=inv->Regions[i];
        std::printf("family %u dominant=%u strong=%u largest=%u longest=%um\n",i,f.Dominant,f.Strong,f.Largest,f.LongestM);
    }
    if(argc>2)
    {
        const FT::Ticket ticket{seed,chart.Signature(),g.Digest(),g.Digest(),1,D::Revision};
        const Unbuilt claims{ticket,g};
        const FT::Surface<Land,Unbuilt> surface{chart,g,claims};
        auto atlas=std::make_unique<ForestSurvey::Atlas>();
        const auto f=ForestSurvey::Inspect(ticket,surface,*atlas);
        std::printf("potential trees=%u steep=%u nearBank=%u L/R=%u/%u cover=%u/%u hills=%u/%u bank=%u/%u ms=%.1f\n",
            f.Trees,f.Escarpment,f.NearBank,f.Left,f.Right,f.Shade,f.Dry,f.HillCover,f.EligibleHills,f.BankCover,f.Bank,f.ElapsedMs);
    }
    return inv->Complete() && cliffs ? 0 : 5;
}
