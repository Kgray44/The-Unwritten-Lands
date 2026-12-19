#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>

namespace Verdant::Biosphere::Woodland
{
// Physical clearance is checked twice. The owner must supply readback of
// the ACTUAL island-space transform after component composition and packing.
// Reject missing rows or mismatched transforms before collective reveal.
// Local model metres -> island metres. The columns include uniform scale.
struct PlantContact
{
    using Vector=std::array<double,3>;
    struct Readback
    {
        std::uint64_t Id;
        unsigned Form;
        Vector Pivot,X,Y,Z;
    };
    // Per-partner error allowance, separate from wind and ecological gap.
    // For any two adjacent objects the contact test reserves both errors.
    static constexpr double MotionErrorM=.012;
    static constexpr double PairM=2.*MotionErrorM;
    static double Norm(Vector a){return std::hypot(a[0],a[1],a[2]);}
    static Vector Delta(Vector a,Vector b)
    {
        return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};
    }
    static bool Finite(double x)
    {
        return ((std::bit_cast<std::uint64_t>(x)>>52)&2047u)!=2047u;
    }
    static bool Valid(Vector v){return Finite(v[0]) && Finite(v[1]) && Finite(v[2]);}
    template<class Stem>
    static bool Fits(const Stem& p,const Readback& observed,double radius,double low,double top)
    {
        if (!Valid(observed.Pivot) || !Valid(observed.X) || !Valid(observed.Y) || !Valid(observed.Z) ||
            !Valid({p.X,p.Y,p.Z}) || !Valid({p.Yaw,p.Scale,radius}) || !Finite(low) || !Finite(top)) return false;
        if (p.Id!=observed.Id || p.Form!=observed.Form || !(radius>0. && low>=0. && top>0. && p.Scale>0.))
            return false;
        const double yaw=p.Yaw*.017453292519943295;
        const double u=p.Scale*std::cos(yaw),v=p.Scale*std::sin(yaw);
        const auto ex=Delta(observed.X,{u,v,0.}),ey=Delta(observed.Y,{-v,u,0.});
        const auto ez=Delta(observed.Z,{0.,0.,p.Scale});
        const auto offset=Delta(observed.Pivot,{p.X,p.Y,p.Z});
        // Cauchy-Schwarz over the complete, wind-swept cylinder, inclusive
        // of the wood below the pivot. Check root translation independently.
        const double limit=Norm(offset)+radius*std::hypot(Norm(ex),Norm(ey))+
                           std::max(low,top)*Norm(ez);
        return Finite(limit) && limit<=MotionErrorM && Norm(offset)<=.00025;
    }
};
}
