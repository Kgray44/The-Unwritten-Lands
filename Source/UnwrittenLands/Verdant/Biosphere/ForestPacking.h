#pragma once
#include "ForestTiles.h"

namespace Verdant::Biosphere::ForestTiles::Registered
{
// Inputs are read back from the registered components and actual capsule
// shapes in island-local SI, not reconstructed from the source proposal.
// X,Y,Z are transformed unit axes and include uniform instance scale.
struct Vector {double X,Y,Z;};
struct Frame {Vector Pivot,X,Y,Z;};
struct Capsule {Vector Centre,Axis;double RadiusM,HeightM;}; // full height including both caps
struct Measurement
{
    std::uint64_t Id;
    unsigned Code;
    Seat Mount;
    unsigned Slot;
    Frame Visual;
    std::optional<Capsule> Body;
};
inline double Distance(Vector a,Vector b)
{
    return std::hypot(a.X-b.X,a.Y-b.Y,a.Z-b.Z);
}
inline Frame Basis(const Wildwood::Stem& t)
{
    const double angle=t.Yaw*.017453292519943295;
    const double a=t.Scale*std::cos(angle),b=t.Scale*std::sin(angle);
    return {{t.X,t.Y,t.Z},{a,b,0.},{-b,a,0.},{0.,0.,t.Scale}};
}
// Bound displacement for *all* points using the difference of each
// basis column. The limit lies inside the separately reserved 24 mm.
inline bool Fits(const Wildwood::Stem& t,const Frame& actual,double radius,double height)
{
    const auto basis=Basis(t);
    const double motion=Distance(actual.Pivot,basis.Pivot)+
        (Distance(actual.X,basis.X)+Distance(actual.Y,basis.Y))*radius/t.Scale+
        Distance(actual.Z,basis.Z)*height/t.Scale;
    return motion<=.002;
}
inline bool BodyFits(const Wildwood::Stem& t,const Capsule& body)
{
    const auto b=Basis(t);
    const Vector centre{t.X+.04*b.X.X-.02*b.Y.X,t.Y+.04*b.X.Y-.02*b.Y.Y,t.Z+1.99*t.Scale};
    const double radius=.16*t.Scale,height=4.67*t.Scale;
    return Distance(body.Centre,centre)+Distance(body.Axis,{0.,0.,1.})*.5*height+
        std::abs(body.RadiusM-radius)+std::abs(body.HeightM-height)<=.002;
}

template<class Source>
bool Validate(const Ticket& key,const Source& src,const Row& accepted,const Measurement& m)
{
    const auto& t=accepted.Tree;
    if (!src.Current(key) || t.Id!=m.Id || t.Form!=m.Code || accepted.Slot!=m.Slot ||
        accepted.Mount!=m.Mount || bool(m.Body)!=accepted.Solid ||
        !Fits(t,m.Visual,accepted.CrownM,accepted.HeightM) ||
        (m.Body && !BodyFits(t,*m.Body))) return false;
    const auto p=m.Visual.Pivot;
    const auto base=src.Footprint(p.X,p.Y,accepted.RootM+.002);
    const auto sweep=src.Footprint(p.X,p.Y,accepted.CrownM+.002);
    if (!base || !sweep || !Detail::Valid(*base,p.Z) || !Detail::Valid(*sweep,p.Z)) return false;
    const auto* bank=Hill::BankFor(m.Code);
    const auto* profile=m.Mount==Seat::Escarpment ? &Steep::Spire :
        m.Mount==Seat::Canopy101 ? &Hill::Spire :
        m.Mount==Seat::Bankwood ? (bank ? &bank->Limits : nullptr) : Art::Find(m.Code);
    if (!profile || profile->Code!=m.Code || base->MinBankM<=0. || base->MinCoastM<=0. ||
        base->MaxGrade>profile->MaxGrade || std::max(base->RiseM,base->DropM)+.001>profile->ReliefM*t.Scale ||
        sweep->RiseM+.002>=profile->ClearanceM*t.Scale) return false;
    if (m.Mount==Seat::Escarpment && (sweep->MaxGrade>.95 ||
        sweep->RiseM+1.922>=profile->ClearanceM*t.Scale)) return false;
    Row observed=accepted;
    observed.Tree.X=p.X;observed.Tree.Y=p.Y;observed.Tree.Z=p.Z;
    const auto clear=src.Clear(key,Query{observed,observed.HoldM()+WaterGapM});
    return clear && *clear && src.Current(key);
}
}
