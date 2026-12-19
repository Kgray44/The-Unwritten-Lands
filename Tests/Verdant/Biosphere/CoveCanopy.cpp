// Source-only capacity and distribution study, Core 9a807b3b.
// No residency, display or authority changes. Run one island per process.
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
using Clock=std::chrono::steady_clock;

// Store all held groups once. Only the test uses this inventory. Preserve
// the native cell visitation order and the rules in PilotMasks and Plan.
struct IslandStock:PassageStand
{
    using Cell=std::pair<int,int>;
    std::map<Cell,std::vector<RetainedRoot>> Groups;
    std::vector<int> Firs=std::vector<int>(280*280,-1);
    explicit IslandStock(const V::World& w):PassageStand(w)
    {
        for (int k=5;k<31;++k) if (k!=21 && k!=22)
            for (const auto& t:Plants[k])
            {
                const auto p=t.GetLocation()*.01;
                const double r=RetainedRadius(k,t.GetScale3D().GetAbs());
                assert(!t.ContainsNaN() && r>0. && r<=3.5);
                Groups[{int(std::floor(p.X/8.)),int(std::floor(p.Y/8.))}].push_back({p.X,p.Y,r});
            }
        for (int k=0;k<int(Trees.size());++k)
        {
            const auto& t=Trees[k];
            Firs.at((t.J+140)*280+t.I+140)=k;
        }
    }
    bool Owns(const Request& r) const {return r.Uses(Field);}
    bool Free(double x,double y,double r) const
    {
        assert(r>0. && r<=1.25 && std::abs(x)<480. && std::abs(y)<480.);
        const int i=int(std::floor(x/8.)),j=int(std::floor(y/8.));
        for (int a=i-1;a<=i+1;++a)
        for (int b=j-1;b<=j+1;++b)
        {
            const auto bucket=Groups.find({a,b});
            if (bucket==Groups.end()) continue;
            for (const auto& q:bucket->second)
            {
                const double u=x-q.X,v=y-q.Y,d=r+q.Radius;
                if (u*u+v*v<d*d) return false;
            }
        }
        return true;
    }
    double Cover(double x,double y,double& gap) const
    {
        const int i=int(std::floor(x/3.65)),j=int(std::floor(y/3.65));
        double shade=0.;
        gap=1000.;
        for (int b=j-2;b<=j+2;++b)
        for (int a=i-2;a<=i+2;++a)
        {
            const int k=Firs.at((b+140)*280+a+140);
            if (k<0) continue;
            const auto& p=Trees[k];
            const double dx=p.X*100.*.01-x,dy=p.Y*100.*.01-y;
            const double d=std::sqrt(dx*dx+dy*dy);
            shade+=.56*(1.-Coast::Ramp(1.,6.6,d));
            gap=std::min(gap,d);
        }
        return Mosaic::Sat(shade);
    }
};

struct LocalGrant
{
    R::Ticket Input;
    bool Current(const R::Ticket& t) const
    {
        auto base=Input;
        base.Tile.X=t.Tile.X;
        base.Tile.Y=t.Tile.Y;
        base.Serial=t.Serial;
        return base==t && R::InsideContactWindow(t);
    }
    bool Covers(const R::Ticket& t,int halo) const {return halo==R::RequiredHalo && Current(t);}
    std::optional<bool> Removed(Key) const {return false;}
    std::optional<bool> Clear(double,double,double) const {return true;}
};

// Verify the inventory produces the exact original poses on every
// opening tile and, for 1166 only, every signed west tile.
struct Control
{
    std::vector<R::Tree> Trees;
    std::vector<Plant> Plants;
    void Add(const R::Result& t)
    {
        for (const auto& p:t.Trees()) Trees.push_back(p);
        for (const auto& h:t.Layer.Plants()) Plants.push_back(h);
    }
    void Match(const R::PilotBatch& b)
    {
        std::sort(Trees.begin(),Trees.end(),[](const auto& a,const auto& q){
            return std::tie(a.Form,a.Id)<std::tie(q.Form,q.Id);
        });
        std::sort(Plants.begin(),Plants.end(),[](const auto& a,const auto& q){
            return std::tie(a.Kind,a.Id)<std::tie(q.Kind,q.Id);
        });
        assert(std::ranges::equal(Trees,b.Trees()) && std::ranges::equal(Plants,b.Plants()));
    }
};

