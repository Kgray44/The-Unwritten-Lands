#pragma once

#include "Relevance.h"
#include "../Observatory/ViewJournal.h"
#include <optional>

namespace Unwritten::Perception
{
// Advisory sizing only. A projected bound cannot establish pixel coverage,
// submission, indirect relevance, or permission to retire a representation.
struct FPixelBox
{
    std::int32_t Left{}, Top{}, Right{}, Bottom{}; // half-open texture coordinates
    std::uint64_t Area() const
    {
        return std::uint64_t(std::int64_t(Right)-Left)*std::uint64_t(std::int64_t(Bottom)-Top);
    }
};

struct FScreenEstimate
{
    FPixelBox Raster{}, Output{};
};

// Capture the GT view identity and projection together. Resolve the estimate
// against the O00 RT layout only after its immutable journal slot is ready.
// No retained engine pointers or synchronous renderer readback.
struct FScreenBounds
{
    using ERole=Observatory::EViewRole;
    std::uint64_t Frame{};
    std::uint32_t Key{};
    ERole Role{};
    double Left{}, Top{}, Right{}, Bottom{}; // unit viewport, top left origin

    // Both pads must be explicit, measured or conservatively bounded in
    // their own pixel domains (e.g. jitter, crop, reconstruction footprint).
    std::optional<FScreenEstimate> Resolve(const Observatory::FViewSample& Ref,
        ERole Owner, double RasterPad, double OutputPad) const
    {
        const auto& L=Ref.Layout;
        constexpr int MaxSide=65536;
        const auto Fits=[](int Origin,int Extent,int Limit)
        {
            return Origin>=0 && Extent>0 && Limit>0 && Limit<=65536 && Origin<=Limit-Extent;
        };
        if (!Frame || !Key || Ref.Frame!=Frame || Ref.ViewKey!=Key || Owner!=Role || Ref.Cut ||
            (Role!=ERole::Host && Role!=ERole::Peer) ||
            L.PrimaryMethod>1 || L.SecondaryMethod>1 || L.AA>5 ||
            !Fits(L.OutputLeft,L.OutputX,L.ViewX) || !Fits(L.OutputTop,L.OutputY,L.ViewY) ||
            !Fits(L.RasterLeft,L.RasterX,MaxSide) || !Fits(L.RasterTop,L.RasterY,MaxSide) ||
            !(L.SecondaryFraction>0.) || !std::isfinite(L.SecondaryFraction) ||
            !(Ref.FovDegrees>0. && Ref.FovDegrees<180.) ||
            !(RasterPad>=0. && RasterPad<=MaxSide && OutputPad>=0. && OutputPad<=MaxSide) ||
            !(Left>=0. && Right>Left && Right<=1. && Top>=0. && Bottom>Top && Bottom<=1.)) return {};
        const auto Pixels=[&](int X,int Y,int Width,int Height,double Pad)
        {
            return FPixelBox{X+(std::max)(0,int(std::floor(Left*Width-Pad))),
                             Y+(std::max)(0,int(std::floor(Top*Height-Pad))),
                             X+(std::min)(Width,int(std::ceil(Right*Width+Pad))),
                             Y+(std::min)(Height,int(std::ceil(Bottom*Height+Pad)))};
        };
        return FScreenEstimate{Pixels(L.RasterLeft,L.RasterTop,L.RasterX,L.RasterY,RasterPad),
                               Pixels(L.OutputLeft,L.OutputTop,L.OutputX,L.OutputY,OutputPad)};
    }
};

// One immutable camera per main mono game view, reused across selected
// regions. The producer must reject nonstandard projections and passes.
class FScreenCamera
{
    using ERole=FScreenBounds::ERole;
    const FProjection::FMatrix M;
    const FProjection Frustum;
    const std::uint64_t Tick;
    const std::uint32_t ViewKey;
    const ERole Source;

public:
    FScreenCamera(const FProjection::FMatrix& Matrix, std::uint64_t Frame,
                  std::uint32_t Key, ERole Role)
        : M(Matrix), Frustum(FProjection::From(Matrix)), Tick(Frame), ViewKey(Key), Source(Role) {}

    std::optional<FScreenBounds> Project(const FBounds& B) const
    {
        if (!Tick || !ViewKey || !B.Valid() || !Frustum.Valid ||
            (Source!=ERole::Host && Source!=ERole::Peer)) return {};
        // Enlarge the local box in all three axes. Each linear fractional
        // coordinate reaches its extrema at a vertex when W stays positive.
        // Crossing either depth plane makes this estimate unavailable.
        FScreenBounds R{Tick,ViewKey,Source,1.,1.,0.,0.};
        double Base[4], Dx[4], Dy[4], Dz[4], Scale=1.;
        for (unsigned K=0;K<4;++K)
        {
            Base[K]=M[0][K]*B.Center.X+M[1][K]*B.Center.Y+M[2][K]*B.Center.Z+M[3][K];
            Dx[K]=M[0][K]*(B.Half.X+B.Motion);
            Dy[K]=M[1][K]*(B.Half.Y+B.Motion);
            Dz[K]=M[2][K]*(B.Half.Z+B.Motion);
            Scale+=std::abs(M[0][K]*B.Center.X)+std::abs(M[1][K]*B.Center.Y)+
                   std::abs(M[2][K]*B.Center.Z)+std::abs(M[3][K])+
                   std::abs(Dx[K])+std::abs(Dy[K])+std::abs(Dz[K]);
        }
        if (!std::isfinite(Scale)) return {};
        const double Error=1.e-12*Scale;
        for (unsigned I=0;I<8;++I)
        {
            double P[4];
            for (unsigned K=0;K<4;++K)
                P[K]=Base[K]+((I&1) ? Dx[K] : -Dx[K])+((I&2) ? Dy[K] : -Dy[K])+
                     ((I&4) ? Dz[K] : -Dz[K]);
            const double W=P[3];
            if (!(W>2.*Error && P[2]>Error && W-P[2]>2.*Error)) return {};
            const double U=.5+.5*P[0]/W, V=.5-.5*P[1]/W;
            const double Guard=Error*(1.+(std::max)(std::abs(P[0]),std::abs(P[1]))/W)/W;
            if (!std::isfinite(U) || !std::isfinite(V) || !(Guard<.25)) return {};
            R.Left=(std::min)(R.Left,U-Guard);
            R.Top=(std::min)(R.Top,V-Guard);
            R.Right=(std::max)(R.Right,U+Guard);
            R.Bottom=(std::max)(R.Bottom,V+Guard);
        }
        // Offscreen bounds stay with the existing conservative test.
        // Never map an unavailable estimate to zero.
        if (R.Right<=0. || R.Bottom<=0. || R.Left>=1. || R.Top>=1.) return {};
        R.Left=(std::max)(0.,R.Left);
        R.Top=(std::max)(0.,R.Top);
        R.Right=(std::min)(1.,R.Right);
        R.Bottom=(std::min)(1.,R.Bottom);
        return R;
    }
};
}
