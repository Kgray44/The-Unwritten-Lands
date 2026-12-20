#pragma once
#include "ActiveCopper.h"

namespace Ingenuity::Forge::Copper
{
// One constant-EMF cell pack and an optional positive-polarity dynamo.
// Pack energy and breaker latches belong to the host. Bits refer to
// original branch slots, so keep the order stable or remap on an edit.
struct PackDC
{
    static constexpr double Volts=12.,RatedAh=.25,RatedWh=Volts*RatedAh,CapacityJ=RatedWh*3600.;
    static constexpr double Ohms=.2,ChargeEfficiency=.9,ChargeA=4.,DischargeA=6.;
    double StoredJ=0.;
    std::uint64_t Tripped=0;
    double Wh() const {return StoredJ/3600.;}
    double Ah() const {return Wh()/Volts;}
    bool operator==(const PackDC&) const=default;
};

struct BreakerDC {int Edge; double LimitA;};

struct ReceiptDC
{
    PackDC After{};
    // Amps follow Branch A -> B. Positive pack current charges the pack.
    // Joules includes every resistor, including lamps. Do not book lamp
    // work again when adding ResistiveJ to a system ledger.
    NetworkDC::Sources Amps{},Joules{};
    double Seconds=0.,ShaftJ=0.,StoredChangeJ=0.,ResistiveJ=0.,ConversionJ=0.,ChargeLossJ=0.;
    double BalanceJ() const {return ShaftJ-StoredChangeJ-ResistiveJ-ConversionJ-ChargeLossJ;}
};

// All ordinary loads, protection contacts and leads use the shared
// NetworkDC model. A closed switch contributes its real contact resistance.
// An open switch is absent, never a large or nearly infinite resistance.
class StorageDC
{
    using Mask=std::uint64_t;
    static constexpr double GeneratorEfficiency=.8;
    static constexpr Mask Bit(int I) {return Mask{1}<<I;}
    NetworkDC Net;
    std::array<Branch,NetworkDC::Branches> Edges{};
    std::array<int,NetworkDC::Branches> Order{};
    std::array<BreakerDC,4> Fuses{};
    int Count=0,Pins=0,Cell=-1,Generator=-1,Protected=0;
    Mask AllowedTrips=0,Excluded=~Mask{0};

    // Only contact changes require refactorization. Return currents in
    // the original order, including exact zero for every isolated edge.
    bool Currents(Mask Open,double Emf,NetworkDC::Sources& Amps)
    {
        if (Excluded!=Open)
        {
            Excluded=~Mask{0};
            std::array<Branch,NetworkDC::Branches> Closed{};
            int N=0;
            for (int I=0;I<Count;++I) if (!(Open&Bit(I)))
            {
                Order[N]=I;
                Closed[N++]=Edges[I];
            }
            if (!Net.Build(Pins,std::span<const Branch>(Closed.data(),N))) return false;
            Excluded=Open;
        }
        NetworkDC::Sources Source{};
        for (int I=0;I<Net.Count;++I)
            Source[I]=Order[I]==Cell ? PackDC::Volts : Order[I]==Generator ? Emf : 0.;
        NetworkDC::Sample Sample;
        if (!Net.Solve(Source,Sample)) return false;
        Amps.fill(0.);
        for (int I=0;I<Net.Count;++I)
            if (std::abs(Sample.A[I])>1.e-10) Amps[Order[I]]=Sample.A[I];
        return true;
    }

public:
    // Two pins per device. Supply the pack and generator resistance edges
    // exactly once, positive post first. Fuse edges are ordinary branches.
    bool Build(int Terminals,std::span<const Branch> Circuit,int PackEdge,int GenEdge=-1,
               std::span<const BreakerDC> Breakers={})
    {
        Count=0;
        Excluded=~Mask{0};
        if (Terminals<2 || Terminals%2 || Breakers.size()>Fuses.size() ||
            !Net.Build(Terminals,Circuit)) return false;
        auto Source=[&](int I,double Ohms)
        {
            return I>=0 && I<Net.Count && Circuit[I].A%2==0 &&
                Circuit[I].B==Circuit[I].A+1 && Circuit[I].Ohms==Ohms;
        };
        if (!Source(PackEdge,PackDC::Ohms) ||
            (GenEdge!=-1 && (!Source(GenEdge,ArmatureOhm) || Circuit[GenEdge].A==Circuit[PackEdge].A)))
            return false;
        Mask Allowed=Bit(PackEdge);
        if (GenEdge>=0) Allowed|=Bit(GenEdge);
        for (const auto& F:Breakers)
        {
            if (F.Edge<0 || F.Edge>=Net.Count || (Allowed&Bit(F.Edge)) ||
                !FiniteValue(F.LimitA) || F.LimitA<=0. || F.LimitA>1000.) return false;
            Allowed|=Bit(F.Edge);
        }
        Count=Net.Count; Pins=Terminals; Cell=PackEdge; Generator=GenEdge;
        Edges=Net.Links;
        for (int I=0;I<Count;++I) Order[I]=I;
        Protected=int(Breakers.size());
        std::copy(Breakers.begin(),Breakers.end(),Fuses.begin());
        AllowedTrips=Allowed;
        Excluded=0;
        return true;
    }

