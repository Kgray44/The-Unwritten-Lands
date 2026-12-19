// MSVC replay with the real accepted-tree fixture and final V3 channel packing.
// The fixture supplies its own Drumlins and Crags checks before this consumer.
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/LitterField.h"
#if defined(VERDANT_ARETES_SURVEY)
// WoodlandFixture with the additional Aretes::Inspect producer case.
#include <AretesFixture.h>
void FitAretes(V::World&);
#elif defined(VERDANT_CORRIES_CANOPY)
// Test-only specialization of WoodlandFixture with Corries::Inspect.
#include <CorriesFixture.h>
#else
#include <WoodlandFixture.h>
#endif
#include <fstream>
#include <limits>

using Grid=Verdant::Aesthetica::Litter::Grid;
static_assert(W::TextureSide==Grid::Size);
using Result=Grid::Result;
struct Gap
{
    const W::Canopy& Trees;
    auto Snapshot() const {return Trees.Snapshot();}
    bool Current(const W::World& World) const {return Trees.Current(World);}
    auto At(const W::World& World,double X,double Y) const
    {
        return X==100. ? std::optional<W::Floor>{} : Trees.At(World,X,Y);
    }
};

static void Save(std::span<const Grid::Texel> pixels,const char* file)
{
    assert(!std::ifstream(file).good() && pixels.size_bytes()==1052676);
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size_bytes()));
    assert(out.good());
}

