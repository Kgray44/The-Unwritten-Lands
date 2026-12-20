#pragma once
#include "Forge.h"
#include "ActiveCopper.h"

namespace Ingenuity::Forge
{
// Linear, quasi-steady permanent-magnet machines. Only the two voltage
// basis responses survive an edit, never the factorization workspace.
struct MotorCircuit
{
    using DC=Copper::NetworkDC;
    static constexpr double K=1.2,Ohms=8.;
    int Rotor=-1,Gen=-1;
    std::array<int,MaxParts> Device{};
    std::array<int,DC::Pins> Island{};
    DC::Sample Hand{},Shaft{};
    double Emf=0.,Transmission=1.;
    bool Build(const Layout& L,double Ratio,double Eff,bool Plugged)
    {
        if (Rotor<0 || Gen<0 || !Ratio || !(Eff>0.)) return false;
        DC Net;
        std::array<Copper::Branch,DC::Branches> E{};
        int N=0;
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            const int A=L.Index(W.A),B=L.Index(W.B);
            if (A<0 || B<0) return false;
            E[N++]={2*A+W.From,2*B+W.To,Copper::OhmsPerM(W.Stock)*L.LengthM(W)};
        }
        Device.fill(-1);
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            double R=0.;
            if (I==Gen && Plugged) R=Copper::ArmatureOhm;
            else if (I==Rotor) R=Ohms;
            else if (P.Type==Kind::Lamp) R=Copper::LampOhm;
            else if (P.Type==Kind::Switch && P.Closed) R=Copper::SwitchOhm;
            if (!R) continue;
            Device[I]=N;
            E[N++]={2*I,2*I+1,R};
        }
        if (!Net.Build(2*L.Count,std::span<const Copper::Branch>(E.data(),N))) return false;
        Island=Net.Island;
        Emf=Copper::EmfPerRadS*Ratio;
        Transmission=.8*Eff;
        DC::Sources Source{};
        if (Plugged) Source[Device[Gen]]=Emf;
        if (!Net.Solve(Source,Hand)) return false;
        if (Plugged) Source[Device[Gen]]=0.;
        Source[Device[Rotor]]=K;
        return Net.Solve(Source,Shaft);
    }
    double Current(int Branch,double W,double M) const
    {
        return Hand.A[Branch]*W+Shaft.A[Branch]*M;
    }
    double InputA(double W,double M) const {return Device[Gen]>=0 ? -Current(Device[Gen],W,M) : 0.;}
    double MotorA(double W,double M) const {return Current(Device[Rotor],W,M);}
    double Reaction(double W,double M) const
    {
        // A back-driven source dissipates reverse work in its brake.
        // Never credit that work to the hand or a store.
        return std::max(0.,Emf*InputA(W,M))/Transmission;
    }
    std::optional<double> Voltage(int Red,int Black,double W,double M) const
    {
        if (Red<0 || Red>=DC::Pins || Black<0 || Black>=DC::Pins ||
            Island[Red]!=Island[Black]) return {};
        return (Hand.V[Red]-Hand.V[Black])*W+(Shaft.V[Red]-Shaft.V[Black])*M;
    }
};
}
