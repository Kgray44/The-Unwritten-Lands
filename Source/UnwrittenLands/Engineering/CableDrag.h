#pragma once
#include "CablePath.h"
#include <limits>
#include <span>

namespace Ingenuity::Forge::Cable
{
struct Pixel {double X=0.,Y=0.;};
// +Y down. Depth <= 0 rejects hidden points. For perspective use clip W,
// for orthographic use W=1. Supply scale in the view plane at this depth.
struct Projected
{
    double X=0.,Y=0.,Depth=0.,W=1.,CmPerPixel=1.;
};
struct Grip
{
    int Span=-1,Link=-1;
    double Fraction=0.;
    Flex::Point At{};
};

// Capture the actual simulated link under the press. The drag axis and
// scale stay frozen through sway and camera jitter. Units are px or cm.
class Drag
{
    using P=Flex::Point;
    struct Sample {P Image;double Depth,W,Scale;};
    Grip Pick{};
    const Path* Bound=nullptr;
    Path Before{},Next{};
    P Origin{},Axis{};
    double Last=0.,Slop=0.;
    bool Screen=false,Moved=false,Ready=false;

    static bool Visible(const Sample& S)
    {
        return Flex::ContactDetail::FiniteCm(S.Image) && Flex::ContactDetail::FiniteCm(S.Depth) &&
            Flex::ContactDetail::FiniteCm(S.W) && Flex::ContactDetail::FiniteCm(S.Scale) &&
            S.Depth>0. && S.W>0. && S.Scale>0.;
    }
    static P Encode(P A) {return A;}
    static P Encode(Pixel A) {return {A.X,A.Y,0.};}
    static bool IsScreen(P) {return false;}
    static bool IsScreen(Pixel) {return true;}

public:
    static constexpr double HoldSeconds=.25;
    using Bodies=std::span<const Flex::Span<Path::Links>>;
    const Grip* Selection() const {return Pick.Span<0 ? nullptr : &Pick;}
    const Path* Preview() const {return Ready ? &Next : nullptr;}
    bool Holding() const {return Selection() && Last>=HoldSeconds;}
    void Cancel() {Pick={};Bound=nullptr;Ready=false;}

private:
    template<class Project>
    bool Press(const Path& Live,Bodies Sim,P At,double Radius,bool Pixels,Project Map)
    {
        if (Selection() || !Live.Valid() || Sim.size()<std::size_t(Live.Count) ||
            Live.Revision==std::numeric_limits<std::uint64_t>::max() ||
            !Flex::ContactDetail::FiniteCm(At) || !Flex::ContactDetail::FiniteCm(Radius) || Radius<=0.) return false;
        Grip G;
        double Best=Radius*Radius,Depth=std::numeric_limits<double>::max();
        for (int I=0;I<Live.Count;++I)
        {
            const auto& N=Sim[I].Nodes;
            if (N.front()!=Live.Pins[I].At || N.back()!=Live.Pins[I+1].At) return false;
            Sample A=Map(N.front());
            for (int J=0;J<Path::Links;++J)
            {
                if (!Flex::ContactDetail::FiniteCm(N[J+1])) return false;
                const Sample B=Map(N[J+1]);
                if (Visible(A) && Visible(B))
                {
                    const P D=B.Image-A.Image;
                    const double Den=D.Dot(D);
                    const double U=Den>1.e-12 ? std::clamp((At-A.Image).Dot(D)/Den,0.,1.) : double(B.Depth<A.Depth);
                    const P Gap=A.Image+D*U-At;
                    const double D2=Gap.Dot(Gap);
                    if (D2<=Best)
                    {
                        // Inverse perspective interpolation on the actual 3D link.
                        const double T=U*A.W/((1.-U)*B.W+U*A.W);
                        const P Hit=N[J]+(N[J+1]-N[J])*T;
                        const Sample H=Map(Hit);
                        if (Visible(H) && (D2<Best || H.Depth<Depth))
                        {
                            Best=D2;Depth=H.Depth;
                            G={I,J,T,Hit};
                        }
                    }
                }
                A=B;
            }
        }
        if (G.Span<0) return false;
        auto A=Map(Live.Pins[G.Span].At),B=Map(Live.Pins[G.Span+1].At);
        // Only the winning grip needs the world distance per pixel. Node
        // and candidate projections still determine visibility and depth.
        const auto H=Map(G.At,true);
        if (!Visible(A) || !Visible(B))
        {
            // A visible link can belong to a span with an off-screen pin.
            A=Map(Sim[G.Span].Nodes[G.Link]);
            B=Map(Sim[G.Span].Nodes[G.Link+1]);
        }
        if (!Visible(A) || !Visible(B) || !Visible(H)) return false;
        const P D=B.Image-A.Image;
        auto Normal=[&](P V){return D.Dot(D)>1.e-12 ? V-D*(V.Dot(D)/D.Dot(D)) : V;};
        P Out=Normal(H.Image-A.Image);
        // A straight run has no preferred side. Pull down to pay out,
        // or right (+Y in world coordinates) on a vertical run.
        if (Out.Size()<1.e-6) Out=Normal(Pixels ? P{0.,1.,0.} : P{0.,0.,-1.});
        if (Out.Size()<1.e-6) Out=Normal(Pixels ? P{1.,0.,0.} : P{0.,1.,0.});
        Axis=Out*(H.Scale/Out.Size());
        Origin=At;Screen=Pixels;Pick=G;Before=Live;Bound=std::addressof(Live);
        Last=0.;Slop=std::min(Radius,Pixels ? 4. : .75);Moved=Ready=false;
        return true;
    }
    bool Insert(const Surface& Hit)
    {
        const int I=Pick.Span;
        Pivot Pin;
        if (Next.Count>=Path::Max || !Seat(Hit,Next.RadiusCm(),Pin)) return false;
        const double Left=(Pin.At-Next.Pins[I].At).Size(),Right=(Pin.At-Next.Pins[I+1].At).Size();
        if (!(Left>0. && Right>0.)) return false;
        const double Slack=std::max(0.,Next.LengthCm[I]-Left-Right);
        const double Share=Slack*Left/(Left+Right);
        for (int K=Next.Count;K>I;--K)
        {
            Next.Pins[K+1]=Next.Pins[K];
            if (K<Next.Count)
            {
                Next.LengthCm[K+1]=Next.LengthCm[K];
                Next.Beds[K+1]=Next.Beds[K];
            }
        }
        Next.Beds[I].reset();
        Next.Beds[I+1].reset();
        Next.Pins[I+1]=Pin;
        Next.LengthCm[I]=Left+Share;
        Next.LengthCm[I+1]=Right+(Slack-Share);
        ++Next.Count;
        return true;
    }
public:
    // Pass D.Laid() directly. A copy or a different draft with coincident
    // ticket and revision cannot accept this capture.
    bool PressWorld(const Path& Live,Bodies Sim,P At,double RadiusCm)
    {
        return Press(Live,Sim,At,RadiusCm,false,[](P V,bool=false){return Sample{V,1.,1.,1.};});
    }
    template<class Project>
    bool PressScreen(const Path& Live,Bodies Sim,Pixel At,double RadiusPx,Project&& Map)
    {
        return Press(Live,Sim,Encode(At),RadiusPx,true,[&](P V,bool Measure=false)
        {
            Projected S;
            if constexpr (requires {Map(V,Measure);}) S=Map(V,Measure);
            else { (void)Measure; S=Map(V); }
            return Sample{{S.X,S.Y,0.},S.Depth,S.W,S.CmPerPixel};
        });
    }

