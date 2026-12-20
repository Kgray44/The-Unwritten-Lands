#include "Verdant/Ecoregions/DistrictBarDetail.h"
#include <cstdio>
#include <cstdlib>

namespace B=Verdant::Ecoregions::District::Bar;
namespace R=B::DetailRaster;
namespace V=Verdant::Ecoregions::District::Preview;
#define CHECK_DETAIL(x) do {if (!(x)) {std::printf("FAIL BAR_DETAIL line=%d\n",__LINE__);std::exit(1);}} while(false)

int main()
{
    constexpr unsigned Index=63*128+64; // X and Y in [0,16]
    V::Palette Colours{};
    Colours[2]={1.,0.,0.};
    Colours[7]={0.,1.,0.};
    const V::Linear Water{0.,0.,1.};
    const V::Linear Expected{13./16.,1./16.,2./16.};
    unsigned Hidden=0,Draws=0,Probes=0;
    for (int I=0;I<52;++I)
    {
        // Leave both channels in the pixel. No sample lies on an edge.
        const double Centre=1.625+.25*I;
        const auto Read=[&](double X,double Y)->std::optional<R::Ink>{
            ++Probes;
            if (X<=0. || X>=16. || Y<=0. || Y>=16.) return {};
            const double D=std::abs(Y-Centre);
            if (D<.5) return R::Ink{7,false,true};
            if (D<1.5) return R::Ink{V::NonLand,true,false};
            return R::Ink{2,false,false};
        };
        const auto P=R::Draw(Index,Read);
        CHECK_DETAIL(P && P->BetweenLand==16);
        bool Seen=false;
        for (double Y:{2.,6.,10.,14.}) Seen|=std::abs(Y-Centre)<.5;
        Hidden+=!Seen;
        const auto Ink=B::Mix(*P,Colours,Water,{});
        CHECK_DETAIL(Ink && *Ink==Expected);
        V::Linear Sum{};
        for (unsigned J=0;J<16;++J)
        {
            const auto C=B::Mix(*P,Colours,Water,{},J);
            CHECK_DETAIL(C);
            for (unsigned K=0;K<3;++K) Sum[K]+=(*C)[K]/16.;
        }
        CHECK_DETAIL(Sum==Expected);
        ++Draws;
    }
    CHECK_DETAIL(Draws==52 && Probes==52*256 && Hidden==36);
    const auto NorthWest=R::Draw(0,[](double X,double Y)->std::optional<R::Ink>{
        if (X==1023.5 && Y==-1023.5) return R::Ink{7,false,true};
        return R::Ink{V::NonLand,false,false};
    });
    CHECK_DETAIL(NorthWest && NorthWest->Blocks[0].Land==1 && NorthWest->Blocks[15].Sea==16);
    auto Invalid=*NorthWest;
    ++Invalid.Blocks[1].Sea;
    CHECK_DETAIL(!B::Mix(Invalid,Colours,Water,{}));
    CHECK_DETAIL(!R::Draw(Index,[](double,double)->std::optional<R::Ink>{return {};}));
    CHECK_DETAIL(!R::Draw(Index,[](double,double)->std::optional<R::Ink>{return R::Ink{7,true,true};}));
    std::printf("BAR_DETAIL fixtures=%u implicit_losses=%u fine_probes=%u\n",Draws,Hidden,Probes);
}
