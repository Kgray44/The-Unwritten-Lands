#pragma once

#include "TreeGrip.h"

namespace Tether::TreeGrip
{
// In the impact frame used by Survey. +X into the stem. First touch
// means the first non-penetrating contact along the actual shoe stroke.
// Clear includes the intervening branch, foliage and moving arm envelope.
struct Shoe
{
    Point FirstCm{},Normal{};
    bool Clear=false;
    bool operator==(const Shoe&) const=default;
};
struct Tier
{
    Id Feature=0,Revision=0;
    unsigned Index=4;
    Point NoseCm{};
    bool ApproachClear=false,BridgeClear=false;
    std::array<Shoe,4> Shoes{};
    bool operator==(const Tier&) const=default;
};
struct Bark
{
    Id Revision=0;
    Point LocalImpactCm{},LocalNormal{};
    std::array<Tier,4> Tiers{};
    bool operator==(const Bark&) const=default;
    bool Matches(Id Stem,Point LocalCm,Point Normal,double Radius) const
    {
        if (!Stem || !Revision || !FiniteCm(LocalImpactCm) || !FiniteCm(LocalNormal) ||
            !FiniteCm(Radius) || Radius<MinRadius || Radius>MaxRadius ||
            LocalCm!=LocalImpactCm || Normal!=LocalNormal ||
            std::abs(LocalNormal.Size()-1.)>.0001) return false;
        for (unsigned J=0;J<Tiers.size();++J)
        {
            const auto& Layer=Tiers[J];
            if (Layer.Feature!=Stem || Layer.Revision!=Revision || Layer.Index!=J ||
                !Layer.ApproachClear || !Layer.BridgeClear ||
                !FiniteCm(Layer.NoseCm) || Layer.NoseCm.Size()>.05) return false;
            for (int I=0;I<4;++I)
            {
                const auto& Site=Layer.Shoes[I];
                const auto Expected=Pad(Radius,I);
                const Point Outward{0.,double(Side(I)),0.};
                if (!Site.Clear || !FiniteCm(Site.FirstCm) || !FiniteCm(Site.Normal) ||
                    std::abs(Site.Normal.Size()-1.)>.0001 ||
                    Site.Normal.Dot(Outward)<=0. ||
                    (Site.FirstCm-Expected).Size()>.05) return false;
                const Point Centre=Site.FirstCm+Site.Normal*PadRadius;
                if ((Centre-(Expected+Outward*PadRadius)).Size()>.05) return false;
            }
        }
        return true;
    }
    // Tangent of the worst observed difference between the visible
    // first-contact direction and the physical shoe axis, across all tiers.
    double Slope() const
    {
        double Worst=0.;
        for (const auto& Layer:Tiers)
            for (int I=0;I<4;++I)
            {
                const auto N=Layer.Shoes[I].Normal;
                if (!FiniteCm(N) || N.Y*Side(I)<=0.) return 1.;
                Worst=std::max(Worst,std::hypot(N.X,N.Z)/std::abs(N.Y));
            }
        return Worst;
    }
};
}
