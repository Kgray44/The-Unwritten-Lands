#pragma once

#include <array>
#include <algorithm>
#include <cmath>
#include <optional>

namespace Tailor::Sewing
{
// Integer predicates on the actual hoop holes. A free embroidery line
// may cross itself. Only the enclosed area and a new fill require a
// simple outline. All non-adjacent contacts count, including a T joint.
struct Knot
{
    int X=0,Y=0;
    bool operator==(const Knot&) const = default;
    bool Valid() const {return X>=0 && X<7 && Y>=0 && Y<9;}
    static int Side(Knot A,Knot B,Knot P)
    {
        if (!A.Valid() || !B.Valid() || !P.Valid()) return 0;
        return (B.X-A.X)*(P.Y-A.Y)-(P.X-A.X)*(B.Y-A.Y);
    }
    static bool On(Knot A,Knot B,Knot P)
    {
        return A.Valid() && B.Valid() && P.Valid() && !Side(A,B,P) && (P.X-A.X)*(P.X-B.X)<=0 && (P.Y-A.Y)*(P.Y-B.Y)<=0;
    }
    static bool Touch(Knot A,Knot B,Knot C,Knot D)
    {
        if (!A.Valid() || !B.Valid() || !C.Valid() || !D.Valid()) return false;
        if (On(A,B,C) || On(A,B,D) || On(C,D,A) || On(C,D,B)) return true;
        return Side(A,B,C)*Side(A,B,D)<0 && Side(C,D,A)*Side(C,D,B)<0;
    }
};

struct Outline
{
    enum class Issue { None, Short, Open, Crossing, Backtrack, Full };
    Issue Error=Issue::Short;
    int Edge=-1,Other=-1,Count=0,TwiceArea=0;
    std::array<Knot,40> Points{};
    bool Simple() const {
        if (Error!=Issue::None || Count<3 || Count>int(Points.size()) || !TwiceArea || std::abs(double(TwiceArea))>96.) return false;
        for (int I=0;I<Count;++I) if (!Points[I].Valid()) return false;
        return true;
    }
    bool CanClose() const { return Error==Issue::Open; }

    template<class Patch>
    static Outline Inspect(const Patch& Work)
    {
        Outline R;
        if (Patch::Columns!=7 || Patch::Rows!=9 || !Work.Valid() || Work.Count<3 ||
            Work.Count>int(R.Points.size()) || Work.Count>int(Work.Path.size())) return R;
        for (int I=0;I<Work.Count;++I)
            if (Work.Path[I]<0 || Work.Path[I]>=63 || (I && Work.Path[I]==Work.Path[I-1])) return R;
        const bool Joined=Work.Path[0]==Work.Path[Work.Count-1];
        R.Count=Work.Count-int(Joined);
        if (R.Count<3) return R;
        for (int I=0;I<R.Count;++I)
            R.Points[I]={Work.Path[I]%Patch::Columns,Work.Path[I]/Patch::Columns};
        for (int I=0;I<R.Count;++I)
        {
            const int Next=(I+1)%R.Count;
            const auto A=R.Points[I],B=R.Points[Next],C=R.Points[(I+2)%R.Count];
            if (Knot::On(A,B,C) || Knot::On(B,C,A))
            {
                R.Error=Issue::Backtrack;
                R.Edge=I; R.Other=Next;
                return R;
            }
            for (int J=I+2;J<R.Count;++J)
            {
                if (I==0 && J==R.Count-1) continue;
                if (!Knot::Touch(A,B,R.Points[J],R.Points[(J+1)%R.Count])) continue;
                R.Error=Issue::Crossing;
                R.Edge=I; R.Other=J;
                return R;
            }
            R.TwiceArea+=A.X*B.Y-A.Y*B.X;
        }
        if (!R.TwiceArea) return R;
        R.Error=Joined ? Issue::None : R.Count<int(Work.Path.size()) ? Issue::Open : Issue::Full;
        return R;
    }
    template<class Patch>
    int AreaMm2(const Patch& Work) const
    {
        if (!Simple() || !Work.Valid()) return 0;
        const auto Fresh=Inspect(Work);
        if (!Fresh.Simple() || Fresh.Count!=Count || Fresh.TwiceArea!=TwiceArea || Fresh.Points!=Points ||
            Work.Width()<72 || Work.Width()>120 || Work.Height()<108 || Work.Height()>180) return 0;
        return std::abs(TwiceArea)*(Work.Width()-24)*(Work.Height()-24)/
            (2*(Patch::Columns-1)*(Patch::Rows-1));
    }

