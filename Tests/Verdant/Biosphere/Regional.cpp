#include "RegionalFixture.h"
#include "Verdant/Terra/ValleyTiles.h"
#include "Verdant/Biosphere/Walk.h"
#include <chrono>
#include <cstdio>
#include <set>
#include <memory>

using Group=std::map<std::pair<int,int>,R::Result>;
using Clock=std::chrono::steady_clock;
using B::Key;

static R::Result Generate(const R::Ticket& id,const Trial& w,R::Plan& plan,R::PatchSlots* cache=nullptr)
{
    plan.Reset();
    for (int n=0;n<22;++n)
    {
        assert(!plan.Resolve(id,w));
        const auto state=plan.Advance(id,w.Land,w,cache);
        if (state==B::Status::Ready)
        {
            const auto* t=plan.Resolve(id,w);
            assert(t && n==19);
            return *t;
        }
        if (state!=B::Status::Pending) std::printf("failure %d %d step %d state %d\n",id.Tile.X,id.Tile.Y,n,int(state));
        assert(state==B::Status::Pending);
    }
    std::abort();
}

static Key Digest(const R::Result& t,Key hash=14695981039346656037ull)
{
    const auto add=[&](Key word){hash=(hash^word)*1099511628211ull;};
    add(t.Input.Tile.X);add(t.Input.Tile.Y);
    for (const auto& p:t.Trees())
    {
        add(p.Id);add(p.Form);add(Key(p.Class));add(Key(p.Intent));
        for (double v:{p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown,p.Radius,p.Height,p.Clearance,
            p.Relief,p.Grade,p.Maturity,p.Score}) add(std::bit_cast<Key>(v));
    }
    for (const auto& p:t.Layer.Plants()) hash=B::PlacementDigest(hash,p);
    return hash;
}

static void Check(const Group& result,const Trial& w)
{
    std::set<Key> ids;
    int comparisons=0;
    for (const auto& [cell,t]:result)
    {
        const auto owned=[&](double x,double y){
            return std::floor(x/12.)==cell.first && std::floor(y/12.)==cell.second;
        };
        B::HerbMix herbs{};
        for (const auto& p:t.Layer.Plants())
        {
            assert(owned(p.X,p.Y) && ids.insert(p.Id).second && w.Clear(p.X,p.Y,p.Space).value());
            ++herbs.Counts[int(p.Kind)];
        }
        assert(herbs.Counts==t.Layer.Mix.Counts && t.Layer.Mix.Revision==1);
        int physical=0;
        for (const auto& p:t.Trees())
        {
            assert(p.Id==R::TrunkId(p.I,p.J) && owned(p.X,p.Y) && ids.insert(p.Id).second);
            const auto* f=R::LibraryTree::Find(p.Form);
            assert(f && p.Intent==f->Intent && p.Intent!=R::Collision::RequiresAuthority && w.Support(p).value());
            assert(R::Approach(p));
            physical+=int(p.Intent==R::Collision::ExistingProxy);
            assert(p.Scale>=f->MinScale && p.Scale<=f->MaxScale && p.Crown==f->CrownM*p.Scale);
            assert(w.Ground(p.X,p.Y)==p.Z);
        }
        assert(physical==t.Physical);
        for (int i=-1;i<=1;++i)
        for (int j=-1;j<=1;++j)
        {
            const auto near=result.find({cell.first+i,cell.second+j});
            if (near==result.end()) continue;
            const auto& other=near->second;
            if (i>0 || (!i && j>0)) ++comparisons;
            for (const auto& p:t.Trees())
            {
                for (const auto& q:other.Trees()) assert(p.Id==q.Id || !R::Compete(p,q));
                for (const auto& q:other.Layer.Plants()) assert(std::hypot(p.X-q.X,p.Y-q.Y)>=p.Root+q.Space);
            }
            for (const auto& p:t.Layer.Plants())
            for (const auto& q:other.Layer.Plants()) assert(p.Id==q.Id || !B::Overlap(p,q));
        }
    }
    std::printf("seams=%d unique=%zu ",comparisons,ids.size());
}

