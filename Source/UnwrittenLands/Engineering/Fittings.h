#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>

namespace Ingenuity::Fittings
{
// Plate coordinates in cm. One positive quarter-turn takes +Y to +Z.
// Tank positions are bottom centres. All other positions are midpoints
// or, for a bend, the intersection of the two centre lines.
struct Point
{
    double Y=0.,Z=0.;
    bool operator==(const Point&) const=default;
};

enum class Kind { TankA,TankB,Pipe,Elbow,Valve,Check };

struct Piece
{
    std::uint32_t Id=0;
    Kind Type=Kind::Pipe;
    Point Pos{};
    int Turn=0,Opening=0;
    double Length=40.;

    bool operator==(const Piece&) const=default;
    int Exits() const { return Type==Kind::TankA || Type==Kind::TankB ? 1 : 2; }
    Point Normal(int N) const
    {
        if (N<0 || N>=Exits()) return {};
        const Point V=Exits()==1 ? Point{1.,0.} :
            N==0 ? Point{-1.,0.} : Type==Kind::Elbow ? Point{0.,-1.} : Point{1.,0.};
        switch (Turn)
        {
        case 0: return V;
        case 1: return {-V.Z,V.Y};
        case 2: return {-V.Y,-V.Z};
        case 3: return {V.Z,-V.Y};
        default: return {};
        }
    }
    Point Port(int N) const
    {
        const Point V=Normal(N);
        const double Arm=Exits()==1 ? 40. : Type==Kind::Pipe ? Length*.5 : 20.;
        return {Pos.Y+Arm*V.Y,Pos.Z+Arm*V.Z};
    }
};

enum class Match { None,Near,Seal,Block };
struct Pair
{
    Match Status=Match::None;
    int A=-1,B=-1;
    const char* Why="Separate";
};

namespace FitDetail
{
inline bool Finite(double D)
{
    constexpr std::uint64_t Exponent=0x7ff0000000000000ull;
    return (std::bit_cast<std::uint64_t>(D)&Exponent)!=Exponent;
}
inline double Abs(double V) { return V<0. ? -V : V; }

// Rectangular projections of the round barrels, socket collars, elbow
// corner and tanks. A socket is indexed only on the last 6 cm of a run.
struct Rect
{
    double Left,Right,Bottom,Top;
    int Socket=-1;
    bool Overlaps(const Rect& B) const
    {
        constexpr double E=1.e-9;
        return Left<B.Right-E && B.Left<Right-E && Bottom<B.Top-E && B.Bottom<Top-E;
    }
};

struct Footprint
{
    std::array<Rect,5> Shape{};
    int Count=0;
    Rect Bounds{240.,-240.,276.,4.};
    void Add(Rect R)
    {
        Shape[Count++]=R;
        Bounds.Left=std::min(Bounds.Left,R.Left);
        Bounds.Right=std::max(Bounds.Right,R.Right);
        Bounds.Bottom=std::min(Bounds.Bottom,R.Bottom);
        Bounds.Top=std::max(Bounds.Top,R.Top);
    }
    void Run(Point A,Point B,double Radius,int Socket=-1)
    {
        const double Y=A.Y==B.Y ? Radius : 0., Z=A.Z==B.Z ? Radius : 0.;
        Add({std::min(A.Y,B.Y)-Y,std::max(A.Y,B.Y)+Y,
             std::min(A.Z,B.Z)-Z,std::max(A.Z,B.Z)+Z,Socket});
    }
    const char* Build(const Piece& P)
    {
        if (P.Type<Kind::TankA || P.Type>Kind::Check || !Finite(P.Pos.Y) ||
            !Finite(P.Pos.Z) || !Finite(P.Length)) return "Invalid part";
        const bool Tank=P.Exits()==1;
        if (P.Turn<0 || P.Turn>3 || (Tank && P.Turn%2)) return "Keep tank upright";
        if (P.Opening<0 || P.Opening>4 || (P.Type!=Kind::Valve && P.Opening))
            return "Invalid valve setting";
        if (P.Length<20. || P.Length>140. || int(P.Length/10.)*10.!=P.Length ||
            (P.Type!=Kind::Pipe && P.Length!=40.)) return "Invalid pipe length";
        const double Y=P.Pos.Y,Z=P.Pos.Z;
        if (Tank) Add({Y-30.,Y+30.,Z,Z+80.});
        if (P.Type==Kind::Elbow) Add({Y-5.,Y+5.,Z-5.,Z+5.});
        for (int I=0;I<P.Exits();++I)
        {
            const Point N=P.Normal(I), End=P.Port(I);
            const Point Shoulder{End.Y-6.*N.Y,End.Z-6.*N.Z};
            const Point Start=Tank ? Point{Y+30.*N.Y,Z} : P.Pos;
            Run(Start,Shoulder,5.);
            Run(Shoulder,End,6.,I);
        }
        if (Bounds.Left< -240. || Bounds.Right>240. || Bounds.Bottom<4. || Bounds.Top>276.)
            return "Outside the plate";
        return nullptr;
    }
};

inline Pair Contact(const Piece& A,const Piece& B,const Footprint& SA,const Footprint& SB)
{
    if (A.Id && A.Id==B.Id) return {Match::Block,-1,-1,"Duplicate part id"};
    if (A.Exits()==1 && A.Type==B.Type) return {Match::Block,-1,-1,"Tank already on plate"};
    Pair R;
    double Best=100.; // nearest pair within 10 cm for alignment feedback
    for (int I=0;I<A.Exits();++I) for (int J=0;J<B.Exits();++J)
    {
        const auto P=A.Port(I), Q=B.Port(J);
        const double Y=P.Y-Q.Y,Z=P.Z-Q.Z, D=Y*Y+Z*Z;
        if (D>Best) continue;
        const auto U=A.Normal(I),V=B.Normal(J);
        const bool Facing=U.Y==-V.Y && U.Z==-V.Z;
        // Cardinal axes make Y,Z the axial and lateral errors in either order.
        if (Facing && Abs(Y)<=.05+1.e-9 && Abs(Z)<=.05+1.e-9)
        {
            if (R.Status==Match::Seal) return {Match::Block,I,J,"Ambiguous joint"};
            R={Match::Seal,I,J,"Quick seal"};
        }
        else if (R.Status!=Match::Seal)
            R={Match::Near,I,J,Facing ? "Align the collars" : "Face outlets together"};
        Best=D;
    }
    if (SA.Bounds.Overlaps(SB.Bounds))
        for (int I=0;I<SA.Count;++I) for (int J=0;J<SB.Count;++J)
        {
            const Rect& X=SA.Shape[I];
            const Rect& Y=SB.Shape[J];
            if (R.Status==Match::Seal && X.Socket==R.A && Y.Socket==R.B) continue;
            if (X.Overlaps(Y)) return {Match::Block,R.A,R.B,"Body interference"};
        }
    return R;
}
}

inline Pair Compare(const Piece& A,const Piece& B)
{
    FitDetail::Footprint SA,SB;
    if (const char* Why=SA.Build(A)) return {Match::Block,-1,-1,Why};
    if (const char* Why=SB.Build(B)) return {Match::Block,-1,-1,Why};
    return FitDetail::Contact(A,B,SA,SB);
}

struct Bed
{
    std::array<Piece,24> Parts{};
    int Count=0;
    std::uint32_t Next=1;