// Placement is already final. This post-pass counts nearby mature
// broadleaf stems and tests a west-facing and -135 degree views at the origin.
// It only screens for terrain. Foliage and art can still occlude it.
struct PatchCounts
{
    bool Held=false;
    int Tiles=0,Trees=0,Physical=0,Herbs=0,Maple=0,Birch=0,Near=0,West=0,Diagonal=0;
    std::array<int,4> Triangles{};
    RouteGaps Gaps;
    void Record(const IslandStock& s,const R::Tree& p)
    {
        ++Trees;
        const auto* mesh=R::LibraryTree::MeshFor(p.Form);
        assert(mesh);
        for (int i=0;i<4;++i) Triangles[i]+=mesh->Triangles[i];
        if (p.Intent!=R::Collision::ExistingProxy) return;
        ++Physical;
        const auto c=R::ArrivalDetail::Body(p);
        Gaps.Add(c.X,c.Y,c.Radius);
        if (p.Form<200) return;
        if (p.Form<300) ++Maple;
        else ++Birch;
        const double x=p.X-std::clamp(p.X,0.,RouteGaps::End);
        if (std::hypot(x,p.Y)>32.) return;
        ++Near;
        if (p.X>=0.) return;
        const double z=s.Ground(0.,0.)+1.65;
        const double target=p.Z+.5*(p.Clearance+.01*p.Scale*mesh->MaxCm[2]);
        const int steps=int(std::ceil(std::hypot(p.X,p.Y)));
        for (int k=1;k<steps;++k)
        {
            const double a=double(k)/steps;
            if (s.Ground(p.X*a,p.Y*a)>=z+a*(target-z)) return;
        }
        West+=int(-p.X>=std::abs(p.Y));
        Diagonal+=int(p.Y<0.);
    }
    void Print(int x,int y) const
    {
        std::fprintf(stderr,"patch=%d,%d trees=%d proxies=%d herbs=%d maple=%d birch=%d near=%d west=%d diagonal=%d starts=%.5f tri=%d/%d/%d/%d\n",
            x,y,Trees,Physical,Herbs,Maple,Birch,Near,West,Diagonal,Physical ? Gaps.Starts : -1.,Triangles[0],Triangles[1],Triangles[2],Triangles[3]);
    }
};

