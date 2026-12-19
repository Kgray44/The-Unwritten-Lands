// Whole-island grant fit. Count possible submissions only. No GPU claims.
#include "ValeContacts.h"
#include <memory>

namespace
{
constexpr Roots::Tip Tips[]={
#include "WhortleFullTips.inl"
};
void Check(const W::World& w)
{
    const auto stand=std::make_unique<InitialFloor>(w,true);
    const auto& s=*stand;
    Roots::CheckRoots(s,Tips,s.Bilberry,1,[](unsigned code){
        assert(code==unsigned(Mosaic::Herb::Bilberry));
        return std::pair{0u,1};
    });
    for (const auto& p:s.Bilberry)
        assert(.30*p.Size<.44 && s.Clear(p.X,p.Y,.44,false));

    for (double range:{12.,36.})
    {
        std::size_t peak=0,nearby=0;
        const auto count=[&](double x,double y){
            return std::size_t(std::ranges::count_if(s.Bilberry,[&](const auto& p){
                return std::hypot(p.X-x,p.Y-y)<=range+.30*p.Size;
            }));
        };
        for (int x=0;x<=56;++x) peak=std::max(peak,count(x,0.));
        for (const auto& p:s.Bilberry) nearby=std::max(nearby,count(p.X,p.Y));
        std::printf("seed=%u range=%.0f early=%zu route=%zu Grove=%zu most_at_berry=%zu\n",
            w.Field.Seed,range,s.EarlyBilberry,peak,count(-269.132,-180.4811),nearby);
    }
}
}
int main()
{
    Check(V::Drumlins::Generate({204,512.,84.}));
    Check(V::Corries::Generate({232,512.,84.}));
    for (unsigned seed:{204u,232u}) Check(V::Seepage::Generate({seed,512.,84.}));
}
