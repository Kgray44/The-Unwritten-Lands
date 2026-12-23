#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace FieldKit
{
// Preserve the last measured focus through a short obstruction. A miss
// cannot extend the deadline. A late frame cannot revive an expired hold.
struct SubjectWindow
{
    double LastClear=0.,FirstMiss=0.;
    bool Waiting=false;
    std::uint64_t Presentation=0;
    void Seen(double Now,std::uint64_t Serial)
    {
        LastClear=Now;
        Waiting=false;
        Presentation=Serial;
    }
    bool SamePresentation(std::uint64_t Serial) const
    {
        return Serial && Serial==Presentation;
    }
    bool CanResume(double Now) const
    {
        return !Waiting || (Now>=FirstMiss && Now<FirstMiss+.18);
    }
    bool Obscured(double Now)
    {
        if (!Waiting)
        {
            // Give a real miss a full recovery interval, even when the
            // preceding successful sample was nearly a tick earlier.
            if (!(Now>=LastClear && Now<LastClear+.18)) return false;
            FirstMiss=Now;
            Waiting=true;
        }
        return CanResume(Now);
    }
    double Retry(double Now) const { return std::min(Now+.03,FirstMiss+.18); }
};

// Camera-space centimetres. U and V are signed offsets as a fraction of the
// complete picture width, independent of the UI scale and display resolution.
struct SubjectRay
{
    double Depth=0., U=0., V=0.;
    // A centre hit can veto acquisition. Once following, a twig crossing
    // the centre may miss the animal entirely. Test its own ray separately.
    bool Eligible(bool Following,double Centre) const
    {
        return Depth>0. && (Following || Depth<Centre);
    }
    static SubjectRay Project(double Forward,double Right,double Up,double Radius,
                              double Focal,double Aspect,bool Following,double SpanX=1.,double SpanY=1.)
    {
        if (!(Forward>=30. && Forward<=25000. && Radius>0. && Radius<=1000. &&
              Focal>=24. && Focal<=200. && Aspect>0. && Aspect<16. &&
              SpanX>0. && SpanX<=1. && SpanY>0. && SpanY<=1.) ||
            !std::isfinite(Right) || !std::isfinite(Up)) return {};
        const double Width=Forward*36./Focal;
        const double U=Right/Width,V=-Up/Width;
        // Acquire when the body touches the small centre bracket. A bird
        // can travel farther than its radius between consecutive frames.
        // Never use more than three radii to pick a distant subject.
        const double Body=Radius/Width;
        const double Acquire=std::min(.045*SpanX,std::min(Body+.009*SpanX,3.*Body));
        // Only an existing track can follow a pan onto a thirds line or
        // intersection. Leave room for a moving subject just past the line.
        // V uses image width, so compare vertical displacement in heights.
        if (Following)
        {
            if (std::abs(U)>.21*SpanX || std::abs(V)*Aspect>.21*SpanY) return {};
        }
        else if (U*U+V*V>Acquire*Acquire || std::abs(V)*Aspect>.42*SpanY) return {};
        return {Forward,U,V};
    }
};
}
