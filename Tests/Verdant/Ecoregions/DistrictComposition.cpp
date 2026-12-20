#include "Verdant/Ecoregions/DistrictComposition.h"
#include <cstdio>
#include <cstdlib>

namespace V=Verdant::Ecoregions::District::Preview;
using F=Verdant::Ecoregions::Family;
#define EXPECT_MIX(Expr) do { if (!(Expr)) {std::printf("FAIL line %d: %s\n",__LINE__,#Expr); std::exit(1);}} while(false)

int main()
{
    V::Result R;
    R.Fine.assign(512*512,std::uint8_t(V::NonLand));
    R.Cells.resize(128*128);
    constexpr unsigned Wood=unsigned(F::Mixed),Bank=unsigned(F::Riparian);
    constexpr unsigned Pixel=57*128+93;
    const unsigned First=4*57*512+4*93;
    for (unsigned I=0;I<16;++I)
    {
        const unsigned K=First+512*(I/4)+I%4;
        if (I%4!=3)
        {
            R.Fine[K]=std::uint8_t(I%4==0 ? Bank : Wood);
            ++R.Cells[Pixel].Land;
        }
        else ++R.Cells[Pixel].River;
    }
    R.Coverage.Regions[Wood].Dominant=8;
    R.Coverage.Regions[Bank].Dominant=4;
    V::Raster::Reduce(R);
    const auto Before=R.MapSignature;
    const auto P=V::Composition(R,Pixel);
    EXPECT_MIX(P && P->Land==12 && P->River==4 && !P->Sea);
    EXPECT_MIX(P->Fraction(F::Riparian)==.25 && P->Fraction(F::Mixed)==.50);
    EXPECT_MIX(R.Missed==(1u<<Bank) && R.Cells[Pixel].Dominant==Wood);
    V::Palette Channels{};
    Channels[Wood]={1.,0.,0.};
    Channels[Bank]={0.,1.,0.};
    const auto Sample=V::DryMix(*P,Channels);
    EXPECT_MIX(Sample && std::abs((*Sample)[0]-2./3.)<1.e-10 && std::abs((*Sample)[1]-1./3.)<1.e-10);
    const auto Ocean=V::Composition(R,Pixel-1);
    EXPECT_MIX(Ocean && Ocean->Sea==16 && !V::DryMix(*Ocean,Channels));
    EXPECT_MIX(R.MapSignature==Before && R.Missed==(1u<<Bank));
    EXPECT_MIX(!V::Composition(R,128*128));
    R.Cells[Pixel].River=5;
    EXPECT_MIX(!V::Composition(R,Pixel));
    std::puts("PASS narrow habitat retained only in proportional dry colour");
}
