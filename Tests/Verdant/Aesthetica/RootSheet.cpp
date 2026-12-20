// Portable C++20 boundary and mixed-revision test, no other dependencies.
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/RootSheet.h"
#include <cassert>
#include <span>
#ifdef NDEBUG
#error Root sheet qualification requires assertions
#endif
namespace C=Verdant::Aesthetica::RootCollar;
namespace
{
struct Ticket
{
    unsigned Terrain,Forest;
    bool operator==(const Ticket&) const=default;
    bool Valid() const {return Terrain && Forest;}
};
constexpr Ticket key{4,7};
constexpr C::Sheet raw{85,0,C::Transfer::Raw};
struct Patch
{
    std::array<C::Pixel,33*33> Map{};
    unsigned Count=33*33;
    std::optional<std::span<const C::Pixel>> Resolve(Ticket k) const
    {
        if (!Count || k!=key) return {};
        return std::span<const C::Pixel>(Map.data(),Count);
    }
};
}

int main()
{
    using B=C::Borrow<Ticket,Patch>;
    Patch a,b,c,d;
    // The top-right corner of tile (-2,0) requires all four owners.
    // Poison both non-owned edges so a duplicated border cannot pass.
    a.Map.fill(C::Pixel{255,255,255,255});
    b.Map.fill(C::Pixel{255,255,255,255});
    c.Map.fill(C::Pixel{255,255,255,255});
    d.Map.fill(C::Pixel{255,255,255,255});
    a.Map[31*33+31]={127,0,0,0};
    b.Map[31*33]={0,127,0,0};
    c.Map[31]={0,0,127,0};
    d.Map[0]={0,0,0,127};
    B held[]={{key,raw,-2,0,&a},{key,raw,-1,0,&b},{key,raw,-2,1,&c},{key,raw,-1,1,&d}};
    const C::SheetReader reader{raw,[&](int x,int y)->const B* {
        if (x< -2 || x> -1 || y<0 || y>1) return nullptr;
        return &held[(x+2)+2*y];
    }};
    const auto probe=[&](){return C::Read(-64.5,62.5,[&](int x,int y){return reader(key,85,x,y);});};
    const auto s=probe();
    assert(s);
    constexpr double weights[]{.1875,.5625,.0625,.1875};
    for (int i=0;i<4;++i)assert(std::abs((*s)[i]-weights[i]*127./255.)<1.e-12);
    assert(!reader(key,86,-64,64) && !reader(key,85,-65,64) && !reader(key,85,0,0));
    const auto correct=held[3];
    held[3].Key.Forest=8;assert(!probe());held[3]=correct;
    held[3].Binding.Generation++;assert(!probe());held[3]=correct;
    held[3].Binding.Checksum++;assert(!probe());held[3]=correct;
    held[3].Binding.Mode=C::Transfer::Retained;assert(!probe());held[3]=correct;
    held[3].X=-2;assert(!probe());held[3]=correct;
    held[3].Field=nullptr;assert(!probe());held[3]=correct;
    d.Count=0;assert(!probe());
    d.Count=1088;assert(!probe());
    unsigned addresses=0;
    for(int x=-1026;x<=1026;++x)
    {
        const auto q=C::Axis::Owner(x);
        if(x%2 || std::abs(x)>1024){assert(!q);continue;}
        assert(q && q->Tile>=-16 && q->Tile<16 && q->Index>=0 && q->Index<=32);
        assert(q->Tile*64+2*q->Index==x && (q->Index==32)==(x==1024));
        ++addresses;
    }
    assert(addresses==1025);
}
