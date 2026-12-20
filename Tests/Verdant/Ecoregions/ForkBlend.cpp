#include "UI/WayfinderII/ProvinceForkInk.h"
#include "Verdant/Ecoregions/DistrictBarBlend.h"
#include <cstdio>
#include <cstdlib>

namespace Ink=WayfinderII::ProvinceInk;
namespace UI=Ink::Detail;
namespace V=Ink::Survey;
namespace Bar=Ink::Fork;
using Parts=std::array<unsigned,4>;
constexpr unsigned Meadow=unsigned(Ink::Family::Meadow),Forest=unsigned(Ink::Family::Mixed);
#define REQUIRE_BLEND(x) do { if (!(x)) {std::printf("BLEND_FAIL line=%d\n",__LINE__);std::exit(1);} } while(false)

static Bar::DetailPixel Tile(unsigned Index,Parts A)
{
    Bar::DetailPixel P;
    P.Index=Index;
    unsigned J=0;
    for (unsigned I=0;I<A.size();++I)
    for (unsigned K=0;K<A[I];++K)
    {
        REQUIRE_BLEND(J<256);
        auto& Q=P.Blocks[(J++)/16];
        if (I<2) {++Q.Land; ++Q.Counts[I ? Forest : Meadow];}
        else if (I==2) ++Q.River;
        else ++Q.Sea;
    }
    REQUIRE_BLEND(J==256);
    return P;
}

static int Gap(Ink::RGB A,Ink::RGB B)
{
    return std::max({std::abs(int(A.R)-B.R),std::abs(int(A.G)-B.G),std::abs(int(A.B)-B.B)});
}

int main()
{
    V::Result Map{};
    Map.Layout=1;
    Map.Terrain=2;
    Map.Fine.assign(V::Side*V::Side*16,std::uint8_t(V::NonLand));
    Map.Cells.resize(V::Side*V::Side);
    std::vector<Parts> Plans;
    for (unsigned M=0;M<=16;++M)
    for (unsigned F=0;M+F<=16;++F)
    for (unsigned R=0;M+F+R<=16;++R)
    {
        const unsigned I=unsigned(Plans.size());
        Plans.push_back({M,F,R,16-M-F-R});
        auto& P=Map.Cells[I];
        P.Land=M+F;
        P.River=R;
        P.Votes=std::max(M,F);
        // Forest precedes Meadow on a tie.
        if (P.Land) P.Dominant=M>F ? Meadow : Forest;
        Map.Coverage.Land+=P.Land;
        const unsigned Start=(I/V::Side)*4*512+(I%V::Side)*4;
        for (unsigned J=0;J<P.Land;++J)
            Map.Fine[Start+(J/4)*512+J%4]=std::uint8_t(J<M ? Meadow : Forest);
    }
    const auto Original=Ink::Paint(Map,1,2,nullptr,[]{return true;});
    REQUIRE_BLEND(Original && Plans.size()==969);
    unsigned Different=0,Transfers=0;
    int Peak=0,OldPeak=0,NewPeak=0;
    for (unsigned I=0;I<Plans.size();++I)
    {
        const auto Anchor=Original->Pixels[I];
        auto A=Plans[I];
        for (auto& N:A) N*=16;
        const auto P=Tile(I,A);
        const auto Raw=UI::ForkPixel(Map,P);
        REQUIRE_BLEND(Raw && UI::ForkPixel(Map,P,Anchor)==Anchor);
        Different+=*Raw!=Anchor;
        Peak=std::max(Peak,Gap(*Raw,Anchor));
        for (unsigned J=0;J<4;++J)
        for (unsigned K=0;K<4;++K)
        {
            if (!A[J] || J==K) continue;
            auto Next=A;
            --Next[J]; ++Next[K];
            const auto Q=Tile(I,Next);
            const auto Bare=UI::ForkPixel(Map,Q),Changed=UI::ForkPixel(Map,Q,Anchor);
            REQUIRE_BLEND(Bare && Changed);
            ++Transfers;
            OldPeak=std::max(OldPeak,Gap(*Bare,Anchor));
            NewPeak=std::max(NewPeak,Gap(*Changed,Anchor));
        }
        if (A[2])
        {
            const auto Dry=Tile(I,{256,0,0,0});
            REQUIRE_BLEND(UI::ForkPixel(Map,Dry,Anchor)==UI::Ground(Ink::Family::Meadow).Pack());
        }
        if (A[0]==256)
        {
            auto Q=Tile(I,{208,16,32,0});
            for (auto& Block:Q.Blocks)
            {
                Block.Counts[unsigned(Ink::Family::Dune)]=Block.Counts[Forest];
                Block.Counts[Forest]=0;
            }
            const Ink::RGB Target{178,178,125};
            REQUIRE_BLEND(UI::ForkPixel(Map,Q,Anchor)==Target);
            ++Q.Blocks.back().Counts[Forest];
            REQUIRE_BLEND(!UI::ForkPixel(Map,Q,Anchor));
        }
    }
    // A dry emergence from a previously empty sea pixel has no old
    // contribution. Directional relief acts once, on land alone.
    constexpr unsigned Mid=64*128+64;
    const Ink::RGB River{53,141,160};
    for (int Offset:{1,128})
    {
        Ink::RGB Dark{},Bright{};
        for (int Sign:{-1,1})
        {
            Map.Cells[Mid+Offset].HeightM=16.*Sign;
            Map.Cells[Mid-Offset].HeightM=-16.*Sign;
            const auto A=Original->Pixels[Mid];
            const auto Dry=UI::ForkPixel(Map,Tile(Mid,{256,0,0,0}),A);
            REQUIRE_BLEND(Dry && UI::ForkPixel(Map,Tile(Mid,{0,0,256,0}),A)==River);
            const auto Expected=(UI::Ground(Ink::Family::Meadow)*(1.+Sign*.19)).Pack();
            REQUIRE_BLEND(*Dry==Expected);
            (Sign==1 ? Bright : Dark)=*Dry;
            Map.Cells[Mid+Offset].HeightM=Map.Cells[Mid-Offset].HeightM=0.;
        }
        REQUIRE_BLEND(Bright.R>Dark.R && Bright.G>Dark.G && Bright.B>Dark.B);
    }
    std::printf("FORK_BLEND matched=%zu old_changed=%u old_peak=%d transfers=%u step=%d/%d\n",
        Plans.size(),Different,Peak,Transfers,OldPeak,NewPeak);
    REQUIRE_BLEND(Different>0 && Transfers==9792 && NewPeak<=6 && NewPeak<OldPeak);
}