static void Invalidation(const R::Result& t,Trial& w,R::Plan& work)
{
    const auto id=t.Input;
    for (int fault=0;fault<7;++fault)
    {
        work.Reset();
        auto r=id;
        auto expected=B::Status::Incomplete;
        if (fault==0) {r.Tile.Recipe=7;expected=B::Status::Unsupported;}
        if (fault==1) ++r.Terrain;
        if (fault==2) --w.Halo;
        if (fault==3) {w.Live=false;expected=B::Status::Cancelled;}
        if (fault==4) w.Unknown=true;
        if (fault==5) {r.Forms=R::Palette{};expected=B::Status::Unsupported;}
        if (fault==6)
        {
            assert(work.Advance(r,w.Land,w)==B::Status::Pending);
            ++r.Serial;
            expected=B::Status::Cancelled;
        }
        auto state=B::Status::Pending;
        for (int n=0;n<22 && state==B::Status::Pending;++n) state=work.Advance(r,w.Land,w);
        assert(state==expected && !work.Resolve(id,w));
        w.Live=true;w.Halo=R::RequiredHalo;w.Unknown=false;
    }
    w.Protected=true;
    const auto empty=Generate(id,w,work);
    assert(empty.Count==0 && empty.Layer.Count==0 && empty.Layer.Mix.Revision==1);
    w.Protected=false;
    std::vector<R::Tree> expected(t.Trees().begin(),t.Trees().end());
    const auto stem=std::find_if(expected.begin(),expected.end(),[](const auto& p){
        return p.Intent==R::Collision::ExistingProxy;
    });
    assert(stem!=expected.end());
    w.Cut=stem->Id;
    expected.erase(stem);
    const auto cut=Generate(w.Input(id.Tile.X,id.Tile.Y),w,work);
    assert(cut.Count==t.Count-1 && cut.Physical==t.Physical-1);
    assert(std::equal(cut.Trees().begin(),cut.Trees().end(),expected.begin(),expected.end()));
    assert(std::equal(cut.Layer.Plants().begin(),cut.Layer.Plants().end(),t.Layer.Plants().begin(),t.Layer.Plants().end()));
    assert(!work.Resolve(id,w));
    w.Cut=0;
    auto spruce=id;
    spruce.Forms=R::Palette::Spruce;
    const auto only=Generate(spruce,w,work);
    for (const auto& p:only.Trees()) assert(p.Form/100==1);
}

static void Reentry(const Group& group,Trial& w,R::Plan& plan)
{
    // Four neighbouring 48 m patches, each at two Terra presentation
    // resolutions and identical snapshot inputs. Warm both owners first.
    auto cache=std::make_unique<R::PatchSlots>();
    double solo=0.,shared=0.,peak=0.;
    int accepted=0,physical=0;
    for (int i=-2;i<=1;++i)
    {
        const auto& reference=group.at({4*i,-4});
        const auto& key=reference.Input;
        V::PatchKey p{w.Land.Field.Seed,w.Land.Digest,V::Revision,8,i,-1,4};
        auto coarse=V::Section(w.Land,p);
        p.SpacingM=1;
        auto fine=V::Section(w.Land,p);
        assert(coarse.Valid() && fine.Valid() && fine.Vertices.size()>coarse.Vertices.size());
        for (int pass=0;pass<2;++pass)
        for (int n=0;n<16;++n)
        {
            const int k=pass ? (5*n+11)%16 : n;
            auto id=w.Input(4*i+k%4,-4+k/4);
            id.Serial=key.Serial+1+n;
            const auto start=Clock::now();
            const auto tile=Generate(id,w,plan,pass ? cache.get() : nullptr);
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            (pass ? shared : solo)+=ms;
            if (pass) {peak=std::max(peak,ms);accepted+=tile.Count+tile.Layer.Count;physical+=tile.Physical;}
            const auto& before=group.at({id.Tile.X,id.Tile.Y});
            assert(Digest(before)==Digest(tile) && tile.Layer.Mix.Counts==before.Layer.Mix.Counts);
            for (const auto& tree:tile.Trees())
                assert(V::Owner(tree.X)==i && V::Owner(tree.Y)==-1);
        }
    }
    std::printf("patch64=%d bodies=%d uncached=%.3f cached=%.3f peak=%.3f hits=%d misses=%d cache_bytes=%zu\n",
        accepted,physical,solo,shared,peak,cache->Hits,cache->Misses,sizeof(*cache));
    assert(cache->Hits>cache->Misses);
}

