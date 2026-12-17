#pragma once
#include "Channels.h"

namespace Unwritten::Perception
{
// Offline evidence only. Coordinates are in the same metre frame as FView.
// Bind each deferred result to a single perspective view, scene and tick.
// Geometry must change on edits, world rebasing or loss of depth coverage.
enum class ERidgeCamera : std::uint8_t { Unknown, FirstPerson, ThirdPerson };

struct FRidgeStamp
{
    std::uint64_t Epoch{}, Geometry{}, Frame{}, CutEpoch{};
    std::uint32_t ViewKey{};
    ERidgeCamera Camera{};
    bool operator==(const FRidgeStamp&) const = default;
};

struct FRidgeFace
{
    FRidgeStamp Stamp;
    // A certified opaque, static, depth-writing rectangular face of a
    // solid, seen from outside. Axis selects the eye-facing low/high face.
    // Never substitute an actor AABB, sampled heights, or a masked surface.
    // Holes, one-sided backfaces, missing geometry or uncertain residency
    // must leave both flags clear. No union of partial faces is attempted.
    FBounds Solid;
    unsigned Axis{};
    bool Opaque{}, Complete{};
};

// Construct per view per tick. Bounded by 64 whole-region tests, no retained
// results or allocations. Only annotate optional ordering. No demand changes.
class FRidgeHints
{
    static constexpr double Guard=.0001; // metres, inside every edge
    static constexpr double Limit=65536.;
    unsigned Remaining{}, Tested{}, Corners{};

    static bool Local(FPoint P)
    {
        return P.Valid() && std::abs(P.X)<=Limit && std::abs(P.Y)<=Limit && std::abs(P.Z)<=Limit;
    }

    static bool ValidBox(const FBounds& B)
    {
        return B.Valid() && Local(B.Center) && Local(B.Half) && B.Motion<=Limit;
    }

    static bool Perspective(const FView& V)
    {
        if (V.Cut || !V.Projection.Valid || !Local(V.Eye)) return false;
        bool Near=false;
        for (unsigned I=0;I<6;++I)
        {
            const auto& P=V.Projection.Planes[I];
            if (!P.N.Valid() || !std::isfinite(P.Offset)) return false;
            const double D=P.N.Dot(V.Eye)+P.Offset;
            const double N=P.N.Dot(P.N);
            // Perspective sides meet at the eye. An infinite far plane
            // can be a positive constant in either depth convention.
            if (I>=4 && N==0. && P.Offset>Guard) continue;
            if (!(std::abs(N-1.)<1.e-8)) return false;
            if (I<4 && std::abs(D)>1.e-7) return false;
            if (I>=4 && D < -Guard) Near=true;
        }
        return Near;
    }

    static bool Interior(const FProjection& V,FPoint P)
    {
        for (const auto& Plane:V.Planes)
            if (!(Plane.N.Dot(P)+Plane.Offset>Guard)) return false;
        return true;
    }

public:
    static constexpr unsigned LimitPerView=64;
    explicit FRidgeHints(unsigned Budget=LimitPerView) : Remaining((std::min)(Budget,LimitPerView)) {}
    unsigned Tests() const { return Tested; }
    unsigned Rays() const { return Corners; }

    // Zero always means potentially visible, including budget exhaustion.
    // Discard the returned reason before changing the box, camera or stamp.
    FMask Reason(const FRidgeStamp& Now,const FView& V,const FBounds& Region,const FRidgeFace& Face)
    {
        if (!Remaining) return 0;
        --Remaining;
        ++Tested;
        const auto& B=Face.Solid;
        if (!(Face.Stamp==Now) || !Now.Epoch || !Now.Frame || !Now.ViewKey || !Now.Geometry ||
            !Now.CutEpoch || Now.CutEpoch!=V.CutEpoch ||
            (Now.Camera!=ERidgeCamera::FirstPerson && Now.Camera!=ERidgeCamera::ThirdPerson) ||
            !Face.Complete || !Face.Opaque || Face.Axis>=3 || !ValidBox(B) || B.Motion!=0. ||
            !ValidBox(Region) || !Perspective(V) || !V.Projection.Potential(Region)) return 0;

        const std::array E{V.Eye.X,V.Eye.Y,V.Eye.Z};
        const std::array C{B.Center.X,B.Center.Y,B.Center.Z};
        const std::array H{B.Half.X,B.Half.Y,B.Half.Z};
        const unsigned A=Face.Axis;
        const double Sign=E[A]<C[A] ? 1. : -1.;
        const double Front=Sign*(C[A]-E[A])-H[A];
        if (Front<1. || H[A]<=Guard) return 0;

        // Every segment from the eye to a box point crosses the same
        // plane at positive distance. Its intersection is a convex blend
        // of the corner intersections (weights scaled by axial depth).
        // A strictly interior rectangle witness thus covers the whole box.
        const double X=Region.Half.X+Region.Motion;
        const double Y=Region.Half.Y+Region.Motion;
        const double Z=Region.Half.Z+Region.Motion;
        for (unsigned I=0;I<8;++I)
        {
            ++Corners;
            const FPoint P{Region.Center.X+((I&1) ? X : -X),
                           Region.Center.Y+((I&2) ? Y : -Y),
                           Region.Center.Z+((I&4) ? Z : -Z)};
            if (!Interior(V.Projection,P)) return 0;
            const auto D=P-V.Eye;
            const std::array Ray{D.X,D.Y,D.Z};
            const double Depth=Sign*Ray[A];
            if (!(Depth>Front+2.*H[A]+Guard)) return 0;
            const double T=Front/Depth;
            const std::array Q{E[0]+T*D.X,E[1]+T*D.Y,E[2]+T*D.Z};
            for (unsigned J=0;J<3;++J)
                if (J!=A && !(std::abs(Q[J]-C[J])+Guard<H[J])) return 0;
            if (!Interior(V.Projection,{Q[0],Q[1],Q[2]})) return 0;
        }
        return EReason::OcclusionHint;
    }
};
}
