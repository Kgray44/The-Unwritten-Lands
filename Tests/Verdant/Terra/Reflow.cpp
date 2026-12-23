#include "Verdant/Terra/Storm.h"
#include "Verdant/Terra/Couloirs.h"
#include "Verdant/Terra/Benches.h"
#include <chrono>
#include <cstdio>
#include <cassert>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
namespace RF=V::Crags::Rockfall;
using Clock=std::chrono::steady_clock;
using Grid=Terra::Erosion::Grid;

static void Regress(const V::World& w,Coast::U32 signature)
{
    assert(w.Valid() && w.Digest==signature);
    V::World flow,ref;
    Grid grid(V::Count);
    std::array<double,9> original{},current{};
    const auto run=[&](bool full,int sample)
    {
        auto& dst=full?ref:flow;
        dst.Nodes.assign(V::Count,{});
        for(int k=0;k<V::Count;++k) grid[k].Z=.01*w.Nodes[k].Cm;
        const auto begin=Clock::now();
        const bool ok=full?V::Detail::Connect(dst,grid):RF::Reflow(dst,grid,w.Nodes);
        const double ms=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        assert(ok && dst.FillM3==0.);
        (full?original:current)[sample]=ms;
    };
    for (int i=0;i<int(current.size());++i)
    {
        run(i%2==0,i);
        run(i%2!=0,i);
        assert(ref.Nodes==flow.Nodes);
    }
    int ocean=0,dry=0;
    for(int k=0;k<V::Count;++k)
    {
        const auto& a=w.Nodes[k];
        const auto& b=flow.Nodes[k];
        assert(a.Cm==b.Cm && a.Receiver==b.Receiver && a.AreaM2==b.AreaM2);
        if (b.Cm<=0) ocean+=b.AreaM2;
        else dry+=V::Step*V::Step;
    }
    assert(ocean>0 && ocean==dry);
    std::sort(original.begin(),original.end());
    std::sort(current.begin(),current.end());
    std::printf("%08x area %d median ms %.4f -> %.4f\n",w.Digest,ocean,original[4],current[4]);
}

static void Reject(const V::World& w)
{
    Grid grid(V::Count);
    V::World dst;
    const auto check=[&](int k,int cm)
    {
        dst.Nodes.assign(V::Count,{});
        for(int n=0;n<V::Count;++n) grid[n].Z=.01*w.Nodes[n].Cm;
        grid[k].Z=.01*cm;
        assert(!RF::Reflow(dst,grid,w.Nodes));
    };
    const int mid=V::Index(128,128);
    assert(w.Nodes[mid].Cm>100);
    check(mid,1); // Positive enclosed pit would require a fill.
    check(mid,0);
    check(0,1);
    check(0,w.Nodes[0].Cm-1);
    grid.pop_back();
    assert(!RF::Reflow(dst,grid,w.Nodes));

    // A different, otherwise viable mesh transport path must stop
    // upstream of a protected part of the active creek catchment.
    RF::Land land(V::Count);
    RF::Reserve(w,land);
    for (int i=0;i<w.Course.Count;++i) assert(land[w.Course.Points[i].Index].Basin);
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=w.Nodes[k];
        assert(!land[k].Basin || land[k].Locked);
        if (a.Receiver>=0 && land[a.Receiver].Basin) assert(land[k].Basin);
    }
    RF::Draws(w,land);
    RF::Weather(w,land);
    auto probe=land;
    V::Couloirs::Ledger live;
    assert(V::Couloirs::Melt::Carry(w,probe,live));
    int source=-1;
    for (int k=0;k<V::Count;++k)
        if (probe[k].Removed>0 && w.Nodes[probe[k].Next].Cm>0) {source=k;break;}
    assert(source>=0);
    auto& barrier=land[land[source].Next];
    barrier.Basin=true;
    barrier.Locked=true;
    V::Couloirs::Ledger stopped;
    assert(V::Couloirs::Melt::Carry(w,land,stopped));
    assert(land[source].Removed==0 && stopped.CutCm<live.CutCm);
}

int main()
{
    const Coast::Field f{204,512.,84.};
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Regress(V::Crags::Generate(f),V::Crags::Signature);
    Regress(V::Spurs::Generate(f),V::Spurs::Signature);
    Regress(V::Benches::Generate(f),V::Spurs::Signature);
    Regress(V::Till::Generate(f),V::Till::Signature);
    for (const auto& pair:V::Shore::Trials)
        Regress(V::Shore::Generate({pair.Seed,512.,84.}),pair.Digest);
    Regress(V::Storm::Generate(f),V::Storm::Signature);
    const auto w=V::Couloirs::Generate(f);
    Regress(w,V::Couloirs::Signature);
    Reject(w);
    std::puts("PASS identical drainage, ocean and protected basin");
}
