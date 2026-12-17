#pragma once

#include <cmath>
#include <cstdint>
#include <span>

// Stable compaction of the local render section only. Call after the physical
// mesh and the water normal sums are complete. Keep the unreferenced extrema
// because UProceduralMeshComponent calculates bounds over the full array.
namespace Unwritten::Channel
{
inline constexpr int MaxFlowVertices = 1 << 20;

// Positions and indices are disjoint from the temporary mapping. The callback
// must relocate all vertex streams together and must not resize or allocate.
// A refusal leaves the section unchanged. Scratch has no persistent meaning.
template<class Position, class ValidAttributes, class Relocate>
int PackFlow(const Position* Points, int Count, std::span<std::int32_t> Indices,
             std::span<std::int32_t> Mapping, ValidAttributes Valid, Relocate MoveVertex)
{
    if (!Points || Count<=0 || Count>MaxFlowVertices || Mapping.size()<std::size_t(Count) ||
        Indices.empty() || Indices.size()%3) return Count;

    int Extrema[6]={};
    for (int I=0; I<Count; ++I)
    {
        const auto& P=Points[I];
        if (!std::isfinite(P.X) || !std::isfinite(P.Y) || !std::isfinite(P.Z) || !Valid(I))
            return Count;
        if (P.X<Points[Extrema[0]].X) Extrema[0]=I;
        if (P.X>Points[Extrema[1]].X) Extrema[1]=I;
        if (P.Y<Points[Extrema[2]].Y) Extrema[2]=I;
        if (P.Y>Points[Extrema[3]].Y) Extrema[3]=I;
        if (P.Z<Points[Extrema[4]].Z) Extrema[4]=I;
        if (P.Z>Points[Extrema[5]].Z) Extrema[5]=I;
        Mapping[I]=-1;
    }
    for (const int I : Extrema) Mapping[I]=0;
    for (std::size_t T=0; T<Indices.size(); T+=3)
    {
        const int A=Indices[T], B=Indices[T+1], C=Indices[T+2];
        if (A<0 || B<0 || C<0 || A>=Count || B>=Count || C>=Count ||
            A==B || A==C || B==C) return Count;
        Mapping[A]=Mapping[B]=Mapping[C]=0;
    }

    int Kept=0;
    for (int From=0; From<Count; ++From)
    {
        if (Mapping[From]<0) continue;
        Mapping[From]=Kept;
        if (From!=Kept) MoveVertex(Kept,From);
        ++Kept;
    }
    if (Kept<Count)
        for (auto& I : Indices) I=Mapping[I];
    return Kept;
}
}