static void Survey(unsigned seed,unsigned digest)
{
    auto land=V::Generate({seed,512.,84.});
    assert(land.Valid() && land.Digest==digest);
    Trial w(land);
    auto work=std::make_unique<R::Plan>();
    Group group;
    int trees=0,physical=0,herbs=0,high=0,bank=0,alpine=0,forest=0,clearings=0;
    std::map<unsigned,int> forms;
    std::array<int,B::SpeciesCount> mix{};
    Key fingerprint=14695981039346656037ull;
    std::vector<double> latency;
    for (int y=-5;y<=9;++y)
    for (int x=-10;x<=9;++x)
    {
        const auto id=w.Input(x,y);
        const auto start=Clock::now();
        const auto t=Generate(id,w,*work);
        latency.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
        group.emplace(std::make_pair(x,y),t);
        fingerprint=Digest(t,fingerprint);
        trees+=t.Count;physical+=t.Physical;herbs+=t.Layer.Count;
        if (t.Center.TreeLine>.95) ++alpine;
        if (t.Count>=4) ++forest;
        if (t.Center.Ground.Z>2. && t.Center.TreeLine<.3 && t.Count==0) ++clearings;
        for (const auto& p:t.Trees())
        {
            ++forms[p.Form];
            if (p.Z>80.) ++high;
        }
        for (const auto& p:t.Layer.Plants())
        {
            ++mix[int(p.Kind)];
            if (land.At(p.X,p.Y)->ChannelM<13.) ++bank;
        }
    }
    std::sort(latency.begin(),latency.end());
    std::printf("terrain=%08x tiles=%zu trees=%d physical=%d herbs=%d bank=%d alpine_tiles=%d high_trees=%d stands=%d gaps=%d hash=%016llx ms=%.3f/%.3f/%.3f/max%.3f\n",
        land.Digest,group.size(),trees,physical,herbs,bank,alpine,high,forest,clearings,fingerprint,
        latency[149],latency[284],latency[296],latency.back());
    for (auto [form,n]:forms) std::printf("%u=%d ",form,n);
    std::puts("");
    for (int k=0;k<B::SpeciesCount;++k) std::printf("%s=%d ",B::Library[k].Name,mix[k]);
    std::puts("");
    Check(group,w);
    bool edited=false;
    for (auto it=group.rbegin();it!=group.rend();++it)
    {
        const auto& t=it->second;
        auto r=t.Input;
        ++r.Epoch;++r.Serial;
        const auto replay=Generate(r,w,*work);
        assert(Digest(t)==Digest(replay) && !work->Resolve(t.Input,w));
        if (!edited && t.Physical>0 && t.Layer.Count>0) {Invalidation(t,w,*work);edited=true;}
    }
    assert(edited);
    Reentry(group,w,*work);
    for (int i:{-43,42}) for (int j:{-43,42})
    {
        const auto corner=Generate(w.Input(i,j),w,*work);
        assert(!corner.Count && !corner.Layer.Count && corner.Layer.Mix.Revision==1);
    }
    std::puts("reverse, cut and stale PASS");
}

int main()
{
    std::printf("plan=%zu result=%zu\n",sizeof(R::Plan),sizeof(R::Result));
    Survey(1166,0xed5ba057u);
    Survey(31,0x03ce88fau);
    Survey(109,0x29f974d6u);
}
