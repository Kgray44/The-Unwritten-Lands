#pragma once
#include "DistrictBarDetail.h"

namespace Verdant::Ecoregions::District::Bar
{
// Preserve the original preview's colour treatment without painting its
// river over the new section. Anchor is the decoded original Paint pixel.
// Palette is Core's decoded, already shaded land, with the refined beach
// flag. River and Sea receive no land light. Encode only the final result.
inline std::optional<Preview::Linear> Blend(const Preview::Portions& Base,
    const DetailPixel& Pixel,const Preview::Linear& Anchor,const Preview::Palette& Palette,
    const Preview::Linear& River,const Preview::Linear& Sea)
{
    if (Pixel.Index>=Preview::Side*Preview::Side) return {};
    constexpr unsigned Water=FamilyCount,Ocean=Water+1;
    using Areas=std::array<unsigned,FamilyCount+2>;
    Areas Old{},New{};
    const auto Add=[](Areas& A,const Preview::Portions& P,unsigned Scale){
        if (P.Land>16 || P.River>16 || P.Sea>16 || P.Land+P.River+P.Sea!=16) return false;
        unsigned Dry=0;
        for (unsigned I=0;I<FamilyCount;++I)
        {
            if (P.Counts[I]>16) return false;
            Dry+=P.Counts[I];
            A[I]+=Scale*P.Counts[I];
        }
        A[Water]+=Scale*P.River;
        A[Ocean]+=Scale*P.Sea;
        return Dry==P.Land;
    };
    if (!Add(Old,Base,16)) return {};
    for (const auto& P:Pixel.Blocks) if (!Add(New,P,1)) return {};

    // Same portions, even if redistributed among blocks, must give the
    // exact retained ink. Respect even a narrow new class by its area.
    unsigned Shared=0;
    Preview::Linear Before{},After{};
    const auto Unit=[](double X){return X>=0. && X<=1.;};
    for (unsigned I=0;I<Old.size();++I)
    {
        Shared+=std::min(Old[I],New[I]);
        const auto& Ink=I==Water ? River : I==Ocean ? Sea : Palette[I];
        for (unsigned K=0;K<3;++K)
        {
            if (!Unit(Ink[K]) || !Unit(Anchor[K])) return {};
            Before[K]+=Ink[K]*(Old[I]/256.);
            After[K]+=Ink[K]*(New[I]/256.);
        }
    }
    if (Pixel.BetweenControl>Base.Land || Pixel.BetweenLand>256-New[Water]-New[Ocean]) return {};
    if (Shared==256) return Anchor;

    // Transfer only the *difference* between the original preset and a
    // plain area mix. Bound it by surviving area and each broad medium.
    // In particular no accent survives a removed channel, beach or land.
    double Keep=Shared/256.;
    const auto Limit=[&](unsigned A,unsigned B){
        if (A) Keep=std::min(Keep,double(B)/A);
    };
    Limit(Old[Water],New[Water]);
    Limit(Old[Ocean],New[Ocean]);
    Limit(16*Base.Land,256-New[Water]-New[Ocean]);

    // Crossing a coarse centre can trade an entire 4 m vote between
    // the bar and its channels. Retire the aliased accent smoothly when
    // both the interchannel area and the actual palette counts disagree.
    // A change in geometric attribution alone cannot recolour the cell.
    const unsigned Coarse=16*Pixel.BetweenControl;
    const unsigned Delta=std::max(Coarse,Pixel.BetweenLand)-std::min(Coarse,Pixel.BetweenLand);
    const double Taper=std::min({Delta,256-Shared,16u})/16.;
    Keep=std::min(Keep,1.-Taper*Taper*(3.-2.*Taper));

    // One common gain keeps the direction of the colour correction even
    // for saturated palettes. Only round-off is clamped after this bound.
    for (unsigned K=0;K<3;++K)
    {
        const double D=Anchor[K]-Before[K];
        if (D>0.) Keep=std::min(Keep,(1.-After[K])/D);
        if (D<0.) Keep=std::min(Keep,After[K]/-D);
    }
    for (unsigned K=0;K<3;++K)
        After[K]=std::clamp(After[K]+std::max(0.,Keep)*(Anchor[K]-Before[K]),0.,1.);
    return After;
}
}
