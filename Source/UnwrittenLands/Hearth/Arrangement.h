#pragma once

#include "Home.h"
#include <numbers>

namespace Hearth
{
using Guid=std::array<std::uint32_t,4>;
using ItemId=std::uint64_t;
using Byte=std::uint8_t;

enum class Mount : Byte { Top, Rod };
struct Setting
{
    ItemId Item{}, Under{}; // Quartermaster instance, optional book underneath
    Guid Base{};            // all four words of the Homestead piece
    Byte Socket{};
    Mount How{};
    Point At{};             // local cm relative to the named surface
    double Angle{};         // local degrees, preserve small deliberate rotations
    Byte Draw{};            // gather towards the positive end of the rod, 0..100
    bool operator==(const Setting&) const = default;
};
struct Arrangement
{
    Links<Guid> Room;
    Byte Count{};
    std::array<Setting,12> Items{};
    bool operator==(const Arrangement&) const = default;
};

inline bool WellFormed(const Arrangement& A)
{
    if (!A.Room.Valid() || A.Count>A.Items.size()) return false;
    for (unsigned I=0;I<A.Items.size();++I)
    {
        const auto& P=A.Items[I];
        if (I>=A.Count) { if (P!=Setting{}) return false; continue; }
        if (!P.Item || P.Base==Guid{} || P.How>Mount::Rod || P.Draw>100 ||
            !(std::abs(P.Angle)<=180. && std::abs(P.At.X)<=1000. && std::abs(P.At.Y)<=1000.)) return false;
        if (P.How==Mount::Rod ? (P.Under || P.Base!=A.Room.Window) : P.Draw!=0) return false;
        bool Rooted=!P.Under;
        for (unsigned J=0;J<I;++J)
        {
            const auto& Other=A.Items[J];
            if (P.Item==Other.Item) return false;
            if (P.Under==Other.Item && P.Base==Other.Base && Other.How==Mount::Top &&
                P.Socket==Other.Socket) Rooted=true;
        }
        if (!Rooted) return false;
    }
    return true;
}

// Owner readbacks only. A rod uses the measured clear opening below it.
// Tailor provides closed/gathered widths, fold depth and finished drop.
struct Surface { Box Frame{}; double Z{}, Clearance{}; Mount How{}; };
struct Shape
{
    double HalfX{}, HalfY{}, Height{}, GatheredHalfY{};
    bool Stackable{}, Textile{};
};
struct Placed
{
    Box Foot{};
    double Bottom{},Top{};
    bool Stackable{};
};
using Display=std::array<Placed,12>;
enum class Fit { Good, Changed, Missing, Protected, WrongMount, Edge, Tall, Overlap, Sweep, Passage };
struct Result
{
    Fit Why=Fit::Changed;
    ItemId Item{};
    bool Ready() const { return Why==Fit::Good; }
};

inline bool Contains(Box Parent,Box Child)
{
    const auto D=Local(Parent,{Child.X,Child.Y});
    return std::abs(D.X)+Child.Project(Parent.Cos,Parent.Sin)<=Parent.HalfX+1.e-6 &&
           std::abs(D.Y)+Child.Project(-Parent.Sin,Parent.Cos)<=Parent.HalfY+1.e-6;
}

namespace Detail
{
// Both an authorized observation and a proposal need the same geometry.
// Call only with a checked, owner-matched arrangement.
template<class Owner>
Result ResolveDisplay(const Arrangement& A,Owner& View,Display& Out)
{
    Display Next{};
    for (unsigned I=0;I<A.Count;++I)
    {
        const auto& P=A.Items[I];
        Surface S;
        Shape D;
        if (!View.Resolve(P.Base,P.Socket,S) || !View.Measure(P.Item,D))
            return {Fit::Missing,P.Item};
        const bool Hanging=P.How==Mount::Rod;
        if (P.How!=S.How || Hanging!=D.Textile ||
            (Hanging && !(D.GatheredHalfY>0. && D.GatheredHalfY<=D.HalfY)))
            return {Fit::WrongMount,P.Item};
        if (!Valid(S.Frame) || !std::isfinite(S.Z) || !(S.Clearance>0. && std::isfinite(S.Clearance)) ||
            !(D.HalfX>0. && D.HalfY>0. && D.Height>0. && std::isfinite(D.HalfX+D.HalfY+D.Height))) return {};
        const double Angle=P.Angle*std::numbers::pi/180.;
        const double C=std::cos(Angle), Sn=std::sin(Angle);
        const auto Here=Offset(S.Frame,P.At.X,P.At.Y);
        const double X=S.Frame.Cos*C-S.Frame.Sin*Sn, Y=S.Frame.Sin*C+S.Frame.Cos*Sn;
        auto& Part=Next[I];
        Part.Foot={Here.X,Here.Y,D.HalfX,D.HalfY,X,Y};
        if (!Valid(Part.Foot) || !Contains(S.Frame,Part.Foot)) return {Fit::Edge,P.Item};
        Part.Bottom=Hanging ? S.Z-D.Height : S.Z;
        Part.Stackable=D.Stackable && !Hanging;
        if (Hanging)
        {
            const double Shift=(D.HalfY-D.GatheredHalfY)*P.Draw/100.;
            Part.Foot.X-=Shift*Y;
            Part.Foot.Y+=Shift*X;
            Part.Foot.HalfY-=Shift;
        }
        if (P.Under)
            for (unsigned J=0;J<I;++J) if (P.Under==A.Items[J].Item)
            {
                if (!Next[J].Stackable || !D.Stackable || !Contains(Next[J].Foot,Part.Foot))
                    return {Fit::Edge,P.Item};
                Part.Bottom=Next[J].Top;
            }
        Part.Top=Part.Bottom+D.Height;
        if (!std::isfinite(Part.Top) || !(Part.Top>Part.Bottom) ||
            (Hanging ? D.Height : Part.Top-S.Z)>S.Clearance) return {Fit::Tall,P.Item};
        for (unsigned J=0;J<I;++J)
            if (Part.Bottom<Next[J].Top && Part.Top>Next[J].Bottom &&
                HomePhysics::Intersect(Part.Foot,Next[J].Foot)) return {Fit::Overlap,P.Item};
        if (!View.Clear(P,Part)) return {Fit::Sweep,P.Item};
    }
    Out=Next;
    return {Fit::Good};
}

}

// Moves and restores require the route even when the tabletop fits.
// A failed preview never changes the previous display.
template<class Owner>
Result Arrange(const Arrangement& A,Owner& View,Display& Out)
{
    if (!WellFormed(A) || !View.Matches(A.Room)) return {};
    if (!View.Paths(A.Room).Ready()) return {Fit::Passage};
    return Detail::ResolveDisplay(A,View,Out);
}

// Edit one placement, including a manual curtain draw or a chosen
// alternate shelf. Addition only refers to a real, owner-supplied item.
// Removal, packing and changes to the support itself stay with the owner.
template<class Owner>
Result Edit(const Arrangement& Before,const Setting& Proposed,Owner& View,Arrangement& Out)
{
    if (!WellFormed(Before) || !Proposed.Item) return {};
    auto Next=Before;
    unsigned I=0;
    while (I<Next.Count && Next.Items[I].Item!=Proposed.Item) ++I;
    if (I==Next.Items.size()) return {};
    if (!View.MayEdit(Before,Proposed)) return {Fit::Protected,Proposed.Item};
    if (I==Next.Count) ++Next.Count;
    Next.Items[I]=Proposed;
    Display Proof;
    const auto R=Arrange(Next,View,Proof);
    if (R.Ready()) Out=Next;
    return R;
}
}
