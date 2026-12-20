#pragma once
#include "ProvinceInk.h"
#include "../../Verdant/Ecoregions/DistrictBarDetail.h"

namespace WayfinderII::ProvinceInk
{
namespace Fork=Verdant::Ecoregions::District::Bar;
namespace Detail
{
// The atlas takes display bytes. Blend areas in linear light before packing.
inline Survey::Linear Decode(Tint Colour)
{
    const auto F=[](double Code)
    {
        const double C=std::clamp(Code/255.,0.,1.);
        return C<=.04045 ? C/12.92 : std::pow((C+.055)/1.055,2.4);
    };
    return {F(Colour.R),F(Colour.G),F(Colour.B)};
}

inline std::optional<RGB> ForkPixel(const Survey::Result& Map,const Fork::DetailPixel& Pixel)
{
    constexpr int N=Survey::Side;
    if (Map.Cells.size()!=N*N || Pixel.Index>=N*N) return {};
    const int X=int(Pixel.Index%N),Y=int(Pixel.Index/N);
    const auto& P=Map.Cells[Pixel.Index];
    const bool Beach=std::any_of(Pixel.Blocks.begin(),Pixel.Blocks.end(),
        [](const auto& Block){return Block.Sea!=0;});
    Survey::Palette Palette{};
    for (unsigned I=0;I<Palette.size();++I)
        Palette[I]=Decode(Relief(Map,X,Y,Ground(Family(I)),Beach));
    const auto Sea=Mix({25,57,70},{65,114,122},(P.HeightM+26.)/26.);
    const auto Areas=Fork::Mix(Pixel,Palette,Decode({53,141,160}),Decode(Sea));
    if (!Areas) return {};
    const auto F=[](double C)
    {
        return 255.*(C<=.0031308 ? 12.92*C : 1.055*std::pow(C,1./2.4)-.055);
    };
    return Tint{F((*Areas)[0]),F((*Areas)[1]),F((*Areas)[2])}.Pack();
}
}

// Use only on the retained split-channel draft. Replace complete pixels,
// including the coarse river accent, so neither branch is counted twice.
template<class Continue>
std::optional<Print> PaintFork(const Survey::Result& Map,const Verdant::Province::Chart& Chart,
    const Terra::Province::Ground& Terrain,const Profile* Arrival,const Continue& Keep)
{
    if (!Keep() || !Terrain.Valid() || !Terrain.Bar()) return {};
    auto Image=Paint(Map,Chart.Signature(),Terrain.Digest(),Arrival,Keep);
    if (!Image) return {};
    const auto DetailMap=Fork::Refine(Chart,Terrain,Map,Keep);
    if (!DetailMap || DetailMap->Pixels.empty() || DetailMap->BaseMap!=Map.MapSignature ||
        DetailMap->Layout!=Image->Layout || DetailMap->Terrain!=Image->Terrain) return {};
    for (const auto& Pixel:DetailMap->Pixels)
    {
        if (!Keep()) return {};
        const auto Ink=Detail::ForkPixel(Map,Pixel);
        if (!Ink) return {};
        Image->Pixels[Pixel.Index]=*Ink;
    }
    if (!Keep() || Terrain.Digest()!=Image->Terrain || Chart.Signature()!=Image->Layout) return {};
    return Image;
}
}
