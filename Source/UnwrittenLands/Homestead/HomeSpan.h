#pragma once
#include "HomePhysics.h"

// Projected from an admitted site. Millimetres on the member axes, +Y toward
// the post at Socket, +X out of the bay. No material or support defaults.
namespace HomeSpan
{
struct Timber
{
    int Length=0, Width=0, Depth=0;
    bool operator==(const Timber&) const = default;
};
struct Seat
{
    int Inner=0, Outer=0, CentreX=0, Width=0, Top=0;
    bool operator==(const Seat&) const = default;
};
struct Opening
{
    Seat Left{},Right{}; // positive distances from the centreline, on opposite ends
    int Minimum=0, MinWidth=0, MaxWidth=0, MaxDepth=0;
    bool operator==(const Opening&) const = default;
};
struct Pose
{
    Timber Size{};
    int X=0,Y=0,Turn=0; // relative to the socket in Homestead's 15 degree steps
    bool operator==(const Pose&) const = default;
};
enum class Block { Clear, Invalid, Post, Section, Turn, Left, Right, Collision, Passage, Stock, Cut, Datum, Stale, Rights, Aim };
struct Contact
{
    double Along=0, Across=0, X=0, Y=0;
};
struct Check
{
    Block Reason=Block::Invalid;
    Contact Left{},Right{};
    constexpr bool Ready() const { return Reason==Block::Clear; }
};

constexpr int Edge=1710, PostHalf=90, BearingHeight=2600;
constexpr int ClearLength=2*(Edge-PostHalf);
constexpr bool Valid(const Seat& S)
{
    return S.Inner>0 && S.Inner<S.Outer && S.Outer<=Edge+PostHalf &&
        S.CentreX>=-PostHalf && S.CentreX<=PostHalf && S.Width>0 && S.Width<=2*PostHalf &&
        S.Top>0 && S.Top<=BearingHeight;
}
constexpr Contact Overlap(const Seat& S,const Pose& P,int Sign)
{
    const double Half=P.Size.Width*.5;
    const double Low=std::max(P.X-Half,S.CentreX-S.Width*.5);
    const double High=std::min(P.X+Half,S.CentreX+S.Width*.5);
    const double Near=std::max(double(S.Inner),Sign*double(P.Y)-P.Size.Length*.5);
    const double Far=std::min(double(S.Outer),Sign*double(P.Y)+P.Size.Length*.5);
    return {std::max(0.,Far-Near),std::max(0.,High-Low),std::clamp(double(P.X),S.CentreX-S.Width*.5,S.CentreX+S.Width*.5),
        Sign*std::clamp((Near+Far)*.5,double(S.Inner),double(S.Outer))};
}
constexpr Check Bearing(const Opening& O,const Pose& P,unsigned Posts,unsigned Socket)
{
    if (!Valid(O.Left) || !Valid(O.Right) || O.Left.Top!=O.Right.Top ||
        O.Minimum<=0 || O.MinWidth<=0 ||
        O.MaxWidth<O.MinWidth || O.MaxWidth>2*PostHalf || O.MaxDepth<=0 || O.MaxDepth>200 ||
        P.Size.Length<=0 || P.Size.Length>2*(Edge+PostHalf) || P.Size.Width<=0 || P.Size.Depth<=0 ||
        P.Turn<0 || P.Turn>=24) return {};
    Check C{Block::Clear,Overlap(O.Left,P,1),Overlap(O.Right,P,-1)};
    if (!HomePhysics::BeamBearing(Posts,Socket)) C.Reason=Block::Post;
    else if (P.Size.Width>O.MaxWidth || P.Size.Depth>O.MaxDepth ||
             P.Size.Depth<=BearingHeight-O.Left.Top) C.Reason=Block::Section;
    else if (P.Turn)
    {
        // Mark the two targets, never report unrotated bearing as observed.
        C.Reason=Block::Turn;
        C.Left.Along=C.Left.Across=C.Right.Along=C.Right.Across=0.;
    }
    else if (C.Left.Along<O.Minimum || C.Left.Across<O.MinWidth) C.Reason=Block::Left;
    else if (C.Right.Along<O.Minimum || C.Right.Across<O.MinWidth) C.Reason=Block::Right;
    else if (std::max(double(P.Y),-double(P.Y))+P.Size.Length*.5>Edge+PostHalf ||
             std::max(double(P.X),-double(P.X))+P.Size.Width*.5>PostHalf) C.Reason=Block::Collision;
    return C;
}

// Socket projection used for both stale-post checks and the ghost. Island cm.
struct Point
{
    double X=0,Y=0,Z=0;
    bool operator==(const Point&) const = default;
};
struct Frame
{
    Point Base{};
    int Turn=0;
    bool operator==(const Frame&) const = default;
    constexpr Point Local(double X,double Y,double Z) const
    {
        if (!Turn) return {Base.X+X*.1,Base.Y+Y*.1,Base.Z+Z*.1};
        const double A=Turn*3.14159265358979323846/12.;
        return {Base.X+(X*std::cos(A)-Y*std::sin(A))*.1,
                Base.Y+(X*std::sin(A)+Y*std::cos(A))*.1,Base.Z+Z*.1};
    }
    constexpr Point Member(const Pose& P,int Top=BearingHeight) const { return Local(Edge+double(P.X),P.Y,Top); }
    constexpr Point Mark(Contact C,int Top=BearingHeight) const { return Local(Edge+C.X,C.Y,Top); }
    // A viewer below a ledge sees its near lip, not the surface through
    // solid timber. Keep the actual overlap and pose independent of camera.
    Point Lip(Point Eye,const Seat& S,int Sign,Contact C) const
    {
        if (!Valid(S) || Eye.Z>=Base.Z+S.Top*.1) return Mark(C,S.Top);
        const double A=Turn*3.14159265358979323846/12.;
        const double U=10.*(Eye.X-Base.X),V=10.*(Eye.Y-Base.Y);
        const double X=U*std::cos(A)+V*std::sin(A)-Edge;
        const double Y=Sign*(V*std::cos(A)-U*std::sin(A));
        C.X=std::clamp(X,S.CentreX-.5*S.Width,S.CentreX+.5*S.Width);
        C.Y=Sign*std::clamp(Y,double(S.Inner),double(S.Outer));
        return Mark(C,S.Top);
    }
};
constexpr bool Within(Point A,Point B,double Limit)
{
    const auto Near=[Limit](double D){return D>-Limit && D<Limit;};
    return Near(A.X-B.X) && Near(A.Y-B.Y) && Near(A.Z-B.Z);
}
constexpr bool Same(Point A,Point B) {return Within(A,B,.01);}
inline bool RoofHolds(unsigned Walls,unsigned Posts,int CurbMm)
{
    return CurbMm>=0 && CurbMm<=200 && HomePhysics::RoofBearing(CurbMm ? 0 : Walls,Posts);
}
// Repair roof in the socket frame, centimetres above the post tops.
// The lower edge laps over the old boards. The plate stays below them,
// while the uprights stand in the opening. Keep the original gable intact
// on homes without a fitted beam. Z is the centre of each section.
inline constexpr double Apron=-120., Head=186., HalfWidth=187., Pitch=.17;
struct Section
{
    double X,Y,Z,Width,Length,Depth,Slope=0.,Rake=0.;
    double Top(double Along) const { return Z+Depth*.5+Rake*Along; }
    double Underside(double AtY) const { return Z+Slope*(AtY-Y)-Depth*.5*std::hypot(1.,Slope); }
    double HalfY() const { return (Length+std::abs(Slope)*Depth)*.5/std::hypot(1.,Slope); }
    double HalfZ() const { return (Depth+(std::abs(Slope)+Rake)*Length)*.5/std::hypot(1.,Slope); }
};
inline std::array<Section,11> Patch(int CurbMm)
{
    const double Pad=CurbMm*.1;
    const auto Sheet=[&](double Y){return Pad+20.+Pitch*(Y-Apron);};
    std::array<Section,11> Parts{};
    int I=0;
    for (double X : {-171.,171.})
    {
        for (double Y : {-171.,171.}) Parts[I++]={X,Y,Pad*.5,18.,18.,Pad};
        Parts[I++]={X,0.,Pad+1.5,16.,360.,3.};
        for (double Y : {-25.,171.})
        {
            const double Bottom=Pad+3.,Top=Sheet(Y)-3.5*std::hypot(1.,Pitch);
            Parts[I++]={X,Y,(Top+Bottom)*.5,14.,14.,Top-Bottom,0.,Pitch};
        }
    }
    const double Mid=(Head+Apron)*.5;
    Parts[I]={0.,Mid,Sheet(Mid),HalfWidth*2.,(Head-Apron)*std::hypot(1.,Pitch),7.,Pitch};
    return Parts;
}
inline bool UnderRoof(double X,double Y,double Z,bool Patched=false)
{
    return Z>=-450. && Z<=0. && std::abs(X)<179. && Y<179. && Y>(Patched ? Apron+7. : -179.);
}
}
