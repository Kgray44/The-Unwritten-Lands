// Build against Core with WalkReplay.py --pilot. Redirect stdout for Arbor.
// The replay supplies only the held inputs for this isolated test.
#include "PrecisionStand.h"
#include "Verdant/Biosphere/WestStand.h"
#include "BankDepth.h"
#include "Verdant/Terra/BoulderSupport.h"
#include <chrono>
#include <cstdio>
#include <memory>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace R=Verdant::Biosphere::Regional;
namespace V=Terra::Valley;
struct FixtureGrant
{
    bool Current(const R::Ticket&) const {return true;}
    bool Covers(const R::Ticket&,int halo) const {return halo==17;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};


int main()
{
    const auto w=V::GenerateCove({1166,512.,84.});
    assert(w.Valid() && w.Digest==0x13780f7c);
    PrecisionStand scene(w,[](const auto& site,const auto& height){
        return V::BoulderSupported(8,site,height);
    },true);
    auto pilot=std::make_unique<R::Pilot>();
    const R::Ticket ticket{{9,7,3,1},w.Digest,1,1,1,R::Revision,w.Producer,R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    FixtureGrant grant;
    const auto contact=[&](const R::Ticket&,const auto& p){
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            const double z=scene.Ground(x,y);
            const double grade=std::hypot(scene.Ground(x+.00001,y)-z,scene.Ground(x,y+.00001)-z)*100000.;
            return R::Contact{z,grade,z>1. && !Submerged(scene,x,y,1.)};
        });
    };
    for (int i=0;i<12000 && pilot->State()!=R::Phase::Ready && pilot->State()!=R::Phase::Fallback;++i)
        pilot->Advance(ticket,w,scene,grant,contact);
    const auto* batch=pilot->Resolve(ticket,scene,grant);
    assert(batch && batch->Trees().size()==28 && batch->Physical==23 && batch->Plants().size()==872);

