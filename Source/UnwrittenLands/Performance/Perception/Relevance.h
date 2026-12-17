#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace Unwritten::Perception
{
// Portable metres. Both bounds and view origin must use the same reference
// frame. Convert Unreal centimetres at the boundary, never inside the tree.
struct FPoint
{
    double X{}, Y{}, Z{};
    bool Valid() const { return std::isfinite(X) && std::isfinite(Y) && std::isfinite(Z); }
    FPoint operator-(FPoint B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    double Length() const { return std::hypot(X,Y,Z); }
    double Dot(FPoint B) const { return X*B.X+Y*B.Y+Z*B.Z; }
};

struct FBounds
{
    FPoint Center{}, Half{};
    double Motion{}; // maximum additional movement in any direction
    bool Valid() const
    {
        return Center.Valid() && Half.Valid() && Half.X>=0 && Half.Y>=0 && Half.Z>=0 &&
               std::isfinite(Motion) && Motion>=0;
    }
    bool Touches(FPoint P, double Radius) const
    {
        if (!Valid() || !P.Valid() || !std::isfinite(Radius) || Radius<0) return true;
        const auto D=P-Center;
        return std::hypot((std::max)(0.,std::abs(D.X)-Half.X),
                          (std::max)(0.,std::abs(D.Y)-Half.Y),
                          (std::max)(0.,std::abs(D.Z)-Half.Z))<=Radius+Motion;
    }
};

struct FProjection
{
    // UE row-vector view-projection. Clip X,Y in [-W,W], Z in [0,W].
    // Works with asymmetric windows and reverse-Z infinite projections.
    using FMatrix = std::array<std::array<double,4>,4>;
    struct FPlane { FPoint N; double Offset; };
    std::array<FPlane,6> Planes{};
    bool Valid{};

    static FProjection From(const FMatrix& M)
    {
        FProjection Result;
        for (int I=0; I<6; ++I)
        {
            const int Axis=I/2;
            const double Sign=I%2 ? -1. : 1.;
            const auto Coefficient=[&](int Row)
            {
                return (I==4 ? 0. : M[Row][3])+Sign*M[Row][Axis];
            };
            auto& P=Result.Planes[I];
            P={{Coefficient(0),Coefficient(1),Coefficient(2)},Coefficient(3)};
            if (!P.N.Valid() || !std::isfinite(P.Offset)) return {};
            const double Len=P.N.Length();
            if (!std::isfinite(Len)) return {};
            if (Len==0.)
            {
                if (I<4 || P.Offset<=0.) return {};
                continue;
            }
            if (Len<1.e-14) return {};
            P={{P.N.X/Len,P.N.Y/Len,P.N.Z/Len},P.Offset/Len};
            if (!std::isfinite(P.Offset)) return {};
        }
        Result.Valid=true;
        return Result;
    }

    bool Potential(const FBounds& B, double Pad=0.) const
    {
        if (!Valid || !B.Valid() || !(Pad>=0.) || !std::isfinite(Pad)) return true;
        for (const auto& P:Planes)
        {
            const auto N=P.N;
            const double Radius=std::abs(N.X)*B.Half.X+std::abs(N.Y)*B.Half.Y+
                                std::abs(N.Z)*B.Half.Z+B.Motion+Pad;
            const double D=N.Dot(B.Center)+P.Offset;
            const double Slack=1.e-6+1.e-12*(std::abs(P.Offset)+std::abs(B.Center.X)+
                                               std::abs(B.Center.Y)+std::abs(B.Center.Z));
            if (std::isfinite(D) && D+Radius < -Slack) return false;
        }
        return true;
    }
};

struct FOrientation
{
    double X{}, Y{}, Z{}, W{1.};
    double Norm() const { return std::sqrt(X*X+Y*Y+Z*Z+W*W); }
};

struct FForecast
{
    bool Usable{};
    double Radians{}, Metres{}, DeadlineSeconds{};

    // ReadySeconds is a measured end-to-end percentile for the payload
    // class (request through activation). Discard invalid or stale history.
    static FForecast Predict(FOrientation A, FOrientation B, double Dt, double ReadySeconds,
                             double Speed, double Acceleration, double SafetyRad, double SafetyM, bool Cut)
    {
        if (Cut || !(Dt>=.0001 && Dt<=.25 && ReadySeconds>0. && ReadySeconds<=5.) ||
            !(Speed>=0. && Acceleration>=0. && SafetyRad>=0. && SafetyM>=0.)) return {};
        const double Norm=A.Norm()*B.Norm();
        if (!std::isfinite(Norm) || Norm<1.e-12) return {};
        const double Dot=std::abs(A.X*B.X+A.Y*B.Y+A.Z*B.Z+A.W*B.W)/Norm;
        const double Angle=2.*std::acos((std::min)(1.,Dot));
        if (!std::isfinite(Dot) || Angle>1.57) return {};
        const double Sweep=Angle/Dt*ReadySeconds+SafetyRad;
        const double Travel=(Speed+.5*Acceleration*ReadySeconds)*ReadySeconds+SafetyM;
        // Do not expand a fast pan into an unbounded world request.
        // Coarse and warm coverage remain independently required.
        if (!(Sweep<=1.57 && Travel<=256.)) return {};
        return {true,Sweep,Travel,ReadySeconds};
    }

    bool Potential(const FProjection& View, FPoint Eye, const FBounds& Box) const
    {
        if (!Usable || !View.Valid || !Eye.Valid() || !Box.Valid()) return false;
        const double Arm=(Box.Center-Eye).Length()+Box.Half.Length()+Box.Motion;
        return View.Potential(Box,Metres+2.*Arm*std::sin(.5*Radians));
    }
};

struct FTraversal
{
    std::uint64_t Tested{}, RejectedGroups{}, Leaves{};
    bool Complete{};
};

// Implicit quadtree, no per-region allocation. Rejection discards only
// candidates of the queried channel. The caller supplies a conservative
// elevation range and displacement shared by all descendants. On exhaustion
// keep previous coverage. A partial traversal proves no absence.
template<class Intersects, class Visit>
FTraversal Traverse(std::int64_t X, std::int64_t Y, unsigned Depth, double TileMetres,
                    double LowZ, double HighZ, double Motion, unsigned Budget,
                    Intersects Test, Visit Emit)
{
    FTraversal R;
    constexpr std::int64_t Limit=std::int64_t{1}<<40;
    if (!Budget || Depth>24 || X < -Limit || Y < -Limit || X>Limit || Y>Limit ||
        !(TileMetres>0. && TileMetres<=1.e6 && HighZ>=LowZ && Motion>=0.) ||
        !std::isfinite(LowZ) || !std::isfinite(HighZ) || !std::isfinite(Motion)) return R;
    const auto Walk=[&](auto&& Self, std::int64_t I, std::int64_t J, std::int64_t Side)->bool
    {
        if (R.Tested>=Budget) return false;
        ++R.Tested;
        const double Half=.5*double(Side)*TileMetres;
        const FBounds B{{double(I)*TileMetres+Half,double(J)*TileMetres+Half,.5*(HighZ+LowZ)},
                        {Half,Half,.5*(HighZ-LowZ)},Motion};
        if (!B.Valid()) return false;
        if (!Test(B)) { ++R.RejectedGroups; return true; }
        if (Side==1) { ++R.Leaves; Emit(I,J,B); return true; }
        const auto H=Side/2;
        return Self(Self,I,J,H) && Self(Self,I+H,J,H) &&
               Self(Self,I,J+H,H) && Self(Self,I+H,J+H,H);
    };
    R.Complete=Walk(Walk,X,Y,std::int64_t{1}<<Depth);
    return R;
}
}
