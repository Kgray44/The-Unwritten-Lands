#pragma once

#include "../../CoastLandform.h"
#include "../../Habitat.h"
#include <array>
#include <atomic>
#include <optional>

namespace Unwritten::Meadow
{
inline constexpr int TileSide = 12;
inline constexpr int SiteCount = TileSide * TileSide;

struct FSeedRequest
{
    std::uint64_t Epoch, Serial;
    int TileX, TileY;
    Coast::U32 Seed;
    int Version;
    float Radius, Relief, Cover;
    bool FollowSlope, InspectBed;
    bool operator==(const FSeedRequest&) const = default;

    bool Supported() const
    {
        return Epoch && Serial && (Version == 2 || Version == 3) && (Version == 3 || !InspectBed)
            && std::isfinite(Radius) && std::isfinite(Relief) && Cover >= 0.f && Cover <= 4.f;
    }
};

struct FPoint
{
    double X, Y, Z;
    bool operator==(const FPoint&) const = default;
};

struct FSeed
{
    FPoint PositionCm, Normal, Scale;
    double YawDegrees;
    bool operator==(const FSeed&) const = default;
};

struct FSeedBatch
{
    FSeedRequest Request;
    int Count = 0;
    std::array<FSeed, SiteCount> Plants{};

    // Compare to the outstanding ticket, then consume that ticket once.
    bool Matches(const FSeedRequest& Expected, std::uint64_t CurrentEpoch) const
    {
        return Request.Epoch == CurrentEpoch && Request == Expected;
    }
};

class FSeedStage
{
public:
    // Game thread only. ReadPosition(K) returns an actual local grid point
    // in cm. ReadBed(Xcm,Ycm) returns BedAt height or nullopt on a miss.
    // No reference, callable, actor or live mesh survives this copy.
    template<typename GridReader, typename BedReader>
    static std::optional<FSeedStage> Capture(FSeedRequest Key, std::size_t VertexCount,
        GridReader ReadPosition, BedReader ReadBed)
    {
        if (!Key.Supported() || VertexCount < 257 * 257) return {};

        FSeedStage Copy;
        Copy.Request = Key;
        Copy.Field = {Key.Seed, std::clamp(Key.Radius, 256.f, 1024.f), std::clamp(Key.Relief, 10.f, 150.f)};
        const double Cell = Copy.Field.Radius / 128.;
        const double Left = double(Key.TileX) * TileSide, Bottom = double(Key.TileY) * TileSide;
        const double NearX = std::clamp(0., Left, Left + TileSide);
        const double NearY = std::clamp(0., Bottom, Bottom + TileSide);
        if (NearX * NearX + NearY * NearY > .85 * Copy.Field.Radius * Copy.Field.Radius)
            return Copy; // Valid bare tile, including far-out keys without integer overflow.

        Copy.X0 = int(std::floor(Left / Cell + 128.));
        Copy.Y0 = int(std::floor(Bottom / Cell + 128.));
        Copy.Width = int(std::floor((Left + TileSide) / Cell + 128.)) - Copy.X0 + 2;
        Copy.Height = int(std::floor((Bottom + TileSide) / Cell + 128.)) - Copy.Y0 + 2;
        if (Copy.Width > MaxSide || Copy.Height > MaxSide || Copy.X0 < 0 || Copy.Y0 < 0 ||
            Copy.X0 + Copy.Width > 257 || Copy.Y0 + Copy.Height > 257) return {};
        for (int J = 0; J < Copy.Height; ++J)
        for (int I = 0; I < Copy.Width; ++I)
        {
            const auto V = ReadPosition((Copy.Y0 + J) * 257 + Copy.X0 + I);
            if (!std::isfinite(V.X) || !std::isfinite(V.Y) || !std::isfinite(V.Z)) return {};
            Copy.Grid[J * MaxSide + I] = V;
        }
        if (Key.InspectBed)
        {
            for (int J = 0; J < TileSide; ++J)
            for (int I = 0; I < TileSide; ++I)
            {
                const int U = Key.TileX * TileSide + I, V = Key.TileY * TileSide + J;
                const double X = U + .04 + .92 * Coast::Unit(Key.Seed, U, V, 114);
                const double Y = V + .04 + .92 * Coast::Unit(Key.Seed, U, V, 115);
                if (X * X + Y * Y > .85 * Copy.Field.Radius * Copy.Field.Radius) continue;
                const auto Z = ReadBed(X * 100., Y * 100.);
                if (Z && !std::isfinite(*Z)) return {};
                Copy.Bed[J * TileSide + I] = Z;
            }
        }
        return Copy;
    }

