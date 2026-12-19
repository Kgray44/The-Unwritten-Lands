#pragma once

#include <cmath>

namespace WayfinderII
{
// A confirmation is a single down/up pair. Once an aim or availability
// change cancels it, returning to the same slice cannot revive the press.
struct ConfirmPress
{
    int Choice=-1;
    void Begin(int Selected,bool Eligible) { Choice=Eligible ? Selected : -1; }
    void Observe(int Selected,bool Eligible)
    {
        if (!Eligible || Selected!=Choice) Choice=-1;
    }
    bool Matches(int Selected) const { return Choice>=0 && Choice==Selected; }
};

// Clockwise from north. Input uses a screen-space Y axis. Keep a narrow
// angular margin at the seam without ever snapping across the neutral zone.
inline int Sector(double X,double Y,int Count,int Previous=-1)
{
    if (Count<1 || !std::isfinite(X) || !std::isfinite(Y) || X*X+Y*Y<.09) return -1;
    constexpr double Turn=6.283185307179586;
    const double Angle=std::atan2(X,-Y);
    // One stop or two invitation choices leave deliberate gaps at the sides.
    if (Count<=2 && std::abs(std::remainder(Angle,Turn/Count))>1.237) return -1;
    const double Index=Angle*Count/Turn;
    if (Previous>=0 && Previous<Count && std::abs(std::remainder(Index-Previous,double(Count)))<.55)
        return Previous;
    return (int(std::floor(Index+.5))+Count)%Count;
}

inline int Step(int Previous,int Delta,int Count)
{
    if (Count<1) return -1;
    if (Previous<0) return Delta<0 ? Count-1 : 0;
    return (Previous+Delta+Count)%Count;
}
}
