#pragma once
#include "../../../Source/UnwrittenLands/Performance/Meadow/SeedStage.h"
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <vector>

namespace Unwritten::Meadow::Replay
{
struct FRange { int First = 0, Last = 0; };

// Reconstruct source heights and the compact 034 creek index from the
// existing generator. Evaluate only nodes needed by BedAt, in cm.
struct FSurface
{
    Coast::Field Field;
    int Version;
    Coast::Rill Course;
    std::vector<FPoint> Grid;
    std::vector<FRange> Region;

    FSurface(Coast::Field Input, int Revision)
        : Field(Input), Version(Revision), Grid(257 * 257), Region(257 * 257)
    {
        const double Cell = Field.Radius / 128.;
        for (int Y = -128; Y <= 128; ++Y)
        for (int X = -128; X <= 128; ++X)
        {
            const double H = Coast::TerrainHeight(Field, Version, X * Cell, Y * Cell);
            Grid[(Y + 128) * 257 + X + 128] = {X * Cell * 100., Y * Cell * 100., H * 100.};
        }
        if (Version != 3) return;
        auto Z = [&](int Index) { return Grid.at(Index).Z; };
        Course.Build(Field, Coast::TraceCreek(Field, Version, true, Z), Z);
        assert(Course.Count == 152); // Windward crossing, seed 1166
        for (int I = 1; I < Course.Count; ++I)
        {
            const auto& A = Course.Path[I - 1];
            const auto& B = Course.Path[I];
            const double Half = std::max(Course.Width[I - 1], Course.Width[I]);
            const double Apron = std::max(Course.Apron[I - 1], Course.Apron[I]);
            const double Pad = Half + .09 + std::min(3., 1.54 * Apron + .11) + 1.36 + Course.Pitch;
            for (int Y = int(std::floor((std::min(A.Y, B.Y) - Pad) / Cell));
                 Y <= int(std::floor((std::max(A.Y, B.Y) + Pad) / Cell)); ++Y)
            for (int X = int(std::floor((std::min(A.X, B.X) - Pad) / Cell));
                 X <= int(std::floor((std::max(A.X, B.X) + Pad) / Cell)); ++X)
            {
                auto& Range = Region.at((Y + 128) * 257 + X + 128);
                if (!Range.First) Range.First = I;
                Range.Last = I;
            }
        }
    }

    std::optional<double> Node(int I, int J) const
    {
        // Creek.cpp emits cells in row-major order and shares corner nodes.
        const int D = Course.Divisions;
        const int Col = int(std::floor(double(I) / D)), Row = int(std::floor(double(J) / D));
        for (int Y = Row - (J % D == 0); Y <= Row; ++Y)
        for (int X = Col - (I % D == 0); X <= Col; ++X)
        {
            if (X < -128 || X >= 128 || Y < -128 || Y >= 128) continue;
            const auto& Range = Region[(Y + 128) * 257 + X + 128];
            if (!Range.First) continue;
            const auto F = Coast::RillFace(double(I) / D, double(J) / D);
            const int K = (F.Y + 128) * 257 + 128 + F.X;
            const double H = F.At(Grid[K].Z, Grid[K + F.Step].Z, Grid[K + 257 * F.Step].Z);
            const auto V = Course.Vertex(Field, I * Course.Pitch, J * Course.Pitch,
                                         H * .01, Range.First, Range.Last);
            // BedAt subtracts the two quantized float channels before interpolation.
            return double(float(100. * (V.Bed + V.Depth)) - float(V.Depth * 100.));
        }
        return {};
    }

    std::optional<double> BedAt(double Xcm, double Ycm) const
    {
        if (!Course.Count) return {};
        const double Pitch = Course.Pitch * 100.;
        const auto F = Coast::RillFace(Xcm / Pitch, Ycm / Pitch);
        const auto A = Node(F.X, F.Y);
        if (!A) return {};
        const auto B = Node(F.X + F.Step, F.Y);
        const auto C = Node(F.X, F.Y + F.Step);
        if (!B || !C) return {};
        return F.At(*A, *B, *C);
    }
};
}
