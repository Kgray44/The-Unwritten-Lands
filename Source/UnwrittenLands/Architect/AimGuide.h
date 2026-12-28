#pragma once

// Advisory only. In the bay's local cm, side zero faces +X. Corner zero
// is (+X,+Y). Scores are projections, not world alignment or load claims.
namespace Architect::Aim
{
constexpr int Socket(double X,double Y,bool Corner,int Previous=-1)
{
    const double Scores[]={Corner ? X+Y : X,Corner ? Y-X : Y,Corner ? -X-Y : -X,Corner ? X-Y : -Y};
    int Best=0;
    for (int I=1;I<4;++I)
        if (Scores[I]>Scores[Best]) Best=I;
    // Keep an edge through 6 cm of diagonal jitter, or a corner through
    // 3 cm past one axis. Always compare to the actual best candidate.
    if (Previous>=0 && Previous<4 && Scores[Previous]+6.>=Scores[Best]) return Previous;
    return Best;
}

constexpr unsigned CentreAxes(double X,double Y,unsigned Previous=0)
{
    auto Near=[](double Value,bool Held)
    {
        const double Limit=Held ? 8. : 4.;
        return Value>=-Limit && Value<=Limit;
    };
    return (Near(X,(Previous&1)!=0) ? 1u : 0u)|(Near(Y,(Previous&2)!=0) ? 2u : 0u);
}
}
