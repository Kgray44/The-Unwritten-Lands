#pragma once
#include "../Keystone/Measurements.h"

// Exact offsets in the local frame of a single presentation datum.
// No display text, new record, cut, stock request or hidden floor adjustment.
namespace Architect::Ruler
{
enum class Action : std::uint8_t { Pin, Release, Next, Less, More, Previous, Preview };
enum class Field : std::uint8_t { Along, Across, Turn, Step };
constexpr Keystone::Microns Limit=2'000'000;
constexpr Keystone::Microns Distance(unsigned Index,bool Imperial)
{
    if (Index>3) return 0;
    if (Imperial) return Index==0 ? Keystone::Inch/8 : Index==1 ? Keystone::Inch/4 :
        Index==2 ? Keystone::Inch : 4*Keystone::Inch;
    return Index==0 ? 100 : Index==1 ? 1'000 : Index==2 ? 10'000 : 100'000;
}
// A fixed decimal point or eighths of an inch. Editing is separate from
// the proposal. Do not round a mixed-unit offset when opening the dial.
struct Number
{
    bool Open=false,Inches=false,Negative=false;
    unsigned Cursor=0;
    Keystone::Microns Ticks=0;
    constexpr bool operator==(const Number&) const=default;
    constexpr unsigned Last() const {return Inches ? 3 : 7;}
    constexpr Keystone::Microns Quantum() const {return Inches ? Keystone::Inch/8 : 1;}
    constexpr bool Representable() const
    {
        // The dial can temporarily exceed the 2m placement limit while
        // editing, but must never admit malformed or overflowing storage.
        return Ticks>=0 && Ticks<=(Inches ? 799 : 9'999'999);
    }
    constexpr Keystone::Microns Place(unsigned At) const
    {
        if (!At || At>Last()) return 0;
        if (Inches) return At==3 ? 1 : At==2 ? 8 : 80;
        Keystone::Microns Unit=1;
        for (unsigned I=At;I<7;++I) Unit*=10;
        return Unit;
    }
    constexpr int Base(unsigned At) const {return Inches && At==3 ? 8 : 10;}
    constexpr int Digit(unsigned At) const
    {
        const auto Unit=Place(At);
        return Unit && Representable() ? int(Ticks/Unit%Base(At)) : 0;
    }
    constexpr Keystone::Microns Value() const
    {
        return Representable() ? (Negative ? -Ticks : Ticks)*Quantum() : 0;
    }
    constexpr bool Within() const
    {
        return Open && Cursor<=Last() && Representable() && Ticks<=Limit/Quantum();
    }
    constexpr bool Begin(Keystone::Microns From,bool Imperial)
    {
        if (Open || From< -Limit || From>Limit) return false;
        Open=true;
        Inches=Imperial && From%(Keystone::Inch/8)==0;
        Negative=From<0;
        Cursor=Inches ? 2 : 4;
        Ticks=(Negative ? -From : From)/Quantum();
        return true;
    }
    constexpr bool Edit(Action A)
    {
        if (!Open || Cursor>Last() || !Representable()) return false;
        if (A==Action::Next || A==Action::Previous)
        {
            Cursor=(Cursor+(A==Action::Next ? 1 : Last()))%(Last()+1);
            return true;
        }
        if (A!=Action::More && A!=Action::Less) return false;
        if (!Cursor) Negative=!Negative;
        else
        {
            const auto Prior=Digit(Cursor);
            const auto Count=Base(Cursor);
            const auto Next=(Prior+Count+(A==Action::More ? 1 : -1))%Count;
            Ticks+=(Next-Prior)*Place(Cursor);
        }
        return true;
    }
};

struct Position
{
    Number Entry;
    constexpr bool Axis() const {return Focus==Field::Along || Focus==Field::Across;}
    Keystone::Microns Along=0,Across=0;
    Field Focus=Field::Along;
    unsigned Step=2;
    bool Active=false;
    constexpr bool operator==(const Position&) const=default;
    constexpr bool Offset(int Sign,bool Imperial)
    {
        if (!Active || Entry.Open || Step>3 || (Sign!=1 && Sign!=-1) ||
            (Focus!=Field::Along && Focus!=Field::Across)) return false;
        auto& Current=Focus==Field::Along ? Along : Across;
        if (Current< -Limit || Current>Limit) return false;
        const auto Next=Current+Sign*Distance(Step,Imperial);
        if (Next< -Limit || Next>Limit) return false;
        Current=Next;
        return true;
    }
};

template<class Kind> constexpr bool Loose(Kind K)
{
    return K==Kind::Lantern || K==Kind::Table || K==Kind::Kettle || K==Kind::Mat || K==Kind::Chair ||
        K==Kind::Shelf || K==Kind::Bench || K==Kind::Vase || K==Kind::Bed;
}
constexpr bool Verify()
{
    Number N;
    if (!N.Begin(-3175,true) || !N.Inches || !N.Within() || !N.Edit(Action::Next) ||
        !N.Edit(Action::More) || N.Value()!=-6350 || N.Digit(3)!=2) return false;
    N={};
    if (!N.Begin(1,true) || N.Inches || N.Value()!=1 || N.Digit(7)!=1) return false;
    if (!N.Edit(Action::Previous) || !N.Edit(Action::Less) || N.Value()!=90001) return false;
    Position P;
    if (P.Offset(1,false)) return false;
    P.Active=true;
    P.Step=0;
    if (!P.Offset(-1,true) || !P.Offset(1,false) || P.Along!=-3075) return false;
    if (!P.Offset(1,true) || !P.Offset(-1,false) || P.Along!=0) return false;
    P.Focus=Field::Across;
    P.Across=Limit;
    return !P.Offset(1,false) && P.Across==Limit && P.Offset(-1,true) && P.Across==Limit-3175;
}
static_assert(Keystone::Inch%8==0 && Verify());
}
