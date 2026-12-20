#pragma once
#include "BarMargins.h"
#include <optional>

namespace Driftwood::Bar
{
// Visual direction of a short, forward surface streak. Never a flow query,
// a correction to bulk transport, or the velocity for a hull or a paddle.
// Only a confirmed unbroken inner bank can constrain the vector. In
// particular, a wet lip above an empty column is NOT a side wall.
enum class Boundary { Unknown,InnerDryBank,OpenLip,Joined,OpenWater };
struct Evidence
{
    Frame Stamp;
    std::uint64_t MainA{},SideA{},MainB{},SideB{};
    Boundary Kind=Boundary::Unknown;
    int Reach=-1; // Permits never transfer between facing banks.
};
struct Direction { double U{},V{}; };
struct Bank
{
    static constexpr double WindowS=.4;
    Frame Stamp;
    int Reach=-1;
    double X{},Y{},Tx{},Ty{},Nx{},Ny{},LengthM{};

    // The current near-bank sample belongs to the same accepted mesh,
    // island coordinates and flow revision. Constrain only a projection
    // whose full tangent displacement is on this verified segment.
    // Missing support returns no override. Keep the existing wet mask.
    std::optional<Direction> detail(const Frame& now,int reach,const Tap& p) const
    {
        if (now!=Stamp || Reach!=reach || (reach!=0 && reach!=3) || !p.wet()) return {};
        const double x=p.X-X,y=p.Y-Y;
        const double along=x*Tx+y*Ty,next=along+WindowS*(p.U*Tx+p.V*Ty);
        const double d=-(x*Nx+y*Ny);
        if (!(d>=0. && std::isfinite(d) && along>=0. && along<=LengthM &&
              next>=0. && next<=LengthM)) return {};
        const double into=p.U*Nx+p.V*Ny;
        if (into<=0.) return Direction{p.U,p.V};
        // smoothstep(x)/x = 3x - 2x*x peaks at 9/8 on [0,1].
        // The speed-scaled width therefore keeps a constant sample
        // inside this straight wet half-plane for up to WindowS.
        // Do not borrow the 24 cm opacity feather for direction. A
        // slow current should keep its bearing up to the immediate rim.
        const double width=1.125*WindowS*into;
        if (d>=width) return Direction{p.U,p.V};
        const double loss=into*(1.-Span::fade(d/width));
        return Direction{p.U-Nx*loss,p.V-Ny*loss};
    }
};

// From two successive approved margin cuts after margins() has checked
// the whole snapshot. Two dry observations alone cannot prove the dry
// bank continues between them. Require the owner's segment evidence.
inline std::optional<Bank> inner(const Frame& now,int reach,const Row& a,const Row& b,
                                const Cut& sa,const Cut& sb,const Evidence& permit)
{
    if ((reach!=0 && reach!=3) || now!=a.Stamp || now!=b.Stamp || now!=permit.Stamp ||
        permit.Kind!=Boundary::InnerDryBank || permit.Reach!=reach ||
        permit.MainA!=a.Main.Vertex ||
        permit.SideA!=a.Side.Vertex || permit.MainB!=b.Main.Vertex || permit.SideB!=b.Side.Vertex ||
        b.Main.Prior!=a.Main.Vertex || b.Side.Prior!=a.Side.Vertex ||
        std::int64_t(b.MainIndex)-a.MainIndex!=1 || std::int64_t(b.SideIndex)-a.SideIndex!=1) return {};
    const auto left=measure(a,sa),right=measure(b,sb);
    if (left.Type!=Shape::DryBar || right.Type!=Shape::DryBar) return {};
    const auto bankPoint=[&](const Row& r,const Span& s)
    {
        const double k=reach==0?s.FromMainM/s.WidthM:1.-s.FromSideM/s.WidthM;
        return Direction{std::lerp(r.Main.X,r.Side.X,k),std::lerp(r.Main.Y,r.Side.Y,k)};
    };
    const auto p=bankPoint(a,left),q=bankPoint(b,right);
    const double length=std::hypot(q.U-p.U,q.V-p.V);
    if (!(length>0. && std::isfinite(length))) return {};
    const double tx=(q.U-p.U)/length,ty=(q.V-p.V)/length;
    const auto& from=reach==0?a.Main:a.Side;
    const auto& to=reach==0?b.Main:b.Side;
    const double sign=(p.U-from.X)*(-ty)+(p.V-from.Y)*tx>0. ? 1.:-1.;
    const double nx=-ty*sign,ny=tx*sign;
    if (!((p.U-from.X)*nx+(p.V-from.Y)*ny>0. && (q.U-to.X)*nx+(q.V-to.Y)*ny>0.)) return {};
    return Bank{now,reach,p.U,p.V,tx,ty,nx,ny,length};
}
}
