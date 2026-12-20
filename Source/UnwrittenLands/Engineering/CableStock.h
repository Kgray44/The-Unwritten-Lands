#pragma once
#include "CopperStock.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace Ingenuity::Forge::Cable
{
// Numbers 1..Count follow their conductors through both ends. Edits are
// to loose stock only. Installing a run freezes the cross-section.
enum class Colour : std::uint8_t {Red,Blue,Green,Yellow,Black,White,Orange,Violet};
struct Core
{
    Colour Color=Colour::Red;
    Copper::Grade Gauge=Copper::Grade::Standard;
    bool operator==(const Core&) const=default;
};
struct Recipe
{
    std::uint8_t Count=2;
    std::array<Core,6> Cores{{{Colour::Red},{Colour::Blue}}};
    bool operator==(const Recipe&) const=default;

    bool Valid() const
    {
        if (Count<2 || Count>Cores.size()) return false;
        for (int I=0;I<Count;++I)
        {
            if (Cores[I].Color>Colour::Violet || Cores[I].Gauge>Copper::Grade::Heavy) return false;
            for (int J=0;J<I;++J) if (Cores[I].Color==Cores[J].Color) return false;
        }
        return true;
    }
    bool Set(int I,Core Next)
    {
        if (!Valid() || I<0 || I>=Count) return false;
        auto Candidate=*this;
        Candidate.Cores[I]=Next;
        if (!Candidate.Valid()) return false;
        *this=Candidate;
        return true;
    }
    bool Add(Core Next)
    {
        if (!Valid() || Count>=Cores.size()) return false;
        auto Candidate=*this;
        Candidate.Cores[Candidate.Count++]=Next;
        if (!Candidate.Valid()) return false;
        *this=Candidate;
        return true;
    }
    bool Remove(int I)
    {
        if (!Valid() || Count<=2 || I<0 || I>=Count) return false;
        for (int J=I+1;J<Count;++J) Cores[J-1]=Cores[J];
        Cores[--Count]={};
        return true;
    }

    // One ring, equal angular spacing. Find the smallest common pitch
    // clearing every insulated pair, including nonadjacent heavy cores.
    static constexpr double SkinCm=.09,WebCm=.025;
    double PitchCm() const
    {
        if (!Valid()) return 0.;
        double Pitch=0.;
        for (int I=0;I<Count;++I) for (int J=0;J<I;++J)
        {
            const double Chord=2.*std::sin(std::numbers::pi*(I-J)/Count);
            const double Gap=Copper::StockFor(Cores[I].Gauge).RadiusCm()+
                Copper::StockFor(Cores[J].Gauge).RadiusCm()+WebCm;
            Pitch=std::max(Pitch,Gap/Chord);
        }
        return Pitch;
    }
    std::array<double,2> CentreCm(int I) const
    {
        if (!Valid() || I<0 || I>=Count) return {};
        const double Angle=2.*std::numbers::pi*I/Count,R=PitchCm();
        return {R*std::cos(Angle),R*std::sin(Angle)};
    }
    double RadiusCm() const
    {
        if (!Valid()) return 0.;
        double R=0.;
        for (int I=0;I<Count;++I) R=std::max(R,Copper::StockFor(Cores[I].Gauge).RadiusCm());
        return PitchCm()+R+SkinCm;
    }
};
}
