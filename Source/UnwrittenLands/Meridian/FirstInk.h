#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

// Presentation only. No terrain, seed, subject list, profile store or network access.
namespace Meridian
{
struct Point
{
    double North=0., East=0., Up=0.;
    bool Valid() const
    {
        return std::abs(North)<=4096. && std::abs(East)<=4096. && std::abs(Up)<=4096.;
    }
};

template<class Vector> Point Metres(const Vector& V) { return {V.X,V.Y,V.Z}; }

// Match the recorder's 5 cm stop tolerance, including height. Never merge
// opposite banks just because they project into the same 4 m ink cell.
inline bool SameStop(Point A,Point B)
{
    return A.Valid() && B.Valid() && std::hypot(A.North-B.North,A.East-B.East,A.Up-B.Up)<=.05;
}

struct Paper { double Right,Down; };
inline Paper Project(Point At,Paper Centre,double PixelsPerMetre)
{
    return {(At.East-Centre.Right)*PixelsPerMetre,(-At.North-Centre.Down)*PixelsPerMetre};
}

struct Bar { double Metres,Pixels; };
inline Bar Scale(double Zoom)
{
    const double M=Zoom>=20. ? 2. : Zoom>=10. ? 5. : Zoom>=5. ? 10. :
        Zoom>=2.5 ? 20. : Zoom>=1. ? 50. : 100.;
    return {M,M*Zoom};
}

// One optional read from the active Compass owner. Nothing is applied or
// serialized here. Until independent navigation overrides arrive, the existing
// Compass Interface.Presentation guide mode controls optional detail on demand.
enum class Depth { Relaxed, Explorer, Navigator };
struct Navigation
{
    Depth Method=Depth::Explorer;
    bool TurnHelp=false, ShowPosition=true;
};
template<class Preferences>
Navigation ReadNavigation(const Preferences& Prefs)
{
    if constexpr (requires { Prefs.MeridianNavigation(); })
        return Prefs.MeridianNavigation();
    else if constexpr (requires { Prefs.Options.Mode; })
    {
        using Mode=decltype(Prefs.Options.Mode);
        if (Prefs.Options.Mode==Mode::Expedition) return {Depth::Navigator,true,true};
        if (Prefs.Options.Mode==Mode::Explorer) return {Depth::Explorer,true,true};
        return {Depth::Relaxed,false,true};
    }
    else return {};
}

struct Ruler
{
    // The draft dies with the open sheet. It never feeds marks, reports or sights.
    std::optional<Point> Start,End;
    void Place(Point P)
    {
        if (End) { Start.reset(); End.reset(); }
        else if (!P.Valid()) return;
        else if (Start) End=P;
        else Start=P;
    }
    // Use the same true-north convention as Journey. A pencil line knows
    // no elevation, intervening terrain, route or current walker position.
    template<class SurveyLine> std::optional<SurveyLine> Reading() const
    {
        if (!Start || !End) return {};
        return SurveyLine(End->North-Start->North,End->East-Start->East,0.);
    }
};

// Four adjacent measured samples or no contour. Interpolate inside their
// 2 x 2 footprint only. Suppress cliffs, water, flat plateaux and missing
// tiles. Split consistently along the SW-NE diagonal, even at saddles.
template<class Emit>
void Contours(const std::array<Point,4>& Q,Emit Draw)
{
    double Low=Q[0].Up,High=Low;
    for (const Point P:Q)
    {
        if (!P.Valid()) return;
        Low=std::min(Low,P.Up);
        High=std::max(High,P.Up);
    }
    if (High-Low>8.) return;
    for (double H=2.*std::floor(Low/2.)+2.; H<=High; H+=2.)
    {
        auto Triangle=[&](Point A,Point B,Point C)
        {
            Point Hit[2]{};
            int Count=0;
            auto Edge=[&](Point U,Point V)
            {
                if ((U.Up<H)==(V.Up<H)) return;
                const double T=(H-U.Up)/(V.Up-U.Up);
                Hit[Count++]={U.North+(V.North-U.North)*T,U.East+(V.East-U.East)*T,H};
            };
            Edge(A,B); Edge(B,C); Edge(C,A);
            if (Count==2 && !SameStop(Hit[0],Hit[1])) Draw(Hit[0],Hit[1]);
        };
        Triangle(Q[0],Q[1],Q[2]);
        Triangle(Q[0],Q[2],Q[3]);
    }
}

// The caller supplies only Journey's measured cells. Keep this off the paint path.
template<class Find,class Emit>
void SurveySquare(int N,int E,Find DrySample,Emit Draw)
{
    const auto A=DrySample(N,E);
    if (!A) return;
    const auto B=DrySample(N+1,E);
    if (!B) return;
    const auto C=DrySample(N+1,E+1);
    if (!C) return;
    const auto D=DrySample(N,E+1);
    if (D) Contours({*A,*B,*C,*D},Draw);
}

// Chronological record order comes from Journey, never filename, wall time
// or album sort. Leave the page untouched if there is no original.
template<class Page>
bool FirstPrint(Page& Reader,int Notes,int Prints)
{
    if (Notes<0 || Prints<=0 || Notes>32768 || Prints>32768-Notes) return false;
    Reader.Index=Notes+1;
    return Reader.Photo(Notes,Prints)==0;
}

// A coarse excerpt is all that can cross this boundary. It cannot carry a
// name, trail, exact station, observer, local file, print or private annotation.
struct Excerpt { int BandNorth,BandEast; };
inline std::optional<Excerpt> Preview(Point Observed,bool ExplicitlyChosen)
{
    if (!ExplicitlyChosen || !Observed.Valid()) return {};
    // The final band includes the positive edge, like Journey's last cell.
    const auto Band=[](double V){ return std::min(63,int(std::floor(V/64.))); };
    return Excerpt{Band(Observed.North),Band(Observed.East)};
}
inline std::optional<Point> Report(Excerpt Area,bool SameWorld,bool Granted,bool Accepted)
{
    if (!SameWorld || !Granted || !Accepted ||
        Area.BandNorth < -64 || Area.BandNorth>=64 || Area.BandEast < -64 || Area.BandEast>=64) return {};
    return Point{64.*Area.BandNorth+32.,64.*Area.BandEast+32.};
}
}
