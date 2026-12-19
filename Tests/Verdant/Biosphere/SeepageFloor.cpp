// Detached Core 6993e286, Terra 61f9f83c. No editor or placement writes.
// Same terrain digest, different ecological producer. Build every layer
// afresh, including the route, instead of handing an old canopy to Freeze.
#include "InitialFloor.h"
#include "Verdant/Biosphere/Thicket.h"
#include <memory>
#include <tuple>

namespace
{
namespace Soil=Terra::Valley::Seepage;
using Keys=std::map<std::uint64_t,unsigned>;
using Cells=std::map<std::tuple<int,int,int>,Mosaic::Herb>;
struct Result
{
    Keys Trees,Bodies,Grants,Brush;
    Cells Herbs;
    std::vector<std::array<std::uint8_t,4>> Mask;
};

template<class Index>
void Delta(const char* title,const Index& a,const Index& b)
{
    int missing=0,changed=0;
    for (const auto& [id,kind]:a)
    {
        const auto p=b.find(id);
        if (p==b.end()) ++missing;
        else if (p->second!=kind) ++changed;
    }
    const int added=int(b.size())-int(a.size())+missing;
    std::printf("%s removed=%d added=%d retyped=%d\n",title,missing,added,changed);
}

void Screen(const InitialFloor& s,std::span<const W::Bud> rows,Keys& kept)
{
    std::uint64_t h=14695981039346656037ull;
    for (const auto& b:rows)
    {
        const double z=s.Ground(b.X,b.Y);
        if (!s.Clear(b.X,b.Y,b.RadiusM) || s.Floodplain(b.X,b.Y,z) ||
            z<=1.2+b.MaxGrade*b.SupportM*1.415+b.ReliefM ||
            !W::DryContact(*s.Land.Source,b,z,true)) continue;
        assert(kept.emplace(b.Id,b.Code).second);
        h=((h^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
    }
    std::printf(" screened=%zu/%zu id=%016llx",kept.size(),rows.size(),h);
}

Result Replay(const W::World& w,const W::World& other)
{
    const auto stand=std::make_unique<InitialFloor>(w,true);
    const auto& s=*stand;
    assert(s.Retained.Flowers.Disks.size()==std::size_t(s.Spikes) && s.Spikes>0);
    assert(s.Roots117.size()==s.Prior.size() && w.Producer!=other.Producer && w.Digest==other.Digest);
    Result result;
    W::Canopy canopy;
    for (const auto& p:s.Roots117)
        assert(result.Herbs.emplace(std::tuple(p.I,p.J,p.K),p.Kind).second);
    for (const auto& t:s.Parents)
    {
        assert(canopy.Add(t) && result.Trees.emplace(t.Id,t.Form).second);
        if (Art::Find(t.Form)->Intent==Art::Collision::ExistingProxy)
            assert(result.Bodies.emplace(t.Id,t.Form).second);
    }
    assert(canopy.Freeze(w) && !canopy.Current(other) && !canopy.At(other,0.,0.));
    std::printf("producer=%08x bodies=%zu vale=%zu early=%zu berries=%zu moss=%zu\n",
        w.Producer,result.Bodies.size(),s.Captured.size(),s.EarlyVale,s.Bilberry.size(),s.Moss.size());

    if (w.Producer==Soil::Producer)
    {
        const bool drum=w.Field.Seed==204;
        assert(s.Identity==(drum ? 0x4d723532562ef23aull : 0xbdc0c2eb7dc89b73ull));
        assert(result.Bodies.size()==(drum ? 1539u : 933u));
        assert(s.Prior.size()==(drum ? 17094u : 15008u) && s.Captured.size()==(drum ? 13085u : 11769u));
        assert(s.Bilberry.size()==(drum ? 1905u : 1603u) && s.Moss.size()==(drum ? 427u : 368u));
    }
    const auto start=Clock::now();
    W::Regeneration regrowth;
    W::Thicket brush;
    constexpr std::uint64_t ticket=417;
    assert(regrowth.Begin(canopy,w,ticket,s.Prior.size()));
    for (const auto& p:s.Prior) assert(regrowth.Keep(p.X,p.Y,p.R));
    double peak=0.;
    while (!regrowth.Ready())
    {
        const auto step=Clock::now();
        assert(regrowth.Step(canopy,w,ticket,16));
        peak=std::max(peak,Milliseconds(step));
    }
    assert(brush.Begin(canopy,w,ticket,regrowth));
    while (!brush.Ready())
    {
        const auto step=Clock::now();
        assert(brush.Step(canopy,w,ticket,regrowth,16));
        peak=std::max(peak,Milliseconds(step));
    }
    const double elapsed=Milliseconds(start);
    const auto floor=regrowth.Resolve(canopy,w,ticket);
    const auto shrubs=brush.Resolve(canopy,w,ticket,regrowth);
    assert(floor && shrubs && !regrowth.Resolve(canopy,other,ticket) &&
           !brush.Resolve(canopy,other,ticket,regrowth) && !brush.Resolve(canopy,w,ticket+1,regrowth));
    Screen(s,*floor,result.Grants);
    Screen(s,*shrubs,result.Brush);
    std::printf(" plan_ms=%.4f peak16_ms=%.4f capacity=%zu\n",elapsed,peak,regrowth.Bytes()+brush.Bytes());
    std::uint64_t hash=14695981039346656037ull;
    const auto fold=[&](std::uint64_t value){hash=(hash^value)*1099511628211ull;};
    for (const auto& [key,kind]:result.Herbs)
    {
        const auto [x,y,k]=key;
        fold(unsigned(x));fold(unsigned(y));fold(unsigned(k));fold(unsigned(kind));
    }
    if (w.Producer==Soil::Producer)
        assert(hash==(w.Field.Seed==204 ? 0xbef84017e2c44ab4ull : 0xa2a3d4f13feaa3eeull));
    std::printf("floor receipt=%016llx",hash);
    hash=14695981039346656037ull;
    result.Mask.reserve(W::TextureSide*W::TextureSide);
    for (int j=0;j<W::TextureSide;++j)
    for (int i=0;i<W::TextureSide;++i)
    {
        const auto b=canopy.At(w,2.*i-512.,2.*j-512.);
        assert(b);
        result.Mask.push_back(W::Channels(*b));
        for (auto channel:result.Mask.back()) fold(channel);
    }
    if (w.Producer==Soil::Producer)
        assert(hash==(w.Field.Seed==204 ? 0x88e2da2c9f31f48full : 0x0d304e56a5654f7dull));
    std::printf(" RGBA8=%016llx\n",hash);
    return result;
}

void Compare(const W::World& a)
{
    const auto b=Soil::Generate(a.Field);
    assert(a.Valid() && b.Valid() && b.Producer==Soil::Producer && a.Digest==b.Digest);
    const auto stamp=Soil::FieldStamp(b);
    assert(stamp==(a.Field.Seed==204 ? Soil::DrumlinsStamp : Soil::CorriesStamp));
    auto mislabeled=a;
    mislabeled.Producer=b.Producer;
    assert(Soil::FieldStamp(mislabeled)!=stamp);
    int changed=0;
    for (std::size_t i=0;i<a.Nodes.size();++i)
    {
        const auto& p=a.Nodes[i];
        const auto& q=b.Nodes[i];
        assert(p.Cm==q.Cm && p.AreaM2==q.AreaM2);
        if (p.Moisture==q.Moisture) continue;
        assert(p.ChannelM>20. && p.CoastM>20. && p.Cm>200);
        ++changed;
    }
    assert(changed>0);
    const Result old=Replay(a,b),fresh=Replay(b,a);
    std::printf("seed=%u stamp=%08x moisture_nodes=%d\n",a.Field.Seed,stamp,changed);
    Delta("trees",old.Trees,fresh.Trees);
    Delta("bodies",old.Bodies,fresh.Bodies);
    Delta("floor",old.Herbs,fresh.Herbs);
    Delta("regrowth",old.Grants,fresh.Grants);
    Delta("brush",old.Brush,fresh.Brush);
    assert(old.Trees!=fresh.Trees && old.Herbs!=fresh.Herbs && old.Grants!=fresh.Grants);
    int pixels[4]={};
    for (std::size_t i=0;i<fresh.Mask.size();++i)
        for (unsigned c=0;c<4;++c) pixels[c]+=old.Mask[i][c]!=fresh.Mask[i][c];
    assert(pixels[2]>0);
    std::printf("mask changes needles=%d leaves=%d moss=%d disturbance=%d\n",
        pixels[0],pixels[1],pixels[2],pixels[3]);
}
}

int main()
{
    Compare(V::Drumlins::Generate({204,512.,84.}));
    Compare(V::Corries::Generate({232,512.,84.}));
}