    bool Inside(Knot P) const
    {
        if (!Simple() || !P.Valid()) return false;
        int Turns=0;
        for (int I=0;I<Count;++I)
        {
            const auto A=Points[I],B=Points[(I+1)%Count];
            if (Knot::On(A,B,P)) return false;
            const int Side=Knot::Side(A,B,P);
            if (A.Y<=P.Y && B.Y>P.Y && Side>0) ++Turns;
            if (A.Y>P.Y && B.Y<=P.Y && Side<0) --Turns;
        }
        return Turns!=0;
    }

    // Both ends are interior except for the first departure from the
    // tie-in hole. Reject a jump across an inlet or along an edge.
    bool Clear(Knot A,Knot B) const
    {
        if (A==B || !Inside(B) || (A!=Points[0] && !Inside(A))) return false;
        for (int I=0;I<Count;++I)
        {
            const auto C=Points[I],D=Points[(I+1)%Count];
            if (A==C || A==D)
            {
                const auto Other=A==C ? D : C;
                if (Knot::On(A,Other,B) || Knot::On(A,B,Other)) return false;
            }
            else if (Knot::Touch(A,B,C,D)) return false;
        }
        return true;
    }
};

// Lay parallel runs just inside the outline. Try both ends and both
// starting sides. Choose the shortest continuous path that fits the
// existing holes. No floats across holes in a concave silhouette, no
// cut to the blank and no extra uncounted thread between runs.
template<class Patch>
std::optional<Patch> Lace(const Patch& Work,bool Along,bool Accent)
{
    const auto Rim=Outline::Inspect(Work);
    if (!Rim.Simple()) return {};
    const int Rows=Along ? Patch::Columns : Patch::Rows;
    const int Cells=Along ? Patch::Rows : Patch::Columns;
    auto Grid=[&](int I,int J){return Along ? Knot{I,J} : Knot{J,I};};
    std::optional<Patch> Best;
    double Shortest=0.;
    for (int Order=0;Order<4;++Order)
    {
        auto Trial=Work;
        Knot Last=Rim.Points[0];
        double Run=0.;
        bool Back=(Order&1)!=0,Valid=true;
        int Spans=0;
        auto Add=[&](Knot P)
        {
            if (!Rim.Clear(Last,P)) return false;
            // The entry stroke can meet another span in a long or
            // pointed shape. Reserve a clean route for the entire fill.
            for (int I=Work.Count;I<Trial.Count;++I)
            {
                const int A=Trial.Path[I-1],B=Trial.Path[I];
                const Knot From{A%Patch::Columns,A/Patch::Columns},To{B%Patch::Columns,B/Patch::Columns};
                if (I==Trial.Count-1)
                {
                    if (Knot::On(From,To,P) || Knot::On(To,P,From)) return false;
                }
                else if (Knot::Touch(From,To,Last,P)) return false;
            }
            const int Pin=P.X+P.Y*Patch::Columns;
            const auto A=Trial.At(Trial.Path[Trial.Count-1]),B=Trial.At(Pin);
            if (!Trial.Stitch(Pin,Accent)) return false;
            Run+=std::hypot(B.X-A.X,B.Y-A.Y);
            Last=P;
            return true;
        };
        for (int N=0;N<Rows && Valid;++N)
        {
            const int I=Order>=2 ? Rows-1-N : N;
            int First=-1,End=-1;
            for (int J=0;J<Cells;++J)
            {
                if (!Rim.Inside(Grid(I,J))) continue;
                if (First<0) First=J;
                End=J;
            }
            if (First<0) continue;
            if (Back) std::swap(First,End);
            Valid=Add(Grid(I,First));
            if (Valid && End!=First)
            {
                Valid=Add(Grid(I,End));
                ++Spans;
            }
            Back=!Back;
        }
        if (!Valid || !Spans || (Best && Run>=Shortest)) continue;
        Best=Trial;
        Shortest=Run;
    }
    return Best;
}
}
