#pragma once

#include <array>
#include <cmath>
#include <span>

namespace Ingenuity
{
// All axes use the same positive rotation convention. Driver and Driven are
// tooth counts or pitch diameters in mm for a belt. Only a clutch can open.
enum class Coupling { Shaft, Gear, Chain, OpenBelt, CrossedBelt, Clutch };

struct ShaftSpec
{
    unsigned Id;
    double InertiaKgM2;
};

struct ShaftLink
{
    unsigned From, To;
    Coupling Kind;
    unsigned Driver=1, Driven=1;
    double Efficiency=1.;
    bool Engaged=true;
};

struct ShaftLoad
{
    unsigned Id;
    double Nm; // positive magnitude, always resists the local motion
};

struct TransmissionWork
{
    bool Valid=false;
    double InputNm=0., InputJ=0., UsefulJ=0., LossJ=0.;
};

// One rigid drive tree, first shaft is the source. Build on a topology change,
// never during the solver step. Reconfigure only at rest after braking stored
// kinetic energy. Open branches are parked. No slip, backdrive or clutch impact.
class Transmission
{
    struct Path
    {
        unsigned Id=0;
        double Scale=0., Efficiency=0.;
        bool Connected=false;
    };

    static constexpr unsigned Capacity=16;
    std::array<Path,Capacity> Paths{};
    unsigned Count=0;
    double Total=0.;
    bool Ready=false;

    constexpr unsigned Index(unsigned Id) const
    {
        for (unsigned I=0; I<Count; ++I)
            if (Paths[I].Id==Id) return I;
        return Count;
    }

    static constexpr double Magnitude(double X) { return X<0. ? -X : X; }

public:
    constexpr Transmission(std::span<const ShaftSpec> Shafts, std::span<const ShaftLink> Edges)
    {
        if (Shafts.empty() || Shafts.size()>Capacity || Edges.size()!=Shafts.size()-1) return;
        for (unsigned I=0; I<Shafts.size(); ++I)
        {
            const auto& S=Shafts[I];
            if (!S.Id || Index(S.Id)!=Count || !(S.InertiaKgM2>=0. && S.InertiaKgM2<=1.e5)) return;
            Paths[I].Id=S.Id;
            ++Count;
        }
        Paths[0]={Shafts[0].Id,1.,1.,true};
        std::array<unsigned,Capacity> Parent{};
        std::array<unsigned,Capacity> Incoming{};
        for (unsigned I=0; I<Edges.size(); ++I)
        {
            const auto& E=Edges[I];
            const unsigned A=Index(E.From), B=Index(E.To);
            if (A==Count || B==Count || A==B || !B || Incoming[B]) return;
            if (!(E.Efficiency>0. && E.Efficiency<=1.) || (!E.Engaged && E.Kind!=Coupling::Clutch)) return;
            if (E.Driver<1 || E.Driver>10000 || E.Driven<1 || E.Driven>10000) return;
            switch (E.Kind)
            {
            case Coupling::Shaft: case Coupling::Clutch:
                if (E.Driver!=1 || E.Driven!=1) return;
                break;
            case Coupling::Gear: case Coupling::Chain:
                if (E.Driver<3 || E.Driven<3) return;
                break;
            case Coupling::OpenBelt: case Coupling::CrossedBelt: break;
            default: return;
            }
            Parent[B]=A;
            Incoming[B]=I+1;
        }
        // Resolve even parked subtrees so an open clutch cannot hide a loop.
        unsigned Remaining=Count-1;
        while (Remaining)
        {
            const unsigned Previous=Remaining;
            for (unsigned I=1; I<Count; ++I)
            {
                const auto& A=Paths[Parent[I]];
                auto& B=Paths[I];
                if (B.Scale!=0. || A.Scale==0.) continue;
                const auto& E=Edges[Incoming[I]-1];
                const bool Reverse=E.Kind==Coupling::Gear || E.Kind==Coupling::CrossedBelt;
                B.Scale=(Reverse ? -A.Scale : A.Scale)*E.Driver/E.Driven;
                B.Efficiency=A.Efficiency*E.Efficiency;
                B.Connected=A.Connected && E.Engaged;
                if (Magnitude(B.Scale)<1./1024. || Magnitude(B.Scale)>1024. || B.Efficiency<1.e-6) return;
                --Remaining;
            }
            if (Remaining==Previous) return; // cyclic or disconnected
        }
        for (unsigned I=0; I<Count; ++I)
            if (Paths[I].Connected) Total+=Shafts[I].InertiaKgM2*Paths[I].Scale*Paths[I].Scale;
        Ready=Total>0.;
    }