    const R::PilotProof fixed(*batch);
    std::fprintf(stderr,"opening %016llx %016llx %016llx\n",fixed.Ids,fixed.Trunks,fixed.Full);
    assert(fixed.Ids==0x2a6aa01eb9609e6aull && fixed.Trunks==0x0f41108fc0a7ac08ull && fixed.Full==0xb3740891b6d0247aull);
    const R::WestPermit permit{ticket,98,19,true,true};
    std::set<std::pair<int,int>> tiles;
    for (int i=0;i<R::ExtensionTiles;++i)
    {
        const auto t=R::ExtensionTile(ticket,i);
        assert(t && permit.Current(*t) && !R::PilotTile(t->Tile) && permit.Covers(*t,17));
        assert(t->Serial==ticket.Serial+R::RouteTiles+i);
        assert(tiles.emplace(t->Tile.X,t->Tile.Y).second);
        auto alias=*t;
        ++alias.Tile.X;
        assert(!permit.Current(alias));
    }
    assert(!R::ExtensionTile(ticket,-1) && !R::ExtensionTile(ticket,R::ExtensionTiles));
    assert(R::ExtensionPoint(-96.,-48.) && !R::ExtensionPoint(-96.01,-48.) &&
        !R::ExtensionPoint(0.,-12.) && !R::ExtensionPoint(-.01,48.));
    assert(!permit.Clear(-113.,0.,1.).has_value());
    auto drive=[&](bool reverse){
        auto job=std::make_unique<R::WestStand>(reverse);
        using Clock=std::chrono::steady_clock;
        int steps=0,observations=0;
        double total=0.,peak=0.;
        const auto validate=[&](const R::Ticket& t,const auto& p){
            assert(permit.Current(t) && t.Tile.X==int(std::floor(p.X/12.)) &&
                t.Tile.Y==int(std::floor(p.Y/12.)));
            ++observations;
            return contact(t,p);
        };
        while (job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback)
        {
            assert(!job->Resolve(permit,batch,scene));
            ++steps;
            assert(steps<6000);
            const auto start=Clock::now();
            job->Advance(permit,batch,w,scene,validate);
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            total+=ms;
            peak=std::max(peak,ms);
        }
        std::fprintf(stderr,"west reverse=%d tiles=%d steps=%d checks=%d held=%d ms=%.4f peak=%.4f bytes=%zu fail=%d contact=%d\n",
            int(reverse),job->CompletedTiles(),steps,observations,job->Indexed(),total,peak,job->Bytes(),
            int(job->Failure()),int(job->ContactFailure()));
        assert(job->CompletedTiles()==R::ExtensionTiles && job->State()==R::Phase::Ready);
        auto stale=permit;
        ++stale.BuildToken;
        assert(!job->Resolve(stale,batch,scene) && !job->Resolve(permit,nullptr,scene));
        return job;
    };
    auto job=drive(false),reverse=drive(true);
    const auto* extra=job->Resolve(permit,batch,scene);
    const auto* second=reverse->Resolve(permit,batch,scene);
    assert(extra && second && extra->IsExtension() && !batch->IsExtension());
    assert(extra->Input==ticket && extra->TileCount()==64 && extra->Physical==15);
    assert(std::ranges::equal(extra->Trees(),second->Trees()) &&
           std::ranges::equal(extra->Plants(),second->Plants()));
    const R::PilotProof proof(*extra);
    assert(proof.Ids==0x6b8a90af0e069305ull && proof.Trunks==0x74d7b3b70f98e90dull &&
        proof.Full==0xeb20d869cb5c3874ull);
    std::set<Key> ids;
    for (const auto& t:batch->Trees()) ids.insert(t.Id);
    for (const auto& h:batch->Plants()) ids.insert(h.Id);
    const auto clearance=[&](double x,double y,double r){
        assert(!scene.OnStone(x,y,r) && scene.BankDistance(x,y)>4.35+r);
        for (int k=5;k<31;++k)
        for (const auto& old:scene.Plants[k])
        {
            const double reserve=RetainedRadius(k,old.Scale.GetAbs());
            if (reserve>0.) assert(std::hypot(x-.01*old.Location.X,y-.01*old.Location.Y)>=r+reserve);
        }
    };
    int used=0;
    for (const auto& g:extra->Groups())
    {
        assert(g.First==used && g.Count>0);
        Key last=0;
        for (const auto& t:extra->Trees().subspan(g.First,g.Count))
        {
            assert(t.Id>last && t.Form==g.Form && ids.insert(t.Id).second && R::Approach(t));
            last=t.Id;
            ++used;
            clearance(t.X,t.Y,t.Root);
            for (const auto& old:scene.Trees)
                assert(std::hypot(t.X-old.X,t.Y-old.Y)>=std::max(t.Root+2.26,.52*(t.Crown+3.86)));
            assert(R::Supported(scene,t)==true);
        }
    }
    assert(used==17 && extra->Groups().size()==4 && extra->Plants().size()==605);
    std::array<HerbMix,R::ExtensionTiles> mix{};
    for (const auto& p:extra->Plants())
    {
        assert(ids.insert(p.Id).second && Access(p.X,p.Y,p.Space));
        clearance(p.X,p.Y,p.Space);
        const int col=int(std::floor(-p.X/48.)),row=int(std::floor(p.Y/12.))+4;
        const int slot=(int(std::floor(p.X/12.))+8)%4+4*(row%4);
        ++mix[16*(2*col+row/4)+slot].Counts[int(p.Kind)];
    }
    for (int i=0;i<R::RouteTiles;++i)
    {
        const auto& h=extra->HabitatMix[i];
        assert(h.Revision==unsigned(i<R::ExtensionTiles) && h.Counts==second->HabitatMix[i].Counts);
        if (i<R::ExtensionTiles) assert(h.Counts==mix[i].Counts);
    }
    for (const auto* group:{batch,extra})
    {
        for (const auto& t:extra->Trees())
        {
            for (const auto& other:group->Trees()) assert(t.Id==other.Id || !R::Compete(t,other));
            for (const auto& h:group->Plants()) assert(std::hypot(t.X-h.X,t.Y-h.Y)>=t.Root+h.Space);
        }
        for (const auto& h:extra->Plants())
        {
            for (const auto& t:group->Trees()) assert(std::hypot(t.X-h.X,t.Y-h.Y)>=t.Root+h.Space);
            for (const auto& other:group->Plants()) assert(h.Id==other.Id || !Overlap(h,other));
        }
    }