static void Test(W::World world,const char* file,const char* coarseFile=nullptr)
{
    assert(world.Valid());
    WoodlandFixture site(world);
    if (world.Digest==0x845b1ddbu)
        assert(site.Parents.size()==1608 && site.Identity==0x6911f098e9386a2bull);
    W::Canopy trees;
    for (const auto& p:site.Parents) assert(trees.Add(p));
    assert(trees.Freeze(world));
    const auto id=trees.Snapshot();
    assert(id);
    if (world.Digest==0x996ef6ceu)
        assert(site.Parents.size()==1008 && site.Identity==0xb87cdc07da1d1bcbull && id==0x620447cf45bbd9c4ull);
#if defined(VERDANT_ARETES_SURVEY)
    assert(site.Parents.size()==1437 && site.Identity==0x9d1649c3ad0c67aaull);
    assert(std::count_if(site.Parents.begin(),site.Parents.end(),[](const auto& p){
        return Art::Find(p.Form)->Intent==Art::Collision::ExistingProxy;
    })==1358);
    // Same field, producer and digest, but different accepted roots.
    // Simulate a partial upload before selecting the refined surface.
    auto old=world;
    assert(old.TrialFloor);
    old.TrialFloor.reset();
    const WoodlandFixture prior(old);
    assert(prior.Parents.size()==1446 && prior.Identity==0x128116e085d8e493ull);
    assert(std::count_if(prior.Parents.begin(),prior.Parents.end(),[](const auto& p){
        return Art::Find(p.Form)->Intent==Art::Collision::ExistingProxy;
    })==1366);
    W::Canopy before;
    for (const auto& p:prior.Parents) assert(before.Add(p));
    assert(before.Freeze(old) && before.Snapshot()==0xb9fac58170fe6347ull && id==0x4582a3e09e605875ull);
    assert(!before.Current(world) && !trees.Current(old));
    Grid partial,switched,complete;
    for (int j=0;j<Grid::Size/2;++j)
    {
        assert(partial.Next(old,before,before.Snapshot())==Result::Partial);
        assert(switched.Next(old,before,before.Snapshot())==Result::Partial);
    }
    assert(partial.Next(world,trees,id)==Result::Invalid);
    assert(partial.Next(old,before,before.Snapshot())==Result::Invalid);
    assert(switched.Next(world,before,before.Snapshot())==Result::Invalid);
    assert(switched.Pixels(old,before,before.Snapshot()).empty());
    for (int j=0;j<Grid::Size;++j)
        assert(complete.Next(old,before,before.Snapshot())==(j+1==Grid::Size ? Result::Complete : Result::Partial));
    assert(complete.Pixels(world,trees,id).empty());
    assert(complete.Pixels(world,before,before.Snapshot()).empty());
    assert(complete.Pixels(old,trees,id).empty());
    const auto coarse=complete.Pixels(old,before,before.Snapshot());
#else
    assert(!coarseFile);
#endif
    W::Canopy alternate;
    assert(alternate.Freeze(world) && alternate.Snapshot()!=id);
    Grid invalid,stale,gap,missing,other;
    assert(invalid.Next(world,trees,0)==Result::Invalid);
    assert(invalid.Next(world,trees,id)==Result::Invalid);
    assert(stale.Next(world,trees,id)==Result::Partial);
    assert(stale.Next(world,trees,id+1)==Result::Invalid);
    assert(stale.Next(world,trees,id)==Result::Invalid);
    assert(gap.Next(world,Gap{trees},id)==Result::Invalid);
    assert(!gap.Rows() && gap.Pixels(world,trees,id).empty());
    assert(missing.Next(world,W::Canopy{},id)==Result::Invalid);
    assert(other.Next(world,trees,id)==Result::Partial);
    ++world.Digest;
    assert(other.Next(world,trees,id)==Result::Invalid);
    --world.Digest;
    Grid data;
    std::array<double,Grid::Size> elapsed;
    for (int j=0;j<Grid::Size;++j)
    {
        assert(data.Rows()==j && data.Pixels(world,trees,id).empty());
        const auto start=Clock::now();
        const auto advance=data.Next(world,trees,id);
        elapsed[j]=Milliseconds(start);
        assert(advance==(j+1==Grid::Size ? Result::Complete : Result::Partial));
    }
    auto raw=data.Pixels(world,trees,id);
    assert(raw.size_bytes()==1052676 && data.CapacityBytes()==raw.size_bytes());
    assert(data.Pixels(world,trees,id+1).empty());
    assert(data.Pixels(world,alternate,id).empty());
    assert(data.Pixels(world,alternate,alternate.Snapshot()).empty());
    assert(data.Next(world,trees,id)==Result::Complete);
#if defined(VERDANT_ARETES_SURVEY)
    assert(data.Pixels(old,trees,id).empty());
    assert(data.Pixels(old,before,before.Snapshot()).empty());
#endif
    std::array<int,4> active{};
    for (int y=0;y<Grid::Size;++y) for (int x=0;x<Grid::Size;++x)
    {
        const auto cell=raw[y*Grid::Size+x];
        const auto point=trees.At(world,x*2.-512.,y*2.-512.);
        assert(point && W::Channels(*point)==cell);
        for (int c=0;c<4;++c) active[c]+=cell[c]>=26;
    }
    std::sort(elapsed.begin(),elapsed.end());
    std::printf("%08x %zu parents %016llx. >=.10 %d %d %d %d. ms row p50/p95/max %.4f %.4f %.4f\n",
        world.Digest,site.Parents.size(),id,active[0],active[1],active[2],active[3],
        elapsed[256],elapsed[487],elapsed.back());
#if defined(VERDANT_ARETES_SURVEY)
    assert(coarse.size()==raw.size() && !std::equal(coarse.begin(),coarse.end(),raw.begin()));
    Save(coarse,coarseFile);
#endif
    if (file) Save(raw,file);
    ++world.Producer;
    assert(data.Pixels(world,trees,id).empty());
    --world.Producer;
    assert(data.Next(world,trees,id+1)==Result::Invalid && data.Pixels(world,trees,id).empty());
}

int main(int argc,char** argv)
{
#if defined(VERDANT_ARETES_SURVEY)
    assert(argc==3);
    auto island=V::Aretes::Generate({204,512.,84.});
    assert(island.Digest==0xcdc194a5u && island.Producer==0x54530116u);
    FitAretes(island);
    Test(island,argv[1],argv[2]);
#elif defined(VERDANT_CORRIES_CANOPY)
    assert(argc==2);
    const auto island=V::Corries::Generate({232,512.,84.});
    assert(island.Digest==0x996ef6ceu && island.Producer==0x54530110u);
    Test(island,argv[1]);
#else
    assert(argc==1 || argc==3);
    Test(V::Drumlins::Generate({204,512.,84.}),argc==3 ? argv[1] : nullptr);
    Test(V::Crags::Generate({204,512.,84.}),argc==3 ? argv[2] : nullptr);
#endif
}
