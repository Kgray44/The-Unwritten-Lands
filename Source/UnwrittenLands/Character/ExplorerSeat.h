#pragma once

#include <algorithm>
#include <cmath>

// Cosmetic ground sitting on the fitted explorer. Distances in centimetres.
// The pose is evaluated from the shared gesture clock. Nothing here advances
// the pawn, locks its input or changes its collision shape.
namespace ExplorerSeat
{
constexpr double Duration=12.;
constexpr double Down=1.52, Up=1.38, Stop=.48;
constexpr double Hips=14.5, Back=-16.;
constexpr double FrontFoot=45., NearFoot=20.;
constexpr double ProbeInterval=.20;

inline double Ease(double X)
{
    X=std::clamp(X,0.,1.);
    return X*X*(3.-2.*X);
}

inline double Phase(double Elapsed,double Remaining)
{
    if (!std::isfinite(Elapsed+Remaining)) return 0.;
    return std::clamp(std::min(Elapsed/Down,Remaining/Up),0.,1.);
}

// The replicated server clock may still predate an idle state already
// received. Time since receipt is a lower bound, never a fresh start.
inline double PresentationTime(double Released,double ServerNow,double Received,double LocalNow)
{
    if (Received<0. || LocalNow<Received || ServerNow<Released-.10 ||
        !std::isfinite(Released+ServerNow+Received+LocalNow)) return ServerNow;
    return std::max(ServerNow,Released+(LocalNow-Received));
}

// Only a transition out of the same ground sit can unwind its pose.
// The last evaluation may have happened long before the player stood.
inline double ReturnPhase(double Start,double End,double Released,double Now,bool Still)
{
    // A slightly slow client clock should still show the seated pose.
    const double Age=Now-Released;
    const double Span=Still ? Stop : .28;
    if (!(Age>=-.10 && Age<Span && Released>=Start && Released<End)) return 0.;
    return Phase(Released-Start,End-Released)*(1.-std::max(0.,Age)/Span);
}

struct Form
{
    double Drop, Lean, Heel[2], Arm, Brace, Breath;
    explicit Form(double T,double Time)
    {
        const double P=std::clamp(T,0.,1.);
        // Lead with the chest. Reach the floor late, after the nearer heel
        // comes forward. Reverse the path for a deliberate stand.
        Drop=Ease((P-.065)/.935);
        Lean=Ease(P/.51)*(24.-15.*Ease((P-.52)/.48));
        Heel[0]=Ease((P-.33)/.62);
        Heel[1]=Ease((P-.16)/.68);
        Arm=Ease(P/.66);
        Brace=Ease((P-.47)/.53);
        Breath=std::sin(1.58*Time)*Ease((P-.85)/.15);
    }
};

// Solve a two-link chain in its bending plane. The caller supplies the
// direction and knee/elbow pole in the mesh's component space.
struct Reach
{
    double Length=0., Along=0., Height=0.;
    bool Solve(double A,double B,double Distance)
    {
        if (!(A>2. && B>2. && Distance>.001 && std::isfinite(A+B+Distance))) return false;
        Length=std::clamp(Distance,std::abs(A-B)+.1,A+B-.01);
        Along=.5*(Length+(A*A-B*B)/Length);
        Height=std::sqrt(std::max(0.,A*A-Along*Along));
        return true;
    }
};
}