    // Elapsed is seconds since press. A quick swipe never drops a pivot.
    // Original paid length plus signed outward drag is independent of
    // frame rate, never shorter than the chord, never free extra stock.
    template<class Target,class Pointer,class Owner>
    bool Update(const Target& D,double Elapsed,Pointer At,const Surface* Hit,Owner& Host)
    {
        Ready=false;
        if (!Selection()) return false;
        if (std::addressof(D.Laid())!=Bound || D.Laid()!=Before || Screen!=IsScreen(At) || !Flex::ContactDetail::FiniteCm(Elapsed) ||
            Elapsed<Last || !Flex::ContactDetail::FiniteCm(Encode(At))) {Cancel();return false;}
        Last=Elapsed;
        const P Motion=Encode(At)-Origin;
        Moved=Moved || Motion.Size()>Slop;
        Next=Before;
        ++Next.Revision;
        if (Holding())
        {
            const int I=Pick.Span;
            const double Floor=(Next.Pins[I+1].At-Next.Pins[I].At).Size();
            const double Paid=std::max(Floor,Before.LengthCm[I]+Motion.Dot(Axis));
            if (!Moved || std::abs(Paid-Before.LengthCm[I])<1.e-6) return false;
            Next.LengthCm[I]=Paid;
        }
        else if (Moved || !Hit || !Insert(*Hit)) return false;
        if constexpr (requires {Host.Reshape(Next,Pick.Span,Holding());})
            if (!Host.Reshape(Next,Pick.Span,Holding())) return false;
        const double Stock=D.RemainingCm();
        if (!Flex::ContactDetail::FiniteCm(Stock) || Stock<0. ||
            Next.TotalCm()-Before.TotalCm()>Stock+1.e-8 || !Next.Check(Host)) return false;
        Ready=true;
        return true;
    }
    template<class Target,class Pointer,class Owner>
    bool Release(Target& D,double Elapsed,Pointer At,const Surface* Hit,Owner& Host)
    {
        const bool OK=Update(D,Elapsed,At,Hit,Host);
        Cancel();
        return OK && D.Replace(Before,Next,Host);
    }
};
}