    constexpr bool Valid() const { return Ready; }
    constexpr bool Connected(unsigned Id) const
    {
        const unsigned I=Index(Id);
        return Ready && I<Count && Paths[I].Connected;
    }
    constexpr double Ratio(unsigned Id) const
    {
        const unsigned I=Index(Id);
        return Ready && I<Count && Paths[I].Connected ? Paths[I].Scale : 0.;
    }
    constexpr double Efficiency(unsigned Id) const
    {
        const unsigned I=Index(Id);
        return Ready && I<Count && Paths[I].Connected ? Paths[I].Efficiency : 0.;
    }
    // Use signed travel relative to the engagement angle, or angular velocity.
    constexpr double Rotation(unsigned Id, double Input) const { return Ratio(Id)*Input; }
    constexpr double Inertia() const { return Ready ? Total : 0.; }
    constexpr double ReflectedInertia(unsigned Id, double KgM2) const
    {
        const double R=Ratio(Id);
        return KgM2>=0. ? KgM2*R*R : 0.;
    }
    constexpr double ReflectedLoad(unsigned Id, double Nm) const
    {
        const double R=Magnitude(Ratio(Id));
        return R>0. && Nm>=0. ? Nm/((1./R)*Efficiency(Id)) : 0.;
    }

    // Audit all passive services against ONE actual shaft turn and the work
    // available after inertia and bearing drag. Reject unaffordable motion
    // as a unit. The caller owns angular integration and debits InputJ once.
    TransmissionWork Work(double TurnRad, double BudgetJ, std::span<const ShaftLoad> Loads) const
    {
        if (!Ready || Loads.size()>Capacity || !(Magnitude(TurnRad)<=1.e6 && BudgetJ>=0.) ||
            !std::isfinite(BudgetJ)) return {};
        TransmissionWork W;
        for (const auto& L : Loads)
        {
            if (!Connected(L.Id) || !(L.Nm>=0. && L.Nm<=1.e6)) return {};
            W.InputNm+=ReflectedLoad(L.Id,L.Nm);
            W.UsefulJ+=Magnitude(Rotation(L.Id,TurnRad))*L.Nm;
        }
        W.InputJ=W.InputNm*Magnitude(TurnRad);
        if (W.InputJ<W.UsefulJ) W.InputJ=W.UsefulJ; // roundoff at unit efficiency
        if (W.InputJ>BudgetJ) return {};
        W.LossJ=W.InputJ-W.UsefulJ;
        W.Valid=true;
        return W;
    }
};

// Stable shaft IDs in the workbench definition. Split the existing 3 kg m²
// reflected inertia into rotor, flywheel and large gear. Payload inertia is
// present only while hoisting. Both winch ranges use the same aggregate 88%
// efficiency. Generator conversion losses are charged separately in RunDC.
enum : unsigned { RotorShaft=1, FlywheelShaft=2, GearShaft=3, DrumShaft=4, GeneratorShaft=5 };

namespace TransmissionDetail
{
constexpr Transmission Winch(bool Low)
{
    constexpr std::array Shafts={
        ShaftSpec{RotorShaft,1.75}, ShaftSpec{FlywheelShaft,1.}, ShaftSpec{GearShaft,2.25},
        ShaftSpec{DrumShaft,0.}, ShaftSpec{GeneratorShaft,0.}};
    const std::array Edges={
        ShaftLink{RotorShaft,FlywheelShaft,Coupling::Shaft},
        ShaftLink{RotorShaft,GearShaft,Coupling::Gear,8,24,.88},
        ShaftLink{GearShaft,DrumShaft,Low ? Coupling::Chain : Coupling::Shaft,Low ? 12u : 1u,Low ? 24u : 1u},
        ShaftLink{RotorShaft,GeneratorShaft,Coupling::Chain,12,12}};
    return Transmission(Shafts,Edges);
}
inline constexpr auto NormalRange=Winch(false);
inline constexpr auto LowRange=Winch(true);
static_assert(NormalRange.Valid());
static_assert(LowRange.Valid());
}

constexpr const Transmission& WinchTrain(bool Low)
{
    return Low ? TransmissionDetail::LowRange : TransmissionDetail::NormalRange;
}
}
