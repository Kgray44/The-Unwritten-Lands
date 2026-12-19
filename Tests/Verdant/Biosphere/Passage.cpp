// Offline proof against Core 9a807b3b. Run once per seed, stdout to Pilot<seed>.csv.
#include "PassageAudit.h"
#include "Verdant/Biosphere/PilotProof.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string_view>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
namespace Display=Verdant::Arbor::Pilot;
struct FixtureGrant
{
    R::Ticket Base;
    bool Current(const R::Ticket& t) const
    {
        auto request=Base;
        request.Serial=t.Serial;
        request.Tile.X=t.Tile.X;
        request.Tile.Y=t.Tile.Y;
        return t==request && R::PilotTile(t.Tile) && t.Serial>=Base.Serial && t.Serial-Base.Serial<R::RouteTiles;
    }
    bool Covers(const R::Ticket& t,int halo) const {return Current(t) && halo==17 && R::InsideContactWindow(t);}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};

int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view arg(argv[1]);
    if (arg!="31" && arg!="109") return 1;
    const unsigned seed=arg=="31" ? 31 : 109;
    const auto w=V::GenerateCove({seed,512.,84.});
    assert(w.Valid() && V::Arrival::Matches(w.Field,8,w.Producer,w.Digest));
    PassageStand scene(w);
    int stock=0;
    for (auto& group:scene.Plants) stock+=group.Num();
    std::fprintf(stderr,"seed=%u terrain=%08x channel=%d/%d fir=%zu boulders=%d shingle=%zu stock=%d\n",
        seed,w.Digest,scene.Course.Num(),scene.River.Count,scene.Trees.size(),scene.Boulders,
        scene.Stones.size()-scene.Boulders,stock);
    for (int i=5;i<31;++i) std::fprintf(stderr,"%d ",scene.Plants[i].Num());
    std::fprintf(stderr,"\n");
    const R::Ticket ticket{{9,7,3,1},w.Digest,1,1,1,R::Revision,w.Producer,R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    FixtureGrant grant{ticket};
    auto run=[&](bool reverse){
        auto job=std::make_unique<R::Pilot>(reverse);
        int reads=0,steps=0;
        const auto contact=[&](const R::Ticket&,const auto& p){
            return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
                ++reads;
                return scene.Sample(x,y,reverse ? 0. : 1.);
            });
        };
        const auto start=std::chrono::steady_clock::now();
        while (steps<12000 && job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback)
        {
            ++steps;
            job->Advance(ticket,w,scene,grant,contact);
        }
        const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        std::fprintf(stderr,"reverse=%d hold=%d contact=%d retained=%d tiles=%d quanta=%d reads=%d ms=%.4f bytes=%zu\n",
            int(reverse),int(job->Failure()),int(job->ContactFailure()),job->Indexed(),job->CompletedTiles(),steps,reads,ms,job->Bytes());
        const auto* b=job->Resolve(ticket,scene,grant);
        assert(b && job->CompletedTiles()==96 && int(b->Trees().size()+b->Plants().size())*9==reads);
        return job;
    };
    auto job=run(false);
    const auto* batch=job->Resolve(ticket,scene,grant);
    const R::PilotProof proof(*batch);
    std::fprintf(stderr,"ids=%016llx trunks=%016llx full=%016llx trees=%zu physical=%d herbs=%zu groups=%zu\n",
        proof.Ids,proof.Trunks,proof.Full,batch->Trees().size(),batch->Physical,batch->Plants().size(),batch->Groups().size());
    assert(Display::CurrentGrant(ticket,w,ticket.World,1));
    assert(Display::ValidBatch(*batch,Display::EStandArea::Opening));
    for (const auto& g:batch->Groups()) std::fprintf(stderr,"%u=%d ",g.Form,g.Count);
    std::fprintf(stderr,"\n");
    std::array<int,SpeciesCount> herbs{};
    for (const auto& p:batch->Plants()) ++herbs[int(p.Kind)];
    for (int i=0;i<SpeciesCount;++i) std::fprintf(stderr,"%s=%d ",Library[i].Name,herbs[i]);
    std::fprintf(stderr,"\n");
    AuditPassage(scene,*batch,References[seed==31 ? 0 : 1],job->Indexed());
    auto swapped=ticket;
    swapped.Terrain=References[seed==31 ? 1 : 0].Terrain;
    assert(!job->Resolve(swapped,scene,grant) && !Display::OriginMatches(swapped,w));
    assert(!V::Arrival::Matches(w.Field,8,w.Producer,unsigned(swapped.Terrain)));
    swapped=ticket;
    swapped.Tile.Field.Seed=seed==31 ? 109 : 31;
    assert(!job->Resolve(swapped,scene,grant) && !Display::OriginMatches(swapped,w));
    auto stale=ticket;
    ++stale.Epoch;
    assert(!job->Resolve(ticket,scene,FixtureGrant{stale}));
    assert(!Display::ValidBatch(*batch,Display::EStandArea::Extension));
    auto reverse=run(true);
    const auto* second=reverse->Resolve(ticket,scene,grant);
    const R::PilotProof other(*second);
    assert(proof.Ids==other.Ids && proof.Trunks==other.Trunks && proof.Full==other.Full);
    std::puts("Digest,Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown");
    for (const auto& p:batch->Trees())
        std::printf("%08x,%016llx,%u,%d,%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
            w.Digest,p.Id,p.Form,p.I,p.J,p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown);
    scene.Plants[24].pop_back();
    assert(!job->Resolve(ticket,scene,grant) && !reverse->Resolve(ticket,scene,grant));
}
