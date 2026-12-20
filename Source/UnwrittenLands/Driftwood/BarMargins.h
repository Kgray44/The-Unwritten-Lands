#pragma once
#include "BarFlow.h"

// Sample the existing wet material once at an actual cross-section.
// No fill between stations, no nominal width used as a wetted extent.
// FirstDry distances are supplied from opposite directions at the SAME
// instant and current surface. The owner must confirm the whole cut.
namespace Driftwood::Bar
{
enum class Shape { Unknown,Shared,AllWet,DryBar };
struct Cut
{
    Frame Stamp;
    std::uint64_t Main{},Side{};
    Shape Type=Shape::Unknown;
    double FromMainM{},FromSideM{};
};
struct Cover
{
    double Trunk{},Branch{},Common{};
};
struct Span
{
    Shape Type=Shape::Unknown;
    double WidthM{},FromMainM{},FromSideM{};
    static double fade(double t)
    {
        const double u=std::clamp(t,0.,1.);
        return u*u*(3.-2.*u);
    }
    // x is physical distance along THIS measured cut, from the main
    // vertex toward the side vertex, independent of island handedness.
    // Both disconnected edges feather on the water side only.
    Cover at(double x,bool actuallyWet) const
    {
        if (!actuallyWet || !(x>=0. && x<=WidthM)) return {};
        if (Type==Shape::Shared) return {0.,0.,1.};
        if (Type==Shape::DryBar)
        {
            if (x<FromMainM) return {fade((FromMainM-x)/std::min(.24,FromMainM)),0.,0.};
            if (x>WidthM-FromSideM) return {0.,fade((x-(WidthM-FromSideM))/std::min(.24,FromSideM)),0.};
            return {};
        }
        if (Type!=Shape::AllWet) return {};
        // Sample the owner's common phase once where the two axes
        // coincide. Interpolate evaluated colours, never wrapped UVs.
        const double distinct=fade(WidthM/1.25),side=fade(x/WidthM);
        return {distinct*(1.-side),distinct*side,1.-distinct};
    }
};

inline Span measure(const Row& r,const Cut& cut)
{
    if (cut.Stamp!=r.Stamp || cut.Main!=r.Main.Vertex || cut.Side!=r.Side.Vertex ||
        !r.Main.wet() || !r.Side.wet()) return {};
    const double d=distance(r.Main,r.Side);
    if (cut.Type==Shape::DryBar && !r.shared() &&
        cut.FromMainM>0. && cut.FromSideM>0. && cut.FromMainM+cut.FromSideM<d)
        return {cut.Type,d,cut.FromMainM,cut.FromSideM};
    if (cut.FromMainM!=0. || cut.FromSideM!=0.) return {};
    if (cut.Type==Shape::Shared && r.Main.same(r.Side)) return {cut.Type,0.,0.,0.};
    if (cut.Type==Shape::AllWet && !r.shared() && d>0. && std::isfinite(d)) return {cut.Type,d,0.,0.};
    return {};
}

// Optical scalar only. The incoming common material is the source for
// reversed or slack net flux. A departing arm may not inject old foam.
// Process each common receiving vertex only once, regardless of how many
// arms touch it. Never use this mix to transport mass or drive a boat.
inline double receiver(const Row& r,double mainLight,double sideLight,double commonLight)
{
    // Match visit's balance tolerance. A rounded residual from
    // opposing fluxes must not switch a slack seam to full brightness.
    if (!(r.Combined>1.e-8*std::max(1.,std::abs(r.Combined)))) return commonLight;
    const double a=std::max(0.,r.Trunk),b=std::max(0.,r.Branch);
    if (!(a+b>0.)) return commonLight;
    return std::lerp(mainLight,sideLight,b/(a+b));
}

// Require every wet path link and every paired margin witness before
// emitting attributes. A missing cut leaves the primary river untouched.
template<class Ground,class Draw>
bool margins(const Ground& g,const Frame& now,std::span<const Row> rows,std::span<const Cut> cuts,Draw draw)
{
    if (cuts.size()!=rows.size() || !visit(g,now,rows,[](const Link&){})) return false;
    std::array<Span,128> spans{};
    for (std::size_t i=0;i<rows.size();++i)
    {
        spans[i]=measure(rows[i],cuts[i]);
        if (spans[i].Type==Shape::Unknown) return false;
    }
    for (std::size_t i=0;i<rows.size();++i) draw(rows[i],spans[i]);
    return true;
}
}
