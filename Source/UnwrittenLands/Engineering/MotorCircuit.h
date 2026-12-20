#pragma once
#include "Forge.h"
#include "StorageDC.h"
#include <memory>

namespace Ingenuity::Forge
{
// Linear, quasi-steady permanent-magnet machines. Cache voltage basis
// responses only at contact changes, never the factorization workspace.
struct MotorCircuit
{
    using DC=Copper::NetworkDC;
    static constexpr double K=1.2,Ohms=8.;
    int Rotor=-1,Gen=-1,Cell=-1;
    using Pack=Copper::PackDC;
    // Pack-only allocations. Disconnected generator (reverse blocking),
    // pack (cutout), or both. The branch order always starts with leads.
    std::shared_ptr<const MotorCircuit> Open[3];
    std::shared_ptr<const DC::Sample> Fixed;
    std::array<int,MaxParts> Device{};
    std::array<int,DC::Pins> Island{};
    DC::Sample Hand{},Shaft{};
    double Emf=0.,Transmission=1.;
    bool Build(const Layout& L,double Ratio,double Eff,bool Plugged,int Cut=0)
    {
        if ((Cell<0 && (Rotor<0 || Gen<0)) || (Gen>=0 && !Ratio) || !(Eff>0.)) return false;
        if (!Cut && Cell>=0)
        {
            for (int I=1;I<=3;++I)
            {
                auto Variant=std::make_shared<MotorCircuit>();
                Variant->Gen=Gen; Variant->Rotor=Rotor; Variant->Cell=Cell;
                if (!Variant->Build(L,Ratio,Eff,Plugged,I)) return false;
                Open[I-1]=Variant;
            }
        }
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
            if (I==Gen && Plugged && !(Cut&1)) R=Copper::ArmatureOhm;
            else if (I==Cell && !(Cut&2)) R=Pack::Ohms;
            else if (I==Rotor) R=Ohms;
            else if (P.Type==Kind::Lamp) R=Copper::LampOhm;
            else if (P.Conducting()) R=Copper::SwitchOhm;
            if (!R) continue;
            Device[I]=N;
            E[N++]={2*I,2*I+1,R};
        }
        if (!Net.Build(2*L.Count,std::span<const Copper::Branch>(E.data(),N))) return false;
        Island=Net.Island;
        Emf=Copper::EmfPerRadS*Ratio;
        Transmission=.8*Eff;
        DC::Sources Source{};
        if (Gen>=0 && Device[Gen]>=0)
        {
            Source[Device[Gen]]=Emf;
            if (!Net.Solve(Source,Hand)) return false;
            Source[Device[Gen]]=0.;
        }
        if (Rotor>=0)
        {
            Source[Device[Rotor]]=K;
            if (!Net.Solve(Source,Shaft)) return false;
            Source[Device[Rotor]]=0.;
        }
        if (Cell>=0 && Device[Cell]>=0)
        {
            Source[Device[Cell]]=Pack::Volts;
            auto Bias=std::make_shared<DC::Sample>();
            if (!Net.Solve(Source,*Bias)) return false;
            Fixed=Bias;
        }
        return true;
    }
    double Current(int Branch,double W,double M) const
    {
        if (Branch<0) return 0.;
        const double A=Hand.A[Branch]*W+Shaft.A[Branch]*M+(Fixed ? Fixed->A[Branch] : 0.);
        return std::abs(A)<1.e-10 ? 0. : A;
    }
    double InputA(double W,double M) const {return Gen<0 ? 0. : -Current(Device[Gen],W,M);}
    double MotorA(double W,double M) const {return Rotor<0 ? 0. : Current(Device[Rotor],W,M);}
    double CellA(double W,double M) const {return Cell<0 ? 0. : Current(Device[Cell],W,M);}
    const MotorCircuit& Mode(double W,double M,double Joules) const
    {
        if (Cell<0 || !Open[0] || !Open[1] || !Open[2]) return *this;
        const MotorCircuit* D=this;
        // A reversing gear train reverses the generator polarity. Check
        // reaction torque, so swapped leads deliver instead of back-driving.
        if (Emf*InputA(W,M)<0.) D=Open[0].get();
        const double A=D->CellA(W,M);
        if ((Joules<=0. && A<=0.) || (Joules>=Pack::CapacityJ && A>0.))
        {
            // Removing the pack may leave a viable dynamo-to-lamp path.
            D=Open[1].get();
            if (D->Emf*D->InputA(W,M)<0.) D=Open[2].get();
        }
        return *D;
    }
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
        return (Hand.V[Red]-Hand.V[Black])*W+(Shaft.V[Red]-Shaft.V[Black])*M+
            (Fixed ? Fixed->V[Red]-Fixed->V[Black] : 0.);
    }
};
}
