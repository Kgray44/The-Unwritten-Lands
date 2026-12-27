#pragma once
#include "Interior.h"

namespace Echoes
{
// Local metres on the actual kit. Sample opposite sides of a material
// surface, not the centre of the wheel's empty space or an invisible trigger.
struct Face
{
    Trace Part;
    Point A, B;
};

inline std::array<Face,8> Faces(Point Axle)
{
    const auto Rim=[&](double Side)
    {
        const double X=Axle.X+Side*.30;
        // Radius 1.025 on the continuous 0.96-1.09 m front and rear rims.
        return Face{Trace::Wheel,{X,Axle.Y-.615,Axle.Z+.82},{X,Axle.Y+.615,Axle.Z+.82}};
    };
    const auto Jamb=[](double X,double Y)
    {
        return Face{Trace::Wall,{X,Y,.81},{X,Y,1.495}};
    };
    return {{Rim(-1.),Rim(1.),
             {Trace::Stones,{.72,-1.06,.44},{1.22,-1.06,.44}},
             Jamb(-1.68,-1.18),Jamb(-1.68,1.18),Jamb(1.68,-1.12),Jamb(1.68,1.12),
             {Trace::Wall,{-.6,-1.68,1.035},{.6,-1.68,1.035}}}};
}

struct Perspective
{
    Point Eye, Forward, Body;
};

// IsExposed tests both the current viewport and the first blocking hit.
// Looking from a remote camera, through a wall or just at paving never
// counts. Body and camera can differ in ordinary third person.
template<class Project>
std::optional<Trace> Recognize(Point Axle,const Perspective& P,const Project& IsExposed)
{
    auto Delta=[](Point A,Point B){return Point{A.X-B.X,A.Y-B.Y,A.Z-B.Z};};
    auto Dot=[](Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;};
    auto Square=[&](Point V){return Dot(V,V);};
    if (!(Square(Delta(P.Body,P.Eye))<=64.) || !(std::abs(Square(P.Forward)-1.)<1.e-4)) return {};
    const auto Visible=[&](Trace Part,Point Q)
    {
        const auto To=Delta(Q,P.Eye);
        const double D2=Square(To);
        return D2>.01 && D2<=24.*24. && Square(Delta(Q,P.Body))<=24.*24. &&
            Dot(To,P.Forward)>0. && IsExposed(Part,Q);
    };
    for (const auto& Face : Faces(Axle))
        if (Visible(Face.Part,Face.A) && Visible(Face.Part,Face.B)) return Face.Part;
    return {};
}

// Canonical FGuid digits, in the same word order as Headway's private
// adapter. Neither the observer key nor the world is derived from the seed.
inline std::string Digits(const Guid& Id)
{
    std::string Text;
    Text.reserve(32);
    for (const auto Word : Id) Text+=JournalKey(Word).substr(24);
    return Text;
}

// Recreated by Core from the authenticated observer and current world.
// EventId and Sequence are allocated only by the existing owner. No new
// journal, site reveal, entitlement or write-ahead record is maintained here.
struct Audience
{
    Key Actor=0;
    std::string Observer;
    Guid Land{};
    unsigned Authored=0, Digest=0;
};

inline bool Subject(Trace Part)
{
    return Part==Trace::Wheel || Part==Trace::Wall || Part==Trace::Stones;
}

inline std::optional<Sighting> Witness(const Site& S,const Audience& Who,Trace Part)
{
    if (!S.Past.Valid() || !Subject(Part) || !Who.Actor || !Who.Digest || !Who.Authored ||
        Who.Land==Guid{} || Who.Digest!=S.Terrain || Who.Observer.size()!=32 ||
        Who.Observer.find_first_not_of("0123456789abcdef")!=std::string::npos ||
        Who.Observer.find_first_not_of('0')==std::string::npos) return {};
    const auto& B=S.Past.Bay;
    return Sighting{B.World,B.Site,B.SiteVersion,0,{},Digits(Who.Land),Who.Observer,
                    Who.Digest,Who.Authored,Part,true,false};
}
}
