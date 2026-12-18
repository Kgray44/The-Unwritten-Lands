#pragma once
#include "Relevance.h"

namespace Unwritten::Perception
{
// Broad phase for a known XY footprint with a lower elevation and no
// trusted roof. Only eliminates columns that cannot intersect the four
// sides and depth range together. All coordinates in world metres.
class FColumnView
{
    struct FHalfPlane { double X{}, Y{}, D{}, FloorWeight{}; };
    std::array<FHalfPlane,12> Tests{};
    unsigned Used{};
    double OffsetScale{};
    bool Known{};

public:
    explicit FColumnView(const FProjection& View)
    {
        if (!View.Valid) return;
        for (unsigned I=0; I<6; ++I)
        {
            const auto& P=View.Planes[I];
            if (!P.N.Valid() || !std::isfinite(P.Offset)) return;
            OffsetScale+=std::abs(P.Offset);
            // N.z <= 0 imposes a constraint even at the lowest possible
            // elevation. A positive normal alone only sets a lower bound.
            if (P.N.Z<=0.) Tests[Used++]={P.N.X,P.N.Y,P.Offset,P.N.Z};
            if (P.N.Z>=0.) continue;
            for (unsigned J=0; J<6; ++J)
            {
                const auto& Q=View.Planes[J];
                if (Q.N.Z<=0.) continue;
                // Combine each lower/upper pair with nonnegative weights
                // to cancel Z. Do not divide by a grazing plane coefficient.
                const double A=Q.N.Z, B=-P.N.Z;
                Tests[Used++]={A*P.N.X+B*Q.N.X,A*P.N.Y+B*Q.N.Y,A*P.Offset+B*Q.Offset,0.};
            }
        }
        // With U upper, L lower and H horizontal planes, U+H+U*L <= 12.
        Known=std::isfinite(OffsetScale);
    }

    bool Potential(FPoint Base,double HalfX,double HalfY,double Pad) const
    {
        if (!Known || !Base.Valid() || !(HalfX>=0. && HalfY>=0. && Pad>=0.)) return true;
        const double X=HalfX+Pad, Y=HalfY+Pad, Z=Base.Z-Pad;
        const double Scale=1.+std::abs(Base.X)+std::abs(Base.Y)+std::abs(Z)+X+Y;
        if (!std::isfinite(Scale)) return true;
        for (unsigned I=0; I<Used; ++I)
        {
            const auto& H=Tests[I];
            const double Best=H.X*Base.X+H.Y*Base.Y+H.D+H.FloorWeight*Z+
                              std::abs(H.X)*X+std::abs(H.Y)*Y;
            if (std::isfinite(Best) && Best< -(1.e-6+1.e-12*(Scale+OffsetScale))) return false;
        }
        return true;
    }
};
}
