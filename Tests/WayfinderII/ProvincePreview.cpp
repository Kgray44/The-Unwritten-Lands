// CPU fixture for Core's isolated Province qualification. One retained
// chart and one ground at a time. No save, spawn, travel or engine call.
#include "Verdant/Terra/ProvinceGround.h"
#include "UI/WayfinderII/ProvincePreview.h"
#include "UI/WayfinderII/WorldSheet.h"
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <string_view>

namespace W=WayfinderII;
namespace P=Verdant::Province;

constexpr bool SeedLimits()
{
    W::ProvinceDigits D;
    if (!D.Add(0) || D.Count!=1 || D.Value) return false;
    D.Erase();
    for (unsigned V:{4u,2u,9u,4u,9u,6u,7u,2u,9u})
        if (!D.Add(V)) return false;
    if (D.Add(6) || D.Count!=9 || !D.Add(5) || D.Value!=0xffffffffu || D.Add(0)) return false;
    D.Erase();
    return D.Value==429496729u && !D.Add(10);
}
static_assert(SeedLimits());

int main(int argc,char** argv)
{
    const auto Seed=argc>1 ? std::uint32_t(std::strtoul(argv[1],nullptr,10)) : 204u;
    const auto Chart=P::Make(Seed);
    // Optional fresh spurs and tidal outlet mode. No reroll or fallback.
    const bool Spur=argc>2 && std::string_view(argv[2])=="spur";
    std::atomic_bool Cancel{true};
    assert(!Terra::Province::Ground::SurveySpur(Seed,Chart,Cancel).Valid());
    Cancel.store(false);
    const auto Land=Spur ? Terra::Province::Ground::SurveySpur(Seed,Chart,Cancel) :
                           Terra::Province::Ground::Build(Seed,Chart);
    const std::uint32_t Edition=Spur ? 2u : 1u; // local fixture versions
    if (!Land.Valid()) return 2;
    const auto Keep=[]{return true;};
    const auto Output=W::MakePreview(Chart,Land,Edition,Keep);
    if (!Output) return 3;
    const auto& R=Output->Receipt;
    assert(R.Seed==Seed && R.Layout==Chart.Signature() && R.Ground==Land.Digest());
    assert(W::SameProvince(R,Chart,Land,Edition) && !W::SameProvince(R,Chart,Land,Edition+1));
    auto Other=R;
    ++Other.Ground;
    assert(!W::SameProvince(Other,Chart,Land,Edition));
    Other=R;
    ++Other.Layout;
    assert(!W::SameProvince(Other,Chart,Land,Edition));
    Other=R;
    ++Other.ChartRevision;
    assert(!W::SameProvince(Other,Chart,Land,Edition));
    assert(!W::MakePreview(P::Make(Seed^1u),Land,Edition,Keep));
    assert(!W::MakePreview(Chart,Land,0,Keep));
    int Calls=0;
    assert(!W::MakePreview(Chart,Land,Edition,[&]{return ++Calls<5;}));
    const auto Again=W::MakePreview(Chart,Land,Edition,Keep);
    if (!Again || Again->Receipt!=R || Again->Image.Pixels!=Output->Image.Pixels ||
        Again->Image.Angles!=Output->Image.Angles) return 4;
    const auto& Map=Output->Image;
    assert(Map.Layout==R.Layout && Map.Terrain==R.Ground);
    assert(Map.Pixels.size()==128u*128u && Map.U==(Chart.Start.Y+1024.)/2048. &&
        Map.V==(1024.-Chart.Start.X)/2048.);
    std::uint64_t Raster=14695981039346656037ull;
    for (const auto C:Map.Pixels)
        for (const auto Value:{C.R,C.G,C.B}) Raster=(Raster^Value)*1099511628211ull;
    std::printf("version=%u chart=%llx ground=%llx map=%llx land=%u%%\n",R.Version,
        static_cast<unsigned long long>(R.Layout),static_cast<unsigned long long>(R.Ground),
        static_cast<unsigned long long>(Raster),Output->LandPercent);
    return 0;
}