    // Constant speed over an accepted interval. Debit ShaftJ and install
    // After atomically. Re-submit any remaining time after full or empty.
    // A failed proposal does not consume time, energy or a breaker latch.
    std::optional<ReceiptDC> Propose(PackDC Before,double Seconds,double GeneratorRadS,
                                     double AvailableShaftJ,Mask Open=0)
    {
        if (!Count || !FiniteValue(Seconds) || Seconds<=0. || Seconds>1. ||
            !FiniteValue(Before.StoredJ) || Before.StoredJ<0. || Before.StoredJ>PackDC::CapacityJ ||
            !FiniteValue(GeneratorRadS) || GeneratorRadS<0. || GeneratorRadS>120. ||
            (Generator<0 && GeneratorRadS!=0.) || !FiniteValue(AvailableShaftJ) || AvailableShaftJ<0. ||
            (Before.Tripped&~AllowedTrips) || (Open>>Count)) return {};

        ReceiptDC R;
        R.After=Before;
        const double Emf=EmfPerRadS*GeneratorRadS;
        // An exhausted pack at rest cannot energize a resistive network.
        // Keep breaker latches and the last factorization without trying
        // a speculative discharge and disconnecting the cell every tick.
        if (Before.StoredJ==0. && Emf==0.) {R.Seconds=Seconds; return R;}
        if (Generator>=0 && !Emf) Open|=Bit(Generator);
        // At most four branch trips, two source trips and a final solve.
        // Downstream breakers clear first. Ignore speculative fault work.
        for (int Pass=0;Pass<=Protected+2;++Pass)
        {
            Mask Cut=Open|R.After.Tripped;
            if (!Currents(Cut,Emf,R.Amps)) return {};
            // Disconnect an empty pack before testing reverse current.
            // A sub-12 V generator can still light a lamp on its own.
            if (Before.StoredJ==0. && R.Amps[Cell]<0.)
            {
                Cut|=Bit(Cell);
                if (!Currents(Cut,Emf,R.Amps)) return {};
            }
            // Ideal reverse cutout prevents back-driving the generator.
            if (Generator>=0 && R.Amps[Generator]>0.)
            {
                Cut|=Bit(Generator);
                if (!Currents(Cut,Emf,R.Amps)) return {};
            }
            if (Before.StoredJ==PackDC::CapacityJ && R.Amps[Cell]>0.)
                if (!Currents(Cut|Bit(Cell),Emf,R.Amps)) return {};

            Mask Trip=0;
            for (int I=0;I<Protected;++I)
            {
                const auto& F=Fuses[I];
                if (std::abs(R.Amps[F.Edge])>F.LimitA+1.e-9) Trip|=Bit(F.Edge);
            }
            const double A=R.Amps[Cell];
            const double GenA=Generator<0 ? 0. : -R.Amps[Generator];
            if (!Trip && (A>PackDC::ChargeA+1.e-9 || -A>PackDC::DischargeA+1.e-9))
                Trip|=Bit(Cell);
            if (!Trip && GenA>LimitA+1.e-9) Trip|=Bit(Generator);
            if (Trip) {R.After.Tripped|=Trip;continue;}

            const double StoredW=A*PackDC::Volts*(A>0. ? PackDC::ChargeEfficiency : 1.);
            const double Space=A>0. ? PackDC::CapacityJ-Before.StoredJ : Before.StoredJ;
            const bool End=StoredW!=0. && std::abs(StoredW)*Seconds>=Space;
            R.Seconds=End ? std::min(Seconds,Space/std::abs(StoredW)) : Seconds;
            if (!(R.Seconds>0. && R.Seconds<=Seconds)) return {};
            R.After.StoredJ=End ? (A>0. ? PackDC::CapacityJ : 0.) : Before.StoredJ+StoredW*R.Seconds;
            R.StoredChangeJ=R.After.StoredJ-Before.StoredJ;
            // A nonzero transfer must be representable in the pack ledger.
            if (StoredW!=0. && R.StoredChangeJ==0.) return {};
            R.ChargeLossJ=std::max(0.,A)*PackDC::Volts*(1.-PackDC::ChargeEfficiency)*R.Seconds;
            const double ElectricJ=GenA*Emf*R.Seconds;
            R.ShaftJ=ElectricJ/GeneratorEfficiency;
            R.ConversionJ=R.ShaftJ-ElectricJ;
            for (int I=0;I<Count;++I)
            {
                R.Joules[I]=R.Amps[I]*R.Amps[I]*Edges[I].Ohms*R.Seconds;
                R.ResistiveJ+=R.Joules[I];
            }
            if (R.After.StoredJ<0. || R.After.StoredJ>PackDC::CapacityJ ||
                R.ShaftJ<0. || R.ShaftJ>AvailableShaftJ || !FiniteValue(R.BalanceJ()) ||
                std::abs(R.BalanceJ())>1.e-8*(1.+R.ResistiveJ)) return {};
            return R;
        }
        return {};
    }
};
}
