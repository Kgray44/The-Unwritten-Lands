#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace Wilds::Hare
{
// Horizontal metres, measured from the animal at this server sample.
// A visitor behind a static obstruction is excluded by the host sensor.
struct XY
{
    double X=0.,Y=0.;
    double Dot(XY b) const {return X*b.X+Y*b.Y;}
    double Size2() const {return Dot(*this);}
    XY Scale(double s) const {return {X*s,Y*s};}
    XY Unit() const {return Size2()>1.e-10 ? Scale(1./std::sqrt(Size2())) : XY{};}
};

struct Choice
{
    XY Direction;
    double Metres=0.;
    int Attempts=0,Clear=0;
};

// The derivative of squared separation must be non-negative along
// the entire leg. Its minimum for a straight segment is at the start.
template<class People>
bool Away(const People& people,XY direction)
{
    for (XY to:people)
        if (to.Dot(direction)>1.e-7) return false;
    return true;
}

struct StrideChoice
{
    double Bend=0.,Reach=1.8;
};

// Opening a small angle under pursuit prevents a straight outward
// run from becoming the exact same line in reverse. Both inputs come
// from the existing site identity and event number, never a view.
inline StrideChoice Jink(double side,double length)
{
    return {(side<.5?-1.:1.)*(.13+.14*std::abs(side*2.-1.)),1.51+.29*length};
}

template<class People,class Validate>
Choice Escape(const People& people,XY heading,Validate clear,StrideChoice stride={})
{
    struct Route {XY Unit; double Rank;};
    std::array<Route,10> routes{};
    int n=0;
    const auto consider=[&](XY dir,bool preferred=false)
    {
        if (dir.Size2()<.99 || !Away(people,dir)) return;
        double rank=1.e6;
        for (XY to:people)
            rank=std::min(rank,to.Size2()-3.6*to.Dot(dir)-.5*to.Unit().Dot(dir));
        rank+=.14*dir.Dot(heading);
        if (preferred) rank+=1.e8;
        int at=0;
        for (;at<n;++at)
        {
            if (dir.Dot(routes[at].Unit)>.999999) return;
            if (rank>routes[at].Rank || (rank==routes[at].Rank &&
                (dir.X>routes[at].Unit.X || (dir.X==routes[at].Unit.X && dir.Y>routes[at].Unit.Y)))) break;
        }
        if (at>=int(routes.size())) return;
        n=std::min(n+1,int(routes.size()));
        for (int i=n-1;i>at;--i) routes[i]=routes[i-1];
        routes[at]={dir,rank};
    };
    if (stride.Bend!=0.)
    {
        XY nearest{};
        double best=1.e20;
        for (XY to:people)
            if (to.Size2()<best) {nearest=to;best=to.Size2();}
        const auto out=nearest.Unit().Scale(-1.);
        // Take a wider line when an approach would otherwise send the
        // rabbit directly back along the previous bound.
        const double a=stride.Bend*(out.Dot(heading)<-.86?2.5:1.);
        const double c=std::cos(a),s=std::sin(a);
        consider({out.X*c-out.Y*s,out.Y*c+out.X*s},true);
    }
    // Exact tangents let a rabbit slip between opposing walkers even
    // when neither perpendicular happens to align with the radial fan.
    for (XY to:people)
    {
        const auto d=to.Unit();
        consider(d.Scale(-1.));
        consider({-d.Y,d.X});
        consider({d.Y,-d.X});
    }
    for (int i=0;i<16;++i)
    {
        const double a=i*.39269908169872415;
        consider({std::cos(a),std::sin(a)});
    }
    Choice pick;
    for (double distance:{stride.Reach,.9,.45})
    {
        for (int i=0;i<n;++i)
        {
            ++pick.Attempts;
            if (!clear(routes[i].Unit.Scale(distance))) continue;
            if (!pick.Clear)
            {
                pick.Direction=routes[i].Unit;
                pick.Metres=distance;
            }
            if (++pick.Clear==2) return pick;
        }
        if (pick.Clear) break;
    }
    return pick;
}

// An individual settles near the end of its own escape. Short feeding
// moves vary in length and heading without relying on a viewer or RNG.
inline XY Browse(double seed,double length,int index)
{
    const double a=6.283185307179586*seed+2.399963229728653*index;
    return {length*std::cos(a),length*std::sin(a)};
}

inline bool FreshPatch(XY destination,XY settled,XY original,XY prior)
{
    const auto d2=[&](XY point)
    {
        const XY d{destination.X-point.X,destination.Y-point.Y};
        return d.Size2();
    };
    return d2(settled)<=36. && d2(original)>.36 && d2(prior)>.36;
}

struct Sample
{
    double Travel,Lift;
};
inline Sample Bound(double elapsed,double duration,double initialLift)
{
    const double t=std::clamp(elapsed/duration,0.,1.);
    const double movement=t*t*(3.-2.*t);
    // The next arc begins at the precise height of an interrupted one.
    const double arc=4.*t*(1.-t);
    return {movement,initialLift*(1.-movement)+(13.-initialLift)*arc};
}
}
