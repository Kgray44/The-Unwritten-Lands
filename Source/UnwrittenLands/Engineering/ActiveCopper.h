#pragma once
#include "Copper.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace Ingenuity::Forge::Copper
{
// Non-ideal series voltage source. Positive branch current goes from A
// to B into the positive post. A delivering source therefore reads <0 A.
struct Branch { int A=-1,B=-1; double Ohms=0.; };
inline bool FiniteValue(double V)
{
    constexpr auto Mask=0x7ff0000000000000ull;
    return (std::bit_cast<std::uint64_t>(V)&Mask)!=Mask;
}

// 32 devices, 24 leads. A winding or cell replaces a device branch.
// Factor only on connectivity/resistance edits. All islands float.
struct NetworkDC
{
    static constexpr int Pins=64,Branches=56;
    using Sources=std::array<double,Branches>;
    struct Sample
    {
        std::array<double,Pins> V{};
        Sources A{};
        double HeatW=0.,SupplyW=0.;
    };
    int Count=0,Nodes=0;
    std::array<Branch,Branches> Links{};
    std::array<int,Pins> Island{};
    // Lower Cholesky triangle. No artificial chassis return path.
    std::array<double,Pins*(Pins+1)/2> Lower{};
    static int At(int I,int J) {return I*(I+1)/2+J;}
    bool Build(int Terminals,std::span<const Branch> Edges)
    {
        Count=Nodes=0;
        if (Terminals<1 || Terminals>Pins || Edges.size()>Branches) return false;
        Lower.fill(0.);
        for (int I=0;I<Terminals;++I) Island[I]=I;
        for (const auto& E:Edges)
        {
            if (E.A<0 || E.A>=Terminals || E.B<0 || E.B>=Terminals || E.A==E.B ||
                !FiniteValue(E.Ohms) || E.Ohms<1.e-6 || E.Ohms>1.e6) return false;
            const int A=Island[E.A],B=Island[E.B];
            if (A!=B) for (int I=0;I<Terminals;++I)
                if (Island[I]==std::max(A,B)) Island[I]=std::min(A,B);
        }
        for (int I=0;I<Terminals;++I) if (Island[I]==I) Lower[At(I,I)]=1.;
        for (const auto& E:Edges)
        {
            const double G=1./E.Ohms;
            const bool A=Island[E.A]!=E.A,B=Island[E.B]!=E.B;
            if (A) Lower[At(E.A,E.A)]+=G;
            if (B) Lower[At(E.B,E.B)]+=G;
            if (A && B) Lower[At(std::max(E.A,E.B),std::min(E.A,E.B))]-=G;
        }
        for (int I=0;I<Terminals;++I) for (int J=0;J<=I;++J)
        {
            double D=Lower[At(I,J)];
            for (int K=0;K<J;++K) D-=Lower[At(I,K)]*Lower[At(J,K)];
            if (!FiniteValue(D) || (I==J && D<=1.e-11)) return false;
            Lower[At(I,J)]=I==J ? std::sqrt(D) : D/Lower[At(J,J)];
        }
        Nodes=Terminals;
        Count=int(Edges.size());
        std::copy(Edges.begin(),Edges.end(),Links.begin());
        return true;
    }
    std::optional<double> Probe(const Sample& S,int Red,int Black) const
    {
        if (Red<0 || Red>=Nodes || Black<0 || Black>=Nodes ||
            Island[Red]!=Island[Black]) return {};
        const double V=S.V[Red]-S.V[Black];
        if (!FiniteValue(V)) return {};
        return V;
    }
    bool Solve(const Sources& Emf,Sample& Out) const
    {
        if (!Nodes) return false;
        Sample S;
        for (int I=0;I<Count;++I)
        {
            if (!FiniteValue(Emf[I]) || std::abs(Emf[I])>1.e5) return false;
            const auto& E=Links[I];
            const double G=Emf[I]/E.Ohms;
            if (Island[E.A]!=E.A) S.V[E.A]+=G;
            if (Island[E.B]!=E.B) S.V[E.B]-=G;
        }
        for (int I=0;I<Nodes;++I)
        {
            for (int J=0;J<I;++J) S.V[I]-=Lower[At(I,J)]*S.V[J];
            S.V[I]/=Lower[At(I,I)];
        }
        for (int I=Nodes-1;I>=0;--I)
        {
            for (int J=I+1;J<Nodes;++J) S.V[I]-=Lower[At(J,I)]*S.V[J];
            S.V[I]/=Lower[At(I,I)];
        }
        std::array<double,Pins> Net{};
        double Peak=0.;
        for (int I=0;I<Count;++I)
        {
            const auto& E=Links[I];
            const double A=(S.V[E.A]-S.V[E.B]-Emf[I])/E.Ohms;
            if (!FiniteValue(A)) return false;
            Net[E.A]+=A; Net[E.B]-=A;
            Peak=std::max(Peak,std::abs(A));
            S.A[I]=A;
            S.HeatW+=E.Ohms*A*A;
            S.SupplyW-=Emf[I]*A;
        }
        for (const auto A:Net) if (std::abs(A)>1.e-7*(1.+Peak)) return false;
        if (std::abs(S.SupplyW-S.HeatW)>1.e-7*(1.+S.HeatW)) return false;
        Out=S;
        return true;
    }
};
}
