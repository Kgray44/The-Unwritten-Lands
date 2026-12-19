#pragma once

#include "../CoastField.h"
#include "Aesthetica/Watershed.h"
#include <optional>
#include <vector>

namespace Verdant
{
// Immutable input to Island's existing terrain, river and ocean construction.
// Preserve the integer centimetres used by the waymark digest. The carved
// surface remains authoritative for every subsequent ground or water query.
class FValleyGrid
{
    std::vector<std::int32_t> Grid;
    Coast::U32 Signature=0;
    explicit FValleyGrid(Coast::U32 Seed):Grid(Count),Signature(Coast::Scramble(Seed^Recipe)) {}
public:
    static constexpr int Recipe=8, Width=257, Count=Width*Width;
    static constexpr double RadiusM=512., StepM=4.;
    template<class Valley>
    static std::optional<FValleyGrid> Prepare(const Coast::Field& Field,const Valley& World)
    {
        if (Field.Radius!=RadiusM || Field.Relief!=84. || !World.Valid()) return {};
        FValleyGrid Result(Field.Seed);
        for (int K=0;K<Count;++K)
        {
            const double Z=World.HeightCm(K);
            if (!std::isfinite(Z) || std::abs(Z)>100000. || std::round(Z)!=Z) return {};
            const int I=K%Width,J=K/Width;
            // The existing sea mesh stretches the outermost ring to the horizon.
            if ((I==0 || I==256 || J==0 || J==256) && Z>=0.) return {};
            Result.Grid[K]=static_cast<std::int32_t>(Z);
            Result.Signature=Coast::Scramble(Result.Signature^Coast::U32(Result.Grid[K]));
        }
        return Result;
    }

    Coast::U32 Digest() const { return Signature; }
    double HeightCm(int K) const { return Grid[K]; }

    // Use the island diagonal even at the positive boundary. Never extrapolate
    // outside the grid or interpolate over the subsequently fitted river.
    std::optional<double> UncutMetres(double X,double Y) const
    {
        if (!(std::abs(X)<=RadiusM && std::abs(Y)<=RadiusM)) return {};
        const double U=X/StepM+128.,V=Y/StepM+128.;
        const int I=std::min(255,int(U)),J=std::min(255,int(V)),K=J*Width+I;
        const double A=U-I,B=V-J;
        return .01*(A+B<=1. ? HeightCm(K)*(1.-A-B)+A*HeightCm(K+1)+B*HeightCm(K+Width)
            : HeightCm(K+Width+1)*(A+B-1.)+(1.-B)*HeightCm(K+1)+(1.-A)*HeightCm(K+Width));
    }
};

// The creek replaces some original terrain faces. Associate field values
// with the emitted XY, including fractional bank vertices, never array order.
template<class Valley,class Positions,class UVArray>
bool FillValleyFields(const Valley& World,const Positions& Output,UVArray& UV2,UVArray& UV3)
{
    UV2.Reset();
    UV3.Reset();
    if (!World.Valid() || Output.Num()<FValleyGrid::Count) return false;
    UV2.Reserve(Output.Num());
    UV3.Reserve(Output.Num());
    for (const auto& P:Output)
    {
        const auto Site=World.MaterialAt(P.X*.01,P.Y*.01);
        const auto M=Site ? Aesthetica::Watershed(*Site) : Aesthetica::FWatershed{};
        if (M.Hardness==0.f && M.Bedrock==0.f && M.Moisture==0.f && M.Deposit==0.f)
        {
            UV2.Reset();
            UV3.Reset();
            return false;
        }
        UV2.Emplace(M.Hardness,M.Bedrock);
        UV3.Emplace(M.Moisture,M.Deposit);
    }
    return true;
}
}
