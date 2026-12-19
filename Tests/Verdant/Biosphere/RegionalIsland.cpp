// Build the private T3 manifest without touching maps, saves or the writer.
// stdout is the ordered CSV for Arbor. Diagnostics and timing go to stderr.
#include "RegionalFixture.h"
#include "Verdant/Biosphere/RegionalPatch.h"
#include "Verdant/Biosphere/Walk.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <set>

using Clock=std::chrono::steady_clock;
using Key=B::Key;

int main()
{
    auto land=V::Generate({1166,512.,84.});
    assert(land.Valid() && land.Digest==0xed5ba057u);
    Trial w(land);
    auto plan=std::make_unique<R::Plan>();
    auto cache=std::make_unique<R::PatchSlots>();
    int unknown=0,positive=0,tiles=0,trees=0,physical=0,herbs=0,full=0,above=0,wet=0;
    int maxPlants=0,maxTrees=0,maxTile=0,bestX=0,bestY=0;
    Key hash=14695981039346656037ull;
    auto add=[&](Key word){hash=(hash^word)*1099511628211ull;};
    std::set<Key> ids;
    std::map<unsigned,int> forms;
    std::array<int,B::SpeciesCount> mix{};
    std::vector<double> latency;
    std::map<std::pair<int,int>,std::vector<R::Tree>> stands;
    std::set<std::pair<int,int>> seen;
    std::puts("Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown");
    for (int j=-V::Limit;j<V::Limit;++j)
    for (int i=-V::Limit;i<V::Limit;++i)
    {
        const V::PatchKey patch{land.Field.Seed,land.Digest,V::Revision,8,i,j,(i+j)%2 ? 1 : 4};
        int accepted=0,trunks=0;
        for (int slot=0;slot<16;++slot)
        {
            auto request=w.Input(0,0);
            request.Serial=1+seen.size();
            const auto id=R::PatchTile(request,patch,slot);
            if (!id) continue; // beyond the partial 512 m boundary
            const auto& r=id->Tile;
            assert(seen.emplace(r.X,r.Y).second);
            if (!R::InsideContactWindow(*id))
            {
                ++unknown;
                // The outer ring should be submerged even before the
                // contact solver. Check all original triangle corners.
                bool dry=false;
                for (int y=r.Y*12;y<=(r.Y+1)*12;y+=4)
                for (int x=r.X*12;x<=(r.X+1)*12;x+=4)
                    if (const auto q=land.At(x,y)) dry|=q->ElevationM>0.;
                positive+=int(dry);
                continue;
            }
            const auto start=Clock::now();
            plan->Reset();
            for (int n=0;n<20;++n)
                assert(plan->Advance(*id,land,w,cache.get())==(n<19 ? B::Status::Pending : B::Status::Ready));
            const auto* t=plan->Resolve(*id,w);
            assert(t);
            latency.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
            ++tiles;
            add(r.X);add(r.Y);
            physical+=t->Physical;
            accepted+=t->Layer.Count+t->Count;
            trunks+=t->Count;
            trees+=t->Count;
            herbs+=t->Layer.Count;
            if (t->Count>maxTile) {maxTile=t->Count;bestX=r.X;bestY=r.Y;}
            full+=int(t->Count>=4);
            for (const auto& p:t->Trees())
            {
                assert(ids.insert(p.Id).second && R::Approach(p) && V::Owner(p.X)==i && V::Owner(p.Y)==j);
                for (int u=r.X-1;u<=r.X+1;++u)
                for (int v=r.Y-1;v<=r.Y+1;++v)
                {
                    const auto other=stands.find({u,v});
                    if (other!=stands.end()) for (const auto& q:other->second) assert(!R::Compete(p,q));
                }
                stands[{r.X,r.Y}].push_back(p);
                ++forms[p.Form];
                above+=int(p.Z>80.);
                add(p.Id);add(p.Form);
                for (double value:{p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown,p.Radius,p.Height})
                    add(std::bit_cast<Key>(value));
                std::printf("%016llx,%u,%d,%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
                    p.Id,p.Form,p.I,p.J,p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown);
            }
            for (const auto& p:t->Layer.Plants())
            {
                assert(ids.insert(p.Id).second && V::Owner(p.X)==i && V::Owner(p.Y)==j);
                hash=B::PlacementDigest(hash,p);
                ++mix[int(p.Kind)];
                wet+=int(land.At(p.X,p.Y)->ChannelM<13.);
            }
        }
        maxPlants=std::max(maxPlants,accepted);
        maxTrees=std::max(maxTrees,trunks);
    }
    assert(seen.size()==86*86 && tiles==76*76 && unknown==1620);
    std::sort(latency.begin(),latency.end());
    std::fprintf(stderr,"digest=%08x signed=%zu covered=%d unknown=%d outer_positive=%d trees=%d physical=%d herbs=%d bank=%d high=%d stands=%d max_tile=%d at %d,%d patch_max=%d tree_max=%d hash=%016llx\n",
        land.Digest,seen.size(),tiles,unknown,positive,trees,physical,herbs,wet,above,full,maxTile,bestX,bestY,maxPlants,maxTrees,hash);
    for (auto [code,n]:forms) std::fprintf(stderr,"%u=%d ",code,n);
    std::fprintf(stderr,"\n");
    for (int k=0;k<B::SpeciesCount;++k) std::fprintf(stderr,"%s=%d ",B::Library[k].Name,mix[k]);
    std::fprintf(stderr,"\nhits=%d misses=%d tile_ms=%.4f/%.4f/%.4f/max%.4f\n",
        cache->Hits,cache->Misses,latency[tiles/2-1],latency[(tiles*95-1)/100],latency[(tiles*99-1)/100],latency.back());
}