    // Worker receives this snapshot by value and lifetime-safe cancellation
    // signals only. Invalidated work returns no partial result. A zero count
    // is distinct from cancellation and must be remembered by the owner.
    std::optional<FSeedBatch> Prepare(const std::atomic<std::uint64_t>& Epoch,
                                    const std::atomic<bool>& Cancelled) const
    {
        const auto Stale = [&] { return Cancelled.load() || Epoch.load() != Request.Epoch; };
        if (Stale()) return {};
        FSeedBatch Out{Request};
        if (!Width) return Out;
        const double Cell = Field.Radius / 128.;
        for (int J = 0; J < TileSide; ++J)
        {
            if (Stale()) return {};
            for (int I = 0; I < TileSide; ++I)
            {
                const int U = Request.TileX * TileSide + I, V = Request.TileY * TileSide + J;
                auto Rand = [&](Coast::U32 Salt) { return Coast::Unit(Field.Seed, U, V, 114 + Salt); };
                const double X = U + .04 + .92 * Rand(0), Y = V + .04 + .92 * Rand(1);
                if (X * X + Y * Y > .85 * Field.Radius * Field.Radius) continue;
                const double GX = X / Cell + 128., GY = Y / Cell + 128.;
                const int Col = int(GX) - X0, Row = int(GY) - Y0;
                if (Col < 0 || Row < 0 || Col + 1 >= Width || Row + 1 >= Height) return {};
                const int K = Row * MaxSide + Col;
                const double A = GX - int(GX), B = GY - int(GY);
                const bool Upper = A + B > 1.;
                const auto& P = Grid[K + (Upper ? MaxSide + 1 : 0)];
                const auto Delta = [&](int Offset) {
                    const auto& Q = Grid[K + Offset];
                    return FPoint{Q.X - P.X, Q.Y - P.Y, Q.Z - P.Z};
                };
                const auto DX = Delta(Upper ? MaxSide : 1), DY = Delta(Upper ? 1 : MaxSide);
                double Z = P.Z + DX.Z * (Upper ? 1. - A : A) + DY.Z * (Upper ? 1. - B : B);
                if (const auto& Hit = Bed[J * TileSide + I]) Z = *Hit;
                if (Z <= 105.) continue;
                if (Request.Version == 3 && Z < 480. &&
                    Rand(12) < Coast::LandformAt(Field, X, Y, Z * .01).Sand) continue;
                const double Grade = (std::max)(std::abs(DX.Z), std::abs(DY.Z)) / (100. * Cell);
                const auto Habitat = Coast::HabitatAt(Field, X, Y, Z * .01, Grade);
                if (Rand(2) >= Request.Cover * .52 * Habitat.Cover * Coast::PathCover(X, Y)) continue;
                const double W = .84 + .62 * Rand(3);
                const double H = Habitat.Height * (.74 + .52 * Rand(4));
                const double Yaw = 360. * Rand(5);
                const double Depth = W * (.78 + .4 * Rand(6));
                // The original triangle supplies slope even when BedAt adjusts Z.
                const double NX = DX.Y * DY.Z - DX.Z * DY.Y, NY = DX.Z * DY.X - DX.X * DY.Z;
                const double NZ = DX.X * DY.Y - DX.Y * DY.X;
                const double Squared = NX * NX + NY * NY + NZ * NZ;
                if (!std::isfinite(Squared) || !std::isfinite(Z)) return {};
                const double Scale = Squared < 1.e-8 ? 0. : 1. / std::sqrt(Squared);
                Out.Plants[Out.Count++] = {{X * 100., Y * 100., Z - 1.},
                    {NX * Scale, NY * Scale, NZ * Scale}, {W, Depth, H}, Yaw};
            }
        }
        if (Stale()) return {};
        return Out;
    }

private:
    FSeedStage() = default;
    // 12 m / minimum 2 m spacing, plus the two bounding vertices.
    static constexpr int MaxSide = 8;
    FSeedRequest Request{};
    Coast::Field Field{};
    int X0 = 0, Y0 = 0, Width = 0, Height = 0;
    std::array<FPoint, MaxSide * MaxSide> Grid{};
    std::array<std::optional<double>, SiteCount> Bed{};
};
}