    int Index(std::uint32_t Id) const
    {
        if (!Id || Count<0 || Count>24) return -1;
        for (int I=0;I<Count;++I) if (Parts[I].Id==Id) return I;
        return -1;
    }
    bool Put(Piece P,const char*& Why);
    bool Remove(std::uint32_t Id)
    {
        const int At=Index(Id);
        if (At<0) return false;
        for (int I=At+1;I<Count;++I) Parts[I-1]=Parts[I];
        Parts[--Count]={};
        return true;
    }
};

struct Route
{
    bool Valid=false;
    const char* Why="No sealed route";
    int Count=0;
    std::array<int,24> Order{},Entry{};
    bool Forward=false,Reverse=false;
    // Keep the exact routed parts so a transfer can detect a moved,
    // replaced or reconfigured part even at the same array index.
    std::array<Piece,24> Snapshot{};
};

namespace FitDetail
{
struct Link { int Slot=-1,Pin=-1; };
struct Joints
{
    std::array<std::array<Link,2>,24> Mates{};
    int A=-1,B=-1;

    // Validate all bodies even when a piece is not on the active route.
    // An incomplete but collision-free assembly can still be edited.
    const char* Build(const Bed& L)
    {
        if (L.Count<0 || L.Count>24 || !L.Next) return "Invalid bed";
        std::array<Footprint,24> Areas{};
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            if (!P.Id || P.Id>=L.Next) return "Invalid part id";
            if (const char* Error=Areas[I].Build(P)) return Error;
            if (P.Type==Kind::TankA) A=I;
            if (P.Type==Kind::TankB) B=I;
            for (int J=0;J<I;++J)
            {
                const Pair R=Contact(P,L.Parts[J],Areas[I],Areas[J]);
                if (R.Status==Match::Block) return R.Why;
                if (R.Status!=Match::Seal) continue;
                auto& One=Mates[I][R.A];
                auto& Two=Mates[J][R.B];
                if (One.Slot>=0 || Two.Slot>=0) return "Outlet already occupied";
                One={J,R.B};
                Two={I,R.A};
            }
        }
        return nullptr;
    }
};
}

