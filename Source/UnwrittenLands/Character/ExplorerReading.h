#pragma once

#include "ExplorerSeat.h"

// Visual timing only. The journal keeps the page, Touchstone keeps both
// hands, and the seat owner supplies the epoch. Never infer a companion.
namespace ExplorerReading
{
constexpr double Pi=3.14159265358979323846;
constexpr double ReachTime=.86, TurnTime=1.60, ReleaseTime=.56;
constexpr double Width=12., Height=18.;
struct Cue
{
    double Begin=0., Turn=-1., Cancel=-1.; // seconds since the existing seat start
    double Padding=0.;                       // extra sleeve ease, cm
    bool FreeLeft=false, FreeRight=false, Reduced=false, Attend=true;
};

enum class Result { Absent, Occupied, Invalid, Reaching, Reading, Turning, Releasing };
struct Frame
{
    Result State=Result::Absent;
    double Reach=0., Spread=0., Page=0., Lift=0., Eyes=0., Look=0., EaseCm=0.;
    bool Visible() const { return Reach>.001; }
};

inline Frame Evaluate(const Cue& C,double Age,double Remaining)
{
    using ExplorerSeat::Ease;
    if (!std::isfinite(C.Begin+C.Turn+C.Cancel+C.Padding+Age+Remaining) ||
        C.Begin<0. || (C.Turn!=-1. && C.Turn<C.Begin+ReachTime) ||
        (C.Cancel!=-1. && C.Cancel<C.Begin) || C.Padding<0. || C.Padding>4.)
        return {Result::Invalid};
    if (!C.FreeLeft || !C.FreeRight) return {Result::Occupied};
    if (Age<C.Begin || Remaining<=0.) return {};
    // Freeze a cancelled reach at its actual sample, then unwind. A late
    // observer needs neither the previous frame nor any private page data.
    const double Close=Age+Remaining-ExplorerSeat::Up-ReachTime;
    const bool Cancelled=C.Cancel>=0. && C.Cancel<=Close;
    const double Stop=Cancelled ? C.Cancel : Close;
    const double Span=Cancelled ? ReleaseTime : ReachTime;
    if (Stop<=C.Begin || Age>=Stop+Span) return {};
    const double At=std::min(Age,Stop), T=(At-C.Begin)/ReachTime;
    const double Release=1.-Ease((Age-Stop)/Span);
    Frame F;
    F.State=Age>=Stop ? Result::Releasing : T<1. ? Result::Reaching : Result::Reading;
    F.Reach=Ease(T)*Release;
    F.Spread=Ease((T-.43)/.57)*Release;
    F.EaseCm=C.Padding;
    if (C.Turn>=0. && At>=C.Turn)
    {
        const double U=std::clamp((At-C.Turn)/TurnTime,0.,1.);
        F.Lift=Ease(U/.23)*Ease((1.-U)/.29)*Release;
        F.Page=Ease((U-.20)/.54);
        if (Age<Stop && U<1.) F.State=Result::Turning;
    }
    F.Eyes=C.Attend ? Ease(T/.43)*Release : 0.;
    F.Look=C.Attend ? Ease((T-.18)/.72)*Release*(C.Reduced ? .38 : 1.) : 0.;
    return F;
}

// Called only after matching the live ticket and start. Touchstone sends
// a cleared cue (including Begin) when a hand or the live seat is lost.
// Hide immediately. Reject delayed pre-turn samples for the same reach.
enum class Update { Hide, Ignore, Show };
inline Update Refresh(const Cue* Active,Cue& Incoming)
{
    if (!Incoming.FreeLeft || !Incoming.FreeRight) return Update::Hide;
    if (Active && Incoming.Begin<Active->Begin) return Update::Ignore;
    if (Active && Incoming.Begin==Active->Begin)
    {
        if (Active->Cancel>=0. || !Active->FreeLeft || !Active->FreeRight) return Update::Ignore;
        if (Active->Turn>=0. && Incoming.Turn!=Active->Turn)
        {
            if (Incoming.Cancel<0.) return Update::Ignore;
            Incoming.Turn=Active->Turn;
        }
    }
    return Evaluate(Incoming,0.,ExplorerSeat::Duration).State==Result::Invalid ?
        Update::Hide : Update::Show;
}

// Centimetres relative to the supported pelvis, in the seat tangent frame.
// Cover, moving leaf and both palm targets use the same hinge.
struct Point
{
    double X=0.,Y=0.,Z=0.;
    Point operator+(Point B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Point operator-(Point B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    Point operator*(double A) const { return {X*A,Y*A,Z*A}; }
    Point Cross(Point B) const { return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X}; }
    Point Unit() const { return *this*(1./std::max(Length(),1.e-8)); }
    double Length() const { return std::sqrt(X*X+Y*Y+Z*Z); }
};
struct Book
{
    Point Spine, Palm[2];
    double Pitch=0., Cover=0., Leaf=0.;
    // Anatomical frame from wrist toward the middle knuckle, index to
    // pinky and inward. Keep the same palm calibration as the paddle.
    struct Grip { Point Along,Across,Inward,Wrist; };
    Grip Hand(int I,double Knuckle,double Lift) const
    {
        const double S=I ? 1. : -1., Pinch=I ? Lift : 0.;
        const Point Along=Point{.84,-S*(.47+.42*Pinch),.26-.64*Pinch}.Unit();
        const Point Normal=Point{0.,S*(Pinch-.34),-1.}.Cross(Along).Unit();
        return {Along,Along.Cross(Normal),Normal*S,Palm[I]-Along*(.78*Knuckle)-Normal*(S*2.35)};
    }
    Point Paper(double Angle,double X,double Y,double Z) const
    {
        const double Across=Y*std::cos(Angle)-Z*std::sin(Angle);
        const double Above=Y*std::sin(Angle)+Z*std::cos(Angle);
        return Spine+Point{X*std::cos(Pitch)-Above*std::sin(Pitch),Across,
                           X*std::sin(Pitch)+Above*std::cos(Pitch)};
    }
    Book(const Frame& F,double ShoulderHeight,double KneeHeight=0.)
    {
        const double Scale=std::clamp(ShoulderHeight/49.,.84,1.16);
        Spine={(23.+9.*F.Reach)*Scale+F.EaseCm,0.,(18.+12.*F.Reach)*Scale+F.EaseCm};
        // The near knee is raised on a ground seat. Keep the lower edge
        // clear even when the shoulder line is low or the boots are tall.
        Spine.Z=std::max(Spine.Z,KneeHeight+11.+F.EaseCm);
        Pitch=(14.+15.*F.Reach)*Pi/180.;
        Cover=(80.-74.*F.Spread)*Pi/180.;
        Leaf=Cover+(Pi-2.*Cover)*F.Page;
        for (int I=0;I<2;++I)
        {
            const double Side=I ? 1. : -1.;
            Palm[I]=Paper(Side*Cover,-3.,Side*(Width-1.),-1.35);
        }
        const Point Corner=Paper(Leaf,5.,Width-3.,0.)+Point{-std::sin(Pitch)*.24,0.,std::cos(Pitch)*.24};
        // Retract over the top of the paper, clear of the spine.
        Palm[1]=Palm[1]+(Corner-Palm[1])*F.Lift;
        Palm[1].Z+=4.*F.Lift*(1.-F.Lift)*6.;
    }
};

inline bool Fits(double Upper,double Lower,double Span)
{
    return std::isfinite(Upper+Lower+Span) && Upper>2. && Lower>2. &&
           Span>std::abs(Upper-Lower)+.5 && Span<Upper+Lower-.1;
}
}
