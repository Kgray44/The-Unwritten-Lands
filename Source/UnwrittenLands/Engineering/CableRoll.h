#pragma once
#include "CableStock.h"
#include "Strand.h"
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

namespace Ingenuity::Forge::Cable
{
// The host resolves each actual support by identity, revision and pose
// in a common local cm frame. The roll cannot create a peg from a sample.
struct Support
{
    std::uint64_t Id=0,Revision=0;
    Flex::Point At{};
    bool operator==(const Support&) const=default;
};

struct Run
{
    static constexpr int Links=24;
    Recipe Stock{};
    Support A{},B{};
    double LengthCm=0.;
    Flex::Span<Links> Jacket{};
};

// One serialized owner per physical roll. Current validates a live support,
// Clear sweeps a capsule including the jacket against terrain and solids,
// Install publishes the whole cut once or leaves the host unchanged. The
// owner keeps the resulting strand and its ongoing contact simulation.
struct Roll final
{
    using Ticket=std::uint64_t;
    static constexpr double MaxSpanCm=1200.,MaxStrideCm=50.;
    explicit Roll(const Recipe& Spec,double LengthCm):Stock(Spec)
    {
        if (Stock.Valid() && Flex::ContactDetail::FiniteCm(Stock.RadiusCm()) &&
            Stock.RadiusCm()>0. && Flex::ContactDetail::FiniteCm(LengthCm) && LengthCm>0.)
            Balance=LengthCm;
    }
    Roll(const Roll&)=delete;
    Roll& operator=(const Roll&)=delete;
    double PaidCm() const {return Count ? Path[Count-1].Distance : 0.;}
    double RemainingCm() const {return Balance-PaidCm();}

    template<class Owner>
    bool Begin(Ticket Key,Support A,Owner& Host)
    {
        if (Busy || Count || Key<=Last || Balance<=2.*Stock.RadiusCm() || !Valid(A)) return false;
        Guard Lock(Busy);
        if (!Host.Current(A)) return false;
        Last=Key;
        Bound=std::addressof(Host);
        Start=A;
        Path[0]={A.At,0.};
        Count=1;
        return true;
    }
    template<class Owner>
    bool Walk(Ticket Key,Flex::Point At,Owner& Host)
    {
        if (!Owns(Key,std::addressof(Host))) return false;
        Guard Lock(Busy);
        if (!Host.Current(Start)) return false;
        const auto& Tail=Path[Count-1];
        if (Tail.At==At) return true;
        if (!Extend(At,Host)) return false;
        ++Count;
        return true;
    }
    bool Cancel(Ticket Key)
    {
        if (Busy || !Count || Key!=Last) return false;
        Count=0;
        Bound=nullptr;
        return true;
    }
    template<class Owner>
    bool Finish(Ticket Key,Support B,Owner& Host)
    {
        if (!Owns(Key,std::addressof(Host)) || !Valid(B) || Start.Id==B.Id ||
            (B.At-Start.At).Size()<=2.*Stock.RadiusCm()) return false;
        Guard Lock(Busy);
        if (!Host.Current(Start) || !Host.Current(B)) return false;
        auto N=Count;
        if (Path[N-1].At!=B.At)
        {
            if (!Extend(B.At,Host)) return false;
            ++N; // stage the final reach without changing the reservation
        }
        const double Radius=Stock.RadiusCm();
        for (std::size_t I=1;I<N;++I)
            if (!Host.Clear(Path[I-1].At,Path[I].At,Radius)) return false;
        const double Length=Path[N-1].Distance;
        Run Cut{Stock,Start,B,Length,{}};
        if (!Seed(Cut,N)) return false;
        const auto& P=Cut.Jacket.Nodes;
        for (int I=1;I<=Run::Links;++I)
            if (!Flex::ContactDetail::FiniteCm(P[I]) || !Host.Clear(P[I-1],P[I],Radius)) return false;
        if (!Host.Current(Start) || !Host.Current(B) || !Host.Install(Key,std::as_const(Cut))) return false;
        Balance-=Length;
        Count=0;
        Bound=nullptr;
        return true;
    }
private:
    struct Guard
    {
        bool& Flag;
        explicit Guard(bool& Value):Flag(Value) {Flag=true;}
        ~Guard() {Flag=false;}
    };
    struct Sample {Flex::Point At; double Distance;};
    std::array<Sample,512> Path{};
    std::size_t Count=0;
    Recipe Stock;
    double Balance=0.;
    Ticket Last=0;
    Support Start{};
    const void* Bound=nullptr;
    bool Busy=false;
    static bool Valid(const Support& S)
    {
        return S.Id && S.Revision && Flex::ContactDetail::FiniteCm(S.At);
    }
    bool Owns(Ticket Key,const void* Owner) const
    {
        return !Busy && Count && Key==Last && Owner==Bound;
    }
    template<class Owner>
    bool Extend(Flex::Point At,Owner& Host)
    {
        if (Count==Path.size() || !Flex::ContactDetail::FiniteCm(At)) return false;
        const auto& Tail=Path[Count-1];
        const double Stride=(At-Tail.At).Size();
        const double Total=Tail.Distance+Stride;
        if (Stride>MaxStrideCm || Total<=Tail.Distance || Total>MaxSpanCm || Total>Balance ||
            Balance-Total>=Balance || !Host.Clear(Tail.At,At,Stock.RadiusCm())) return false;
        Path[Count]={At,Total};
        return true;
    }

    bool Seed(Run& Cut,std::size_t N) const
    {
        auto& Body=Cut.Jacket;
        if (!Body.Advance(0.,Cut.A.At,Cut.B.At,Cut.LengthCm)) return false;
        // Preserve the walked curve, including bends around real obstacles.
        // The initial gravity bow is never published. Only A and B are fixed.
        const double Pitch=Cut.LengthCm/Run::Links;
        std::size_t I=1;
        for (int J=1;J<Run::Links;++J)
        {
            const double Wanted=Pitch*J;
            while (I+1<N && Path[I].Distance<Wanted) ++I;
            const auto& A=Path[I-1];
            const auto& B=Path[I];
            Body.Nodes[J]=A.At+(B.At-A.At)*((Wanted-A.Distance)/(B.Distance-A.Distance));
        }
        // Arc resampling can shorten a link across a corner. Reuse the
        // strand's own distance constraints, never change paid length.
        for (int Pass=0;Pass<3;++Pass)
        {
            Body.RefitAfterContact();
            bool Fitted=true;
            for (int J=1;J<=Run::Links;++J)
                Fitted&=std::abs((Body.Nodes[J]-Body.Nodes[J-1]).Size()-Pitch)<=1.e-5;
            if (Fitted) return true;
        }
        return false;
    }
};
}