inline bool Bed::Put(Piece P,const char*& Why)
{
    if (Count<0 || Count>24 || !Next) { Why="Invalid bed"; return false; }
    Bed Proposed=*this;
    if (!P.Id)
    {
        if (Count>=24 || Next==0xffffffffu) { Why="Bed or id limit"; return false; }
        P.Id=Proposed.Next++;
        Proposed.Parts[Proposed.Count++]=P;
    }
    else
    {
        const int I=Index(P.Id);
        if (I<0 || Parts[I].Type!=P.Type) { Why="Unknown or changed part"; return false; }
        Proposed.Parts[I]=P;
    }
    FitDetail::Joints Graph;
    if (const char* Error=Graph.Build(Proposed)) { Why=Error; return false; }
    *this=Proposed;
    Why="Fitted";
    return true;
}

inline Route Trace(const Bed& L)
{
    Route R;
    FitDetail::Joints Graph;
    if (const char* Error=Graph.Build(L)) { R.Why=Error; return R; }
    if (Graph.A<0 || Graph.B<0) { R.Why="Fit both tanks"; return R; }
    std::array<bool,24> Seen{};
    bool Forward=true,Reverse=true;
    FitDetail::Link At{Graph.A,0};
    while (At.Slot>=0)
    {
        if (Seen[At.Slot]) { R.Why="Closed pipe cycle"; return R; }
        Seen[At.Slot]=true;
        const auto& P=L.Parts[At.Slot];
        R.Order[R.Count]=At.Slot;
        R.Entry[R.Count]=At.Pin;
        R.Snapshot[R.Count++]=P;
        if (At.Slot==Graph.B)
        {
            // Sealing and check direction are geometric properties.
            // The hydraulic solve applies the actual valve opening.
            R.Valid=true;
            R.Forward=Forward;
            R.Reverse=Reverse;
            R.Why=Forward || Reverse ? "Sealed" : "Opposed check valves";
            return R;
        }
        if (P.Type==Kind::Check)
        {
            Forward=Forward && At.Pin==0;
            Reverse=Reverse && At.Pin==1;
        }
        At=Graph.Mates[At.Slot][P.Exits()==1 ? 0 : 1-At.Pin];
    }
    R.Why="Unsealed outlet";
    return R;
}
}
