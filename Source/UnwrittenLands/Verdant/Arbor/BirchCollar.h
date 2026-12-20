#pragma once
#include "BirchGeometry.h"

// A65 control, only for the original A63 emit. No site query or material
// change. Use before any optional terrain pigment or batch packing. The
// normal continues to light the surface. It no longer tints embedded roots.
namespace Verdant::Arbor::BirchCollar
{
inline constexpr unsigned Revision=6501;
namespace T=TreeModel;
namespace B=BirchModel;

inline bool Apply(const B::Plan& p,unsigned sourceRevision,T::Mesh& m)
{
    if (sourceRevision!=B::Revision || !B::Valid(p) || p.Id!=m.Id || p.Key!=m.Key || m.Lod>=4 ||
        m.Indices.empty() || m.Indices.size()%3 || m.Vertices.empty()) return false;
    constexpr unsigned shaft[]={21,11,8,5},root[]={9,7,5,0};
    const auto begin=20*shaft[m.Lod],width=root[m.Lod];
    const auto end=begin+35*width;
    if (m.Vertices.size()<=end) return false;
    // L3 has no independent roots. A63's shaft through the grip uses
    // horizontal normals so the counterfactual is already identical.
    if (!width) return true;
    auto pigment=[](const T::Vertex& v)
    {
        return T::Growth::Mix(T::Growth::Bark,B::Detail::Writer::Paper,
                              T::Growth::Ease((v.Z-10.)/143.));
    };
    // Validate the whole root component first. Never partially re-tint
    // an already weathered or foreign payload after detecting a mismatch.
    for (unsigned i=begin;i<end;++i)
    {
        const auto& v=m.Vertices[i];
        const auto c=pigment(v)*(.94+.09*v.NZ);
        if (!(v.Z>=-56.f && v.Z<56.f && v.A==0.f && v.V>=0.f &&
              v.U==float(double((i-begin)%width)/(width-1)) &&
              std::abs(v.NZ)<=1.f && std::abs(v.R-c.X)<1.e-7 &&
              std::abs(v.G-c.Y)<1.e-7 && std::abs(v.B-c.Z)<1.e-7)) return false;
    }
    for (unsigned i=begin;i<end;++i)
    {
        auto& v=m.Vertices[i];
        const auto c=pigment(v)*.94;
        v.R=float(c.X);v.G=float(c.Y);v.B=float(c.Z);
    }
    return true;
}
}
