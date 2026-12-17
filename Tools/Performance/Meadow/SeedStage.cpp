// Portable 034 seed-stage comparison. Exactly one outstanding async job.
// No actor, renderer, map or live mesh data crosses the worker boundary.
#include "SeedSurface.h"
#include <cstdio>
#include <future>
#include <limits>
#include <set>
#include <thread>
#include <vector>

#ifdef NDEBUG
#error Assertions are required for this harness
#endif

namespace
{
using namespace Unwritten::Meadow;
using FTile = std::pair<int, int>;
using namespace Unwritten::Meadow::Replay;

struct FCounts
{
    int Tiles = 0, Plants = 0, Bare = 0, Edge = 0, Wet = 0, Sand = 0, Upper = 0, Lower = 0;
    int BedHits = 0, Lowered = 0, Slopes = 0;
};

// Direct reference keeps the full 257 stride, both triangle branches and
// BedAt call order. No shared staging code or worker-generated oracle.
FSeedBatch Direct(const FSurface& World, FSeedRequest Key, FCounts& Stats)
{
    FSeedBatch Result{Key};
    const auto& Field = World.Field;
    const double Cell = Field.Radius / 128.;
    for (int J = 0; J < 12; ++J)
    for (int I = 0; I < 12; ++I)
    {
        const int U = Key.TileX * 12 + I, V = Key.TileY * 12 + J;
        auto Rand = [&](Coast::U32 Salt) { return Coast::Unit(Field.Seed, U, V, 114 + Salt); };
        const double X = U + .04 + .92 * Rand(0), Y = V + .04 + .92 * Rand(1);
        if (X * X + Y * Y > .85 * Field.Radius * Field.Radius) { ++Stats.Edge; continue; }
        const double GX = X / Cell + 128., GY = Y / Cell + 128.;
        const int K = int(GY) * 257 + int(GX);
        const double A = GX - int(GX), B = GY - int(GY);
        const bool Upper = A + B > 1.;
        if (Upper) ++Stats.Upper; else ++Stats.Lower;
        const auto& P = World.Grid.at(K + (Upper ? 258 : 0));
        const auto& R = World.Grid.at(K + (Upper ? 257 : 1));
        const auto& T = World.Grid.at(K + (Upper ? 1 : 257));
        const FPoint DX{R.X - P.X, R.Y - P.Y, R.Z - P.Z};
        const FPoint DY{T.X - P.X, T.Y - P.Y, T.Z - P.Z};
        double Z = P.Z + DX.Z * (Upper ? 1. - A : A) + DY.Z * (Upper ? 1. - B : B);
        if (Key.InspectBed)
        {
            if (const auto Bed = World.BedAt(X * 100., Y * 100.))
            {
                ++Stats.BedHits;
                if (Z - *Bed > .01) ++Stats.Lowered;
                Z = *Bed;
            }
        }
        if (Z <= 105.) { ++Stats.Wet; continue; }
        if (Key.Version == 3 && Z < 480. && Rand(12) < Coast::LandformAt(Field, X, Y, Z * .01).Sand)
        { ++Stats.Sand; continue; }
        const FPoint N{DX.Y * DY.Z - DX.Z * DY.Y, DX.Z * DY.X - DX.X * DY.Z, DX.X * DY.Y - DX.Y * DY.X};
        const double S = 1. / std::sqrt(N.X * N.X + N.Y * N.Y + N.Z * N.Z);
        const double Grade = std::max(std::abs(DX.Z), std::abs(DY.Z)) / (100. * Cell);
        const auto Habitat = Coast::HabitatAt(Field, X, Y, Z * .01, Grade);
        if (Rand(2) >= Key.Cover * .52 * Habitat.Cover * Coast::PathCover(X, Y)) continue;
        const double Width = .84 + .62 * Rand(3);
        const double Height = Habitat.Height * (.74 + .52 * Rand(4));
        const double Yaw = 360. * Rand(5);
        if (Key.FollowSlope && N.Z * S < .9999) ++Stats.Slopes;
        Result.Plants[Result.Count++] = {{X * 100., Y * 100., Z - 1.}, {N.X * S, N.Y * S, N.Z * S},
                                        {Width, Width * (.78 + .4 * Rand(6)), Height}, Yaw};
    }
    ++Stats.Tiles;
    Stats.Plants += Result.Count;
    if (!Result.Count) ++Stats.Bare;
    return Result;
}

// Union of candidate keys, not a recreation of churn or a timing trace.
std::set<FTile> Route()
{
    std::set<FTile> Keys;
    for (int N = 0; N < 600; ++N)
    {
        const int R = N % 120;
        const double Eye = .72 * (R < 60 ? R : 120 - R);
        const int Centre = int(std::floor(Eye / 12.));
        for (int Y = -5; Y <= 5; ++Y)
        for (int X = Centre - 5; X <= Centre + 5; ++X)
        {
            const double Dx = (X + .5) * 12. - Eye, Dy = (Y + .5) * 12.;
            const double D = std::sqrt(Dx * Dx + Dy * Dy);
            const double Ahead = R < 60 ? Dx : -Dx;
            if (D <= 57. && (D <= 27.5 || Ahead >= -.15 * D)) Keys.emplace(X, Y);
        }
    }
    return Keys;
}

void Compare(const FSurface& World, FSeedRequest Key, FCounts& Stats)
{
    int Reads = 0;
    auto Copy = FSeedStage::Capture(Key, World.Grid.size(),
        [&](int K) { ++Reads; return World.Grid.at(K); },
        [&](double X, double Y) { return World.BedAt(X, Y); });
    assert(Copy && Reads <= 64);
    std::atomic<std::uint64_t> Epoch{Key.Epoch};
    std::atomic<bool> Cancel{false};
    const auto Owner = std::this_thread::get_id();
    auto Work = std::async(std::launch::async, [Snapshot = *Copy, &Epoch, &Cancel, Owner] {
        assert(std::this_thread::get_id() != Owner);
        return Snapshot.Prepare(Epoch, Cancel);
    });
    const auto Expected = Direct(World, Key, Stats);
    const auto Actual = Work.get();
    assert(Actual && Actual->Matches(Key, Epoch.load()) && Actual->Count == Expected.Count);
    for (int I = 0; I < Actual->Count; ++I) assert(Actual->Plants[I] == Expected.Plants[I]);

    Cancel = true;
    assert(!Copy->Prepare(Epoch, Cancel));
    Cancel = false;
    auto Replacement = Key;
    ++Replacement.Serial;
    assert(!Actual->Matches(Replacement, Epoch.load()));
    ++Epoch;
    assert(!Actual->Matches(Key, Epoch.load()) && !Copy->Prepare(Epoch, Cancel));
}

void CompareRecipe(const FSurface& World)
{
    FSeedRequest Key{1, 1, 0, 0, World.Field.Seed, World.Version, float(World.Field.Radius),
                     float(World.Field.Relief), 1.f, false, World.Course.Count > 0};
    FCounts Stats;
    const auto Keys = Route();
    auto Run = [&](int X, int Y) {
        Key.TileX = X;
        Key.TileY = Y;
        ++Key.Serial;
        Compare(World, Key, Stats);
    };
    for (const auto& [X, Y] : Keys) Run(X, Y);
    const int RoutePlants = Stats.Plants;
    Key.FollowSlope = true;
    Key.Cover = 1.7f;
    Run(-2, -1);
    const int Rim = int(std::floor(World.Field.Radius * std::sqrt(.85) / 12.));
    Run(Rim, 0);
    Run(Rim + 1, 0);
    if (Key.InspectBed)
    {
        for (int I = 0; I < World.Course.Count; I += 12)
        {
            const auto& Point = World.Course.Path[I];
            Run(int(std::floor(Point.X / 12.)), int(std::floor(Point.Y / 12.)));
        }
        assert(Stats.BedHits && Stats.Lowered && Stats.Sand);
    }
    Key.Cover = 0.f;
    Run(0, 0);
    assert(Stats.Bare >= 2 && Stats.Wet && Stats.Edge && Stats.Upper && Stats.Lower && Stats.Slopes);
    std::printf("v%d seed=%u route_keys=%zu route_plants=%d total_tiles=%d plants=%d bare=%d "
                "bed_hits=%d lowered=%d wet=%d sand=%d sloped=%d\n",
                Key.Version, Key.Seed, Keys.size(), RoutePlants, Stats.Tiles, Stats.Plants,
                Stats.Bare, Stats.BedHits, Stats.Lowered, Stats.Wet, Stats.Sand, Stats.Slopes);
}

void Malformed()
{
    FSeedRequest K{1, 1, 0, 0, 1, 2, 256.f, 84.f, 1.f, false, false};
    auto Invalid = [](int) { return FPoint{0., 0., std::numeric_limits<double>::quiet_NaN()}; };
    auto Dry = [](double, double) -> std::optional<double> { return {}; };
    assert(!FSeedStage::Capture(K, 66048, Invalid, Dry));
    assert(!FSeedStage::Capture(K, 66049, Invalid, Dry));
    K.Version = 1;
    auto Flat = [](int) { return FPoint{0., 0., 900.}; };
    assert(!FSeedStage::Capture(K, 66049, Flat, Dry));
    K.Version = 3;
    K.InspectBed = true;
    auto BadBed = [](double, double) -> std::optional<double> { return std::numeric_limits<double>::infinity(); };
    assert(!FSeedStage::Capture(K, 66049, Flat, BadBed));
}
}

int main()
{
    Malformed();
    CompareRecipe(FSurface({1166, 512., 84.}, 3));
    CompareRecipe(FSurface({109, 256., 84.}, 2));
    std::printf("PASS detached seed stage input_bytes=%zu output_bytes=%zu\n", sizeof(FSeedStage), sizeof(FSeedBatch));
}
