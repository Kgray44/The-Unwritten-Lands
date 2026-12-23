#pragma once
#include <cmath>
#include <cstdint>
#include <concepts>
#include <algorithm>

namespace FieldKit
{
// A landscape may supply the axial depth of a visible flower head.
// Do not query placement lists or move the physics hit behind an occluder.
// Earlier landscapes have no accessor and require no subsystem lookup.
template<class Stand,class Vector>
constexpr bool HasBloomDepth=requires(const Stand& Site,const Vector& Eye,const Vector& Ray,
                                      double Limit,double& Depth)
{
    { Site.BloomDepth(Eye,Ray,Limit,Depth) } -> std::same_as<bool>;
};

template<class Stand,class Vector>
double FocusBloom(const Stand* Site,const Vector& Eye,const Vector& Ray,double Surface)
{
    if constexpr (HasBloomDepth<Stand,Vector>)
    {
        if (Site && Surface>30. && std::isfinite(Surface))
        {
            double Depth=0.;
            if (Site->BloomDepth(Eye,Ray,std::min(Surface,501.),Depth) &&
                Depth>=30. && Depth<=500. && Depth<Surface) return Depth;
        }
    }
    return Surface;
}

// The field lens samples the last presented position before wildlife
// updates. For shallow depth of field only, follow a consistent change
// in visible axial depth by at most one frame. Never steer the view.
struct FocusMotion
{
    double Last=0.,Interval=0.,Velocity=0.;
    std::uint64_t Frame=0;
    bool Active=false;
    double Measure(double Depth,double Radius,double NearLimit,double Dt,
                   std::uint64_t Now,bool Continuous)
    {
        // A 2 m/s depth change moves 12 cm between ordinary 60 ms
        // checks. Keep that cheaper cadence when it fits the near limit.
        const bool Close=Depth>=30. && Depth<=25000. && Radius>0. && Radius<=1000. &&
            NearLimit>0. && NearLimit<=Depth && Depth-NearLimit<12. &&
            Dt>=.001 && Dt<=.05;
        const bool Adjacent=Close && Active && Continuous && Now>Frame && Now-Frame==1 &&
            Dt>=Interval*.5 && Dt<=Interval*2.;
        const double Rate=Adjacent ? (Depth-Last)/Interval : 0.;
        // Two consecutive same-direction slopes. Ignore jumps and
        // stale/duplicate samples. The output is always the lens setting,
        // never a substitute for a measured subject position.
        const bool Consistent=Rate*Velocity>0. && std::abs(Rate)<=600. &&
            std::abs(Rate-Velocity)<=.35*std::abs(Rate);
        Frame=Now;
        Last=Depth;
        Interval=Dt;
        Velocity=std::abs(Rate)<=600. ? Rate : 0.;
        Active=Close;
        // Leave the ring alone when the expected shift is less than
        // half the estimated near-side depth of field.
        if (!Consistent || std::abs(Rate*Dt)<.5*(Depth-NearLimit)) return Depth;
        const double Limit=std::min(Radius,.04*Depth);
        return std::clamp(Depth+std::clamp(Rate*Dt,-Limit,Limit),30.,25000.);
    }
};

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
    // Both offsets are expressed in image widths. Preserve the exact
    // integer-centred legacy crop for ordinary shots and odd dimensions.
    static int DetailStart(int Extent,int Tile,int Width,double Offset)
    {
        if (Extent<=Tile || Tile<=0 || Width<=0) return 0;
        const int Centre=(Extent-Tile)/2;
        if (!std::isfinite(Offset) || std::abs(Offset)*Width>.5*Extent) return Centre;
        return std::clamp(Centre+int(std::round(Offset*Width)),0,Extent-Tile);
    }
    // A centre hit can veto acquisition. Once following, a twig crossing
    // the centre may miss the animal entirely. Test its own ray separately.
    bool Eligible(bool Following,double Centre) const
    {
        return Depth>0. && (Following || Depth<Centre);
    }
    // Wildlife publishes a fresh array each frame. Keep only a slot hint,
    // never a pointer. A slot can change owners as groups enter or leave.
    template<class Animal,class WorldId,class Identity>
    static const Animal* Presented(const Animal* Items,int Count,int Slot,const WorldId& World,Identity Id)
    {
        const auto Matches=[&](int I){return Items[I].World==World && Items[I].Id==Id;};
        if (Slot>=0 && Slot<Count && Matches(Slot)) return Items+Slot;
        for (int I=0;I<Count;++I)
            if (Matches(I)) return Items+I;
        return nullptr;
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
