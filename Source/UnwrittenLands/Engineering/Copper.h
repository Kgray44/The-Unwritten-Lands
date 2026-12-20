#pragma once
#include "CopperStock.h"

#include <array>
#include <bit>
#include <cstdint>
#include <span>

namespace Ingenuity::Forge::Copper
{
enum class Device { Other, Generator, Lamp, Open, Closed };
struct Lead
{
    int A, B; // terminal = 2 * part index + (0 for positive, 1 for negative)
    double LengthM;
    Grade Stock=Grade::Standard;
};

struct Circuit
{
    bool Valid=false, Trip=false;
    const char* Why="Invalid circuit";
    // At generator speed w in rad/s the electrical reaction torque is
    // -Drag*w in Nm. Drag*w*w is EMF times current, including the winding.
    // Light*w*w is lamp power. Their difference heats leads, contacts and
    // winding. Any upstream shaft conversion loss belongs to the drive.
    double Drag=0., Light=0., Amps=0.; // Amps * |speed| gives current magnitude
    std::array<double,32> Lamps{};
    // Signed in lead A to B order. Disconnected islands have no sample.
    std::array<bool,24> Metered{};
    std::array<double,24> LeadAmps{};
};

inline constexpr double EmfPerRadS=3., ArmatureOhm=.5, LampOhm=12., SwitchOhm=.02;
// Reference insulated copper wire at nominal room temperature. Effective
// metal area excludes the jacket. Retain the existing 0.02 ohm/m stock.
inline constexpr double RatedRadS=10., LimitA=6.;

// A floating two-terminal resistor network. Collapse junctions by star-mesh
// reduction, then recover terminal voltages in reverse order. No frame state,
// chassis ground or conductance to otherwise isolated parts. Rebuild on edit.
inline Circuit Solve(std::span<const Device> Devices, std::span<const Lead> Leads, int GeneratorIndex)
{
    auto Invalid=[](const char* Why) { Circuit Bad; Bad.Why=Why; return Bad; };
    if (Devices.size()>32 || Leads.size()>24 || GeneratorIndex<0 ||
        GeneratorIndex>=int(Devices.size()) || Devices[GeneratorIndex]!=Device::Generator)
        return Invalid("Check generator and capacity");

    // Store each unordered node pair exactly once. Multiple insulated
    // conductors across the same terminals share the potential difference.
    std::array<double,64*63/2> Pairs{};
    auto G=[&](int A,int B) -> double&
    {
        const int Hi=A>B ? A : B, Lo=A>B ? B : A;
        return Pairs[Hi*(Hi-1)/2+Lo]; // A and B are always distinct
    };
    const int Nodes=2*int(Devices.size());
    for (int I=0;I<Nodes;I+=2)
    {
        switch (Devices[I/2])
        {
            case Device::Lamp: G(I,I+1)=1./LampOhm; break;
            case Device::Closed: G(I,I+1)=1./SwitchOhm; break;
            case Device::Other: case Device::Open: case Device::Generator: break;
            default: return Invalid("Unknown device");
        }
    }
    for (const auto& L : Leads)
    {
        if (L.A<0 || L.A>=Nodes || L.B<0 || L.B>=Nodes || L.A==L.B ||
            Devices[L.A/2]==Device::Other || Devices[L.B/2]==Device::Other)
            return Invalid("Check lead terminals");
        // Reject nonfinite lengths even in fast-math game builds.
        constexpr std::uint64_t Exponent=0x7ff0000000000000ull;
        if ((std::bit_cast<std::uint64_t>(L.LengthM)&Exponent)==Exponent ||
            L.LengthM<.001 || L.LengthM>1000.)
            return Invalid("Check lead length");
        if (L.Stock>Grade::Heavy) return Invalid("Check conductor size");
        G(L.A,L.B)+=1./(OhmsPerM(L.Stock)*L.LengthM);
    }

    // Keep only this source's two rails and their reachable terminals.
    const int Plus=2*GeneratorIndex, Minus=Plus+1;
    std::array<int,64> Order{Plus,Minus};
    std::array<bool,64> Seen{};
    Seen[Plus]=Seen[Minus]=true;
    int Count=2;
    for (int I=0;I<Count;++I)
        for (int J=0;J<Nodes;++J)
            if (!Seen[J] && G(Order[I],J)>0.)
            {
                if (Devices[J/2]==Device::Generator) return Invalid("Separate the generators");
                Seen[J]=true;
                Order[Count++]=J;
            }

    // Eliminating K adds G(i,k)*G(j,k)/sum(G(k,*)) to each remaining pair.
    // Keep K's incident entries intact for the voltage reconstruction.
    for (int K=Count-1;K>=2;--K)
    {
        double Total=0.;
        for (int I=0;I<K;++I) Total+=G(Order[K],Order[I]);
        for (int I=0;I<K;++I)
        {
            const double Weight=G(Order[K],Order[I])/Total;
            if (Weight==0.) continue;
            for (int J=0;J<I;++J) G(Order[I],Order[J])+=Weight*G(Order[K],Order[J]);
        }
    }

    Circuit Out;
    Out.Valid=true;
    for (int I=0;I<int(Leads.size());++I)
        Out.Metered[I]=Seen[Leads[I].A] && Seen[Leads[I].B];
    const double Load=G(Plus,Minus);
    if (Load==0.) { Out.Why="Open circuit"; return Out; }
    const double Volts=EmfPerRadS/(1.+ArmatureOhm*Load);
    const double Current=Volts*Load;
    // A rating check at installation, before any work is taken from the shaft.
    if (Current*RatedRadS>LimitA+1.e-12)
    {
        Out.Trip=true;
        Out.Metered={};
        Out.Why="Over 6 A at rated speed";
        return Out;
    }
    Out.Amps=Current;
    Out.Drag=EmfPerRadS*Current;

    std::array<double,64> V{};
    V[Plus]=Volts; // reference is this generator's own negative terminal
    for (int K=2;K<Count;++K)
    {
        double Base=0., Total=0., Offset=0.;
        for (int I=0;I<K;++I)
        {
            const double Weight=G(Order[K],Order[I]);
            if (Weight==0.) continue;
            if (Total==0.) Base=V[Order[I]];
            Offset+=Weight*(V[Order[I]]-Base);
            Total+=Weight;
        }
        V[Order[K]]=Base+Offset/Total; // a dangling branch stays equipotential
    }
    for (int I=0;I<int(Leads.size());++I)
    {
        const auto& L=Leads[I];
        if (Out.Metered[I]) Out.LeadAmps[I]=(V[L.A]-V[L.B])/(OhmsPerM(L.Stock)*L.LengthM);
    }
    for (int I=0;I<Nodes;I+=2)
        if (Devices[I/2]==Device::Lamp && Seen[I])
        {
            const double Drop=V[I]-V[I+1];
            Out.Lamps[I/2]=Drop*Drop/LampOhm;
            Out.Light+=Out.Lamps[I/2];
        }
    Out.Why=Out.Light>0. ? "Supplying lamps" : "Resistive load";
    return Out;
}
}