int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view arg(argv[1]);
    const unsigned seed=arg=="31" ? 31 : arg=="109" ? 109 : arg=="1166" ? 1166 : 0;
    if (!seed) return 1;
    const auto w=V::GenerateCove({seed,512.,84.});
    assert(w.Valid() && V::Arrival::Matches(w.Field,8,w.Producer,w.Digest));
    IslandStock s(w);
    const R::Ticket base{{9,7,3,seed},w.Digest,1,1,1,R::Revision,w.Producer,R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    const LocalGrant grant{base};
    const R::PilotMasks<IslandStock,LocalGrant,IslandStock> masks{s,s,grant};
    const auto verify=[&](const R::Ticket& t,const auto& p){
        R::Contact contact{};
        double east=0.,north=0.;
        const auto status=R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            east=x;
            north=y;
            contact=s.Sample(x,y,1.);
            if (contact.Z<1.2) return {}; // unqualified tide, never infer a wet or dry body
            return contact;
        });
        if (status!=R::Admission::Ready)
            std::fprintf(stderr,"held tile=%d,%d id=%016llx contact=%d at=%.9f,%.9f z=%.9f grade=%.8f dry=%d\n",
                t.Tile.X,t.Tile.Y,p.Id,int(status),east,north,contact.Z,contact.Grade,int(contact.Dry));
        return status;
    };
    auto plan=std::make_unique<R::Plan>();
    auto cache=std::make_unique<R::PatchSlots>();
    std::map<std::pair<int,int>,Control> cells;
    std::map<unsigned,int> forms;
    std::vector<double> cost;
    std::set<Key> ids;
    Control opening,west;
    std::map<std::pair<int,int>,PatchCounts> patches;
    int tiles=0,outside=0,positive=0,physical=0,herbs=0,failed=0;
    std::puts("Digest,Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown");
    for (int j=-V::Limit;j<V::Limit;++j)
    for (int i=-V::Limit;i<V::Limit;++i)
    for (int slot=0;slot<16;++slot)
    {
        const V::PatchKey patch{seed,w.Digest,w.Producer,8,i,j,4};
        auto request=base;
        request.Serial+=tiles;
        const auto t=R::PatchTile(request,patch,slot);
        if (!t) continue;
        const auto& r=t->Tile;
        if (!R::InsideContactWindow(*t))
        {
            ++outside;
            bool dry=false;
            for (int y=12*r.Y;y<=12*(r.Y+1);y+=4)
            for (int x=12*r.X;x<=12*(r.X+1);x+=4)
                if (const auto p=w.At(x,y)) dry|=p->ElevationM>0.;
            positive+=int(dry);
            continue;
        }
        const auto start=Clock::now();
        plan->Reset();
        for (int n=0;n<20;++n)
            assert(plan->Advance(*t,w,masks,cache.get())==(n<19 ? Status::Pending : Status::Ready));
        const auto* result=plan->Resolve(*t,masks);
        assert(result && result->Ready(*t));
        bool ok=true;
        for (const auto& p:result->Trees()) ok&=verify(*t,p)==R::Admission::Ready;
        for (const auto& h:result->Layer.Plants()) ok&=verify(*t,h)==R::Admission::Ready;
        cost.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
        failed+=int(!ok);
        auto& group=patches[{i,j}];
        ++group.Tiles;
        group.Held|=!ok;
        group.Herbs+=result->Layer.Count;
        for (const auto& p:result->Trees()) group.Record(s,p);
        ++tiles;
        if (R::PilotTile(r)) opening.Add(*result);
        if (seed==1166 && R::ExtensionPoint(r.X*TileM,r.Y*TileM)) west.Add(*result);
        physical+=result->Physical;
        herbs+=result->Layer.Count;
        auto [local,inserted]=cells.try_emplace({r.X,r.Y});
        assert(inserted);
        local->second.Add(*result);
        for (const auto& p:result->Trees())
        {
            assert(ids.insert(p.Id).second && R::Approach(p) && V::Owner(p.X)==i && V::Owner(p.Y)==j);
            assert(R::LibraryTree::MeshFor(p.Form) && p.Intent!=R::Collision::RequiresAuthority);
            ++forms[p.Form];
        }
        for (const auto& h:result->Layer.Plants())
            assert(ids.insert(h.Id).second && V::Owner(h.X)==i && V::Owner(h.Y)==j);
        for (int u=r.X-1;u<=r.X+1;++u)
        for (int v=r.Y-1;v<=r.Y+1;++v)
        {
            const auto found=cells.find({u,v});
            if (found==cells.end()) continue;
            for (const auto& p:result->Trees())
            {
                for (const auto& q:found->second.Trees) assert(q.Id==p.Id || !R::Compete(p,q));
                for (const auto& h:found->second.Plants) assert(std::hypot(h.X-p.X,h.Y-p.Y)>=p.Root+h.Space);
            }
            for (const auto& h:result->Layer.Plants())
            {
                for (const auto& p:found->second.Trees) assert(std::hypot(h.X-p.X,h.Y-p.Y)>=p.Root+h.Space);
                for (const auto& q:found->second.Plants) assert(q.Id==h.Id || !Overlap(h,q));
            }
        }
    }
    assert(tiles==76*76 && outside==1620);
    std::sort(cost.begin(),cost.end());
    std::fprintf(stderr,"seed=%u digest=%08x stock=%zu tiles=%d outside=%d outer_positive=%d failed=%d physical=%d herbs=%d\n",
        seed,w.Digest,s.Trees.size(),tiles,outside,positive,failed,physical,herbs);
    for (auto [code,n]:forms) std::fprintf(stderr,"%u=%d ",code,n);
    std::fprintf(stderr,"tile_ms_p50/p95/p99/max=%.4f/%.4f/%.4f/%.4f\n",
        cost[tiles/2-1],cost[(tiles*95-1)/100],cost[(tiles*99-1)/100],cost.back());
    int complete=0,withTrees=0,broadleaf=0,best=0,heldHerbs=0;
    std::pair<int,int> richest{};
    for (const auto& [key,n]:patches)
    {
        const auto [x,y]=key;
        if (n.Held || n.Tiles!=16)
        {
            heldHerbs+=n.Herbs;
            assert(n.Trees==0);
            if (n.Held || n.Trees || n.Herbs) std::fprintf(stderr,"hold patch=%d,%d supported=%d trees=%d physical=%d herbs=%d\n",
                x,y,n.Tiles,n.Trees,n.Physical,n.Herbs);
            continue;
        }
        ++complete;
        withTrees+=int(n.Trees>0);
        broadleaf+=int(n.Maple+n.Birch>0);
        if (n.Maple+n.Birch>best)
        {
            best=n.Maple+n.Birch;
            richest=key;
        }
        if (n.Trees && x>=-2 && x<=1 && y>=-2 && y<=1 && (x<0 || y==-2 || y==1)) n.Print(x,y);
    }
    assert(positive==0 && complete==324-int(seed==1166) && failed==int(seed==1166));
    if (seed==1166) assert(patches.at({-1,8}).Held);
    std::fprintf(stderr,"complete=%d trees_in=%d mature_broadleaf_in=%d held_herbs=%d richest ",complete,withTrees,broadleaf,heldHerbs);
    patches.at(richest).Print(richest.first,richest.second);
    const auto& near=patches.at({-1,-1});
    assert(!near.Held && near.Tiles==16 && near.Gaps.Starts>0. && near.Gaps.Road>0.);
    assert(near.Trees==(seed==1166 ? 8 : seed==31 ? 6 : 10));
    assert(near.Maple+near.Birch==(seed==1166 ? 5 : seed==31 ? 4 : 8));
    for (const auto& [cell,rows]:cells)
        for (const auto& p:rows.Trees)
        {
            const auto& group=patches.at({V::Owner(p.X).value(),V::Owner(p.Y).value()});
            if (group.Held || group.Tiles!=16) continue;
            std::printf("%08x,%016llx,%u,%d,%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
                w.Digest,p.Id,p.Form,p.I,p.J,p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown);
        }
    for (bool extra:{false,true})
    {
        if (extra && seed!=1166) continue;
        auto job=std::make_unique<R::Pilot>(true,extra ? R::PilotArea::West : R::PilotArea::Opening);
        for (int n=0;n<12000 && job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback;++n)
            job->Advance(base,w,s,grant,verify);
        const auto* batch=job->Resolve(base,s,grant);
        assert(batch);
        (extra ? west : opening).Match(*batch);
        const R::PilotProof proof(*batch);
        if (seed==1166)
        {
            assert(proof.Ids==(extra ? 0x6b8a90af0e069305ull : R::CoveStamp.Ids));
            assert(proof.Trunks==(extra ? 0x74d7b3b70f98e90dull : R::CoveStamp.Trunks));
            assert(proof.Full==(extra ? 0xeb20d869cb5c3874ull : R::CoveStamp.Full));
        }
        else
        {
            const auto& ref=References[seed==31 ? 0 : 1];
            assert(proof.Ids==ref.Ids && proof.Trunks==ref.Trunks && proof.Full==ref.Full);
        }
        std::fprintf(stderr,"extra=%d held=%d poses=%zu/%zu ids=%016llx trunks=%016llx full=%016llx\n",
            int(extra),job->Indexed(),batch->Trees().size(),batch->Plants().size(),proof.Ids,proof.Trunks,proof.Full);
    }
}
