#pragma once

#include "Distribution.h"
#include <array>
#include <optional>
#include <span>

namespace Ingenuity
{
// Six keyed terminals. The board can be rewired on the bench while the
// current circuit keeps running. Only a complete harness can replace it.
// The two supply studs accept two leads each, the four lamp studs one.
struct Switchboard
{
    enum : int { Feed=1, Return=2, AIn=3, AOut=4, BIn=5, BOut=6 };
    struct Lead { int From=0, To=0; };
private:
    std::array<Lead,4> Leads{};
    int Count=0;
    int Selected=0;

public:
    int Focus() const { return Selected; }
    std::span<const Lead> Cables() const { return {Leads.data(),std::size_t(Count)}; }
    bool Has(int A,int B) const
    {
        for (int I=0;I<Count;++I)
        {
            const auto& L=Leads[I];
            if ((A==L.From && B==L.To) || (A==L.To && B==L.From)) return true;
        }
        return false;
    }
    bool Free(int Pin) const
    {
        int Slots=Pin<=Return ? 2 : 1;
        for (int I=0;I<Count;++I)
            if (Leads[I].From==Pin || Leads[I].To==Pin) --Slots;
        return Slots>0;
    }
    bool Pick(int Pin)
    {
        if (Pin<Feed || Pin>BOut) return false;
        if (Selected==Pin) { Selected=0; return true; }
        if (Count>=4 || !Free(Pin)) return false;
        if (!Selected) { Selected=Pin; return true; }
        if (Has(Pin,Selected)) return false;
        const int A=std::min(Pin,Selected), B=std::max(Pin,Selected);
        if (!((A==Feed && (B==AIn || B==BIn || B==Return)) ||
              (A==Return && (B==AOut || B==BOut)) || (A==AOut && B==BIn))) return false;
        Leads[Count++]={A,B};
        Selected=0;
        return true;
    }
    void Undo()
    {
        if (Selected) Selected=0;
        else if (Count>0) Leads[--Count]={};
    }
    std::optional<Wiring> Resolve() const
    {
        if (Selected) return {};
        if (Count==0) return Wiring::Off;
        if (Count==1 && Has(Feed,Return)) return Wiring::Fault;
        if (!Has(Feed,AIn)) return {};
        if (Count==2 && Has(AOut,Return)) return Wiring::Single;
        if (Count==3 && Has(AOut,BIn) && Has(BOut,Return)) return Wiring::Series;
        if (Count==4 && Has(AOut,Return) && Has(Feed,BIn) && Has(BOut,Return)) return Wiring::Parallel;
        return {};
    }
    static Switchboard From(Wiring W)
    {
        Switchboard Draft;
        auto Join=[&](int A,int B) { Draft.Pick(A); Draft.Pick(B); };
        if (W==Wiring::Fault) Join(Feed,Return);
        else if (W!=Wiring::Off)
        {
            Join(Feed,AIn);
            Join(AOut,W==Wiring::Series ? BIn : Return);
            if (W==Wiring::Parallel) Join(Feed,BIn);
            if (W!=Wiring::Single) Join(BOut,Return);
        }
        return Draft;
    }
};
}