    const auto reject=[&](auto edit){
        auto trial=std::make_unique<R::WestStand>();
        auto changed=permit;
        assert(trial->Advance(permit,batch,w,scene,contact)!=R::Phase::Fallback);
        edit(changed);
        assert(trial->Advance(changed,batch,w,scene,contact)==R::Phase::Fallback);
        assert(!trial->Resolve(permit,batch,scene));
    };
    reject([](auto& p){p.BuildToken+=1ull<<32;});
    reject([](auto& p){p.FootprintRevision+=1ull<<32;});
    reject([](auto& p){p.CompleteStock=false;});
    reject([](auto& p){p.Unmodified=false;});
    reject([](auto& p){++p.Input.World[2];});
    auto lost=std::make_unique<R::WestStand>();
    assert(lost->Advance(permit,nullptr,w,scene,contact)==R::Phase::Fallback);
    auto wet=std::make_unique<R::WestStand>();
    for (int i=0;i<1500 && wet->State()!=R::Phase::Fallback;++i)
        wet->Advance(permit,batch,w,scene,[](const auto&,const auto&){return R::Admission::Wet;});
    assert(wet->ContactFailure()==R::Admission::Wet && !wet->Resolve(permit,batch,scene));
    scene.Plants[23].push_back({});
    assert(!job->Resolve(permit,batch,scene));
    scene.Plants[23].pop_back();
    assert(R::Opening110(*batch));
    std::fprintf(stderr,"west %016llx %016llx %016llx retained=%d trees=%zu physical=%d herbs=%zu\n",
        proof.Ids,proof.Trunks,proof.Full,job->Indexed(),extra->Trees().size(),extra->Physical,extra->Plants().size());
    std::puts("Digest,Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown");
    for (const auto& p:extra->Trees())
        std::printf("%08x,%016llx,%u,%d,%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
            w.Digest,p.Id,p.Form,p.I,p.J,p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown);
    int wetHerbs[2]{},stems[2]{};
    for (int k=0;k<R::ExtensionTiles/16;++k)
    {
        const int x0=-48*(1+k/2),y0=-48+48*(k%2);
        const auto in=[&](double x,double y){return x>=x0 && x<x0+48 && y>=y0 && y<y0+48;};
        int stock=0,retained=0;
        for (const auto& t:scene.Trees) stock+=int(in(t.X,t.Y));
        for (int g=5;g<31;++g)
            for (const auto& t:scene.Plants[g])
                retained+=int(in(.01*t.Location.X,.01*t.Location.Y));
        double moisture=0.;
        for (int j=2;j<48;j+=4)
            for (int i=2;i<48;i+=4) moisture+=w.At(x0+i,y0+j)->Moisture;
        std::map<unsigned,int> forms;
        int herbs[SpeciesCount]{},n=0,nt=0;
        double age=0.,water=0.,z=0.;
        for (const auto& p:extra->Trees())
            if (in(p.X,p.Y))
            {
                ++nt;++forms[p.Form];age+=p.Maturity;water+=w.At(p.X,p.Y)->Moisture;z+=p.Z;
            }
        for (const auto& p:extra->Plants()) if (in(p.X,p.Y)) {++herbs[int(p.Kind)];++n;}
        wetHerbs[k%2]+=herbs[int(Herb::Sedge)]+herbs[int(Herb::Reed)];
        stems[k%2]+=nt;
        std::fprintf(stderr,"west %d existing=%d/%d field=%.3f trees=%d ",k,stock,retained,moisture/144.,nt);
        if (nt) std::fprintf(stderr,"age=%.3f moisture=%.3f z=%.2f ",age/nt,water/nt,z/nt);
        for (auto [f,a]:forms) std::fprintf(stderr,"%u=%d ",f,a);
        std::fprintf(stderr,"herbs=%d ",n);
        for (int i=0;i<SpeciesCount;++i) if (herbs[i]) std::fprintf(stderr,"%s=%d ",Library[i].Name,herbs[i]);
        std::fprintf(stderr,"\n");
    }
    assert(stems[0]==15 && stems[1]==2 && wetHerbs[0]==65 && wetHerbs[1]==0);
}
