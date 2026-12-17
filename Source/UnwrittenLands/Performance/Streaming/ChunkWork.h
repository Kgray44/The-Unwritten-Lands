#pragma once

#include "../../CoastLandform.h"
#include <array>
#include <compare>
#include <optional>

namespace Unwritten::Streaming
{
// Identity uses actual fields, not a truncated hash. Core supplies revisions
// for authored overrides and assets. Neither belongs in the waymark digest.
struct FRecipe
{
    Coast::U32 Seed;
    int Version;
    double Radius, Relief;
    std::uint64_t Overrides, Assets;
    bool Creek;

    bool Valid() const
    {
        return Version >= 1 && Version <= 3 && Radius >= 256. && Radius <= 1024. &&
            Relief >= 10. && Relief <= 150. && (!Creek || Version == 3);
    }
    bool operator==(const FRecipe&) const = default;
};

enum class ELayer { Collision, Terrain, Vegetation };

struct FChunk
{
    int X, Y;
    ELayer Layer;
    auto operator<=>(const FChunk&) const = default;

    // The current island has 16 x 16 chunks, each with 16 x 16 cells.
    bool Valid() const
    {
        return X >= -8 && X < 8 && Y >= -8 && Y < 8 &&
            (Layer == ELayer::Collision || Layer == ELayer::Terrain || Layer == ELayer::Vegetation);
    }
};

struct FIdentity
{
    FRecipe Recipe;
    FChunk Chunk;
    bool operator==(const FIdentity&) const = default;
};

// A detached worker input. Only the game thread uses the queue.
struct FTicket
{
    FIdentity Id;
    std::uint64_t Serial;
    std::size_t Slot;
    std::size_t ReservedBytes;
    bool operator==(const FTicket&) const = default;
};

struct FHeightBlock
{
    static constexpr int Cells = 16;
    static constexpr int Width = Cells + 1;
    std::array<double, Width * Width> HeightCm;
};

// For a complete island only. Prepare once, then share a const view until
// all readers finish. For a few nearby blocks, sample the edges directly.
class FSharedEdges
{
    static constexpr int Side = 257;
    static constexpr int Step = FHeightBlock::Cells;
    static constexpr int Internal = (Side - 1) / Step - 1;

    // Coordinates are unsigned lattice offsets (0..256). Horizontal
    // seams own crossings. Vertical seam columns omit those rows.
    static int Index(int X, int Y)
    {
        if (X < 0 || Y < 0 || X >= Side || Y >= Side) return -1;
        if (Y > 0 && Y < Side - 1 && Y % Step == 0) return (Y / Step - 1) * Side + X;
        if (X <= 0 || X >= Side - 1 || X % Step != 0) return -1;
        return Internal * Side + (X / Step - 1) * (Side - Internal) +
            Y - (std::min)(Internal, Y / Step);
    }

public:
    static constexpr int Samples = Internal * (2 * Side - Internal);

    template<typename Cancelled>
    bool Prepare(const FRecipe& R, Cancelled IsCancelled)
    {
        Recipe.reset();
        if (!R.Valid()) return false;
        const Coast::Field Field{R.Seed, R.Radius, R.Relief};
        const double Pitch = R.Radius / 128.;
        for (int Y = 0; Y < Side; ++Y)
        {
            if (IsCancelled()) return false;
            const bool WholeRow = Y > 0 && Y < Side - 1 && Y % Step == 0;
            for (int X = WholeRow ? 0 : Step; X < (WholeRow ? Side : Side - 1); X += WholeRow ? 1 : Step)
            {
                const int I = Index(X, Y);
                Heights[I] = Coast::TerrainHeight(Field, R.Version, (X - 128) * Pitch, (Y - 128) * Pitch) * 100.;
            }
        }
        Recipe = R;
        return true;
    }

    bool Matches(const FRecipe& R) const { return Recipe && *Recipe == R; }

    std::optional<double> At(int X, int Y) const
    {
        const int I = Index(X, Y);
        if (I < 0 || !Recipe) return {};
        return Heights[I];
    }
private:
    std::optional<FRecipe> Recipe;
    std::array<double, Samples> Heights{};
};

// Shared edges use the same signed integer lattice as AIsland::Build.
// These are source heights only. Creek carving and collision still belong to
// Core. A cancelled or invalid block must never be submitted.
template<typename Cancelled>
std::optional<FHeightBlock> Sample(const FIdentity& Id, Cancelled IsCancelled,
                                   const FSharedEdges* Shared = nullptr)
{
    const auto& R = Id.Recipe;
    const auto& K = Id.Chunk;
    if (!R.Valid() || !K.Valid() || K.Layer == ELayer::Vegetation) return {};
    if (Shared && !Shared->Matches(R)) return {};
    FHeightBlock Out;
    const Coast::Field Field{R.Seed, R.Radius, R.Relief};
    const double Step = Field.Radius / 128.;
    for (int J = 0; J < Out.Width; ++J)
    {
        if (IsCancelled()) return {};
        for (int I = 0; I < Out.Width; ++I)
        {
            const int X = K.X * Out.Cells + I;
            const int Y = K.Y * Out.Cells + J;
            const auto Edge = Shared ? Shared->At(X + 128, Y + 128) : std::nullopt;
            Out.HeightCm[J * Out.Width + I] = Edge ? *Edge :
                Coast::TerrainHeight(Field, R.Version, X * Step, Y * Step) * 100.;
        }
    }
    return Out;
}

struct FInterest
{
    // Metres relative to island origin, metres/second and a horizontal view vector.
    double X, Y, VelocityX, VelocityY, LookX, LookY;

    double Score(const FChunk& Key, double Radius) const
    {
        const double Span = Radius / 8.;
        const double DX = (Key.X + .5) * Span - X;
        const double DY = (Key.Y + .5) * Span - Y;
        const double Look = std::hypot(LookX, LookY);
        const double Forward = Look > 0 ? (DX * LookX + DY * LookY) / Look : 0.;
        const double Distance = std::hypot(DX, DY);
        const double Predicted = std::hypot(DX - VelocityX * 1.5, DY - VelocityY * 1.5);
        return .5 * (Distance + Predicted) - .2 * Forward;
    }
};

struct FProof
{
    bool Registered = false;
    bool CollisionCooked = false;
    bool ObstaclesReady = false;
    bool FinalCreekGeometry = false;
};

struct FBudget
{
    unsigned Adds, Removals;
    std::uint64_t BudgetUs;
};

// Fixed pool of logical slots. Reserve before dispatch, keep reservations
// through cook, cancellation and retirement. A slot may own at most one
// staged payload or registered component. A callback must not reenter.
template<std::size_t Capacity>
class TChunkQueue
{
    static_assert(Capacity > 0);
    enum class EPhase { Free, Queued, Preparing, Cancelled, Prepared, Cooking, Obsolete, Active, Retiring };
    struct FSlot
    {
        FTicket Job{};
        EPhase Phase = EPhase::Free;
        bool Pinned = false;
    };

public:
    TChunkQueue(std::size_t MaximumBytes, std::size_t SafetyReserveBytes)
        : Maximum(MaximumBytes), Reserve((std::min)(SafetyReserveBytes, MaximumBytes)) {}

    // Use on every teleport, recipe change, disconnect or teardown, even
    // when revisiting the same recipe. Drain outstanding callbacks on exit.
    void Reset()
    {
        Current.reset();
        for (auto& S : Pool) CancelSlot(S);
    }

    bool Begin(FRecipe World)
    {
        Reset();
        if (!World.Valid()) return false;
        Current = World;
        return true;
    }

    std::optional<FTicket> Request(FChunk Key, std::size_t Bytes)
    {
        const bool Physical = Key.Layer == ELayer::Collision;
        if (!Current || !Key.Valid() || !Bytes || Bytes > Maximum - Used ||
            (!Physical && (Maximum - Used - Bytes < Reserve || Occupied + 1 >= Capacity))) return {};
        std::size_t Available = Capacity;
        for (std::size_t I = 0; I < Capacity; ++I)
        {
            const auto& S = Pool[I];
            if (S.Phase == EPhase::Free && Available == Capacity) Available = I;
            if (S.Job.Id.Chunk == Key && (S.Phase == EPhase::Queued || S.Phase == EPhase::Preparing ||
                S.Phase == EPhase::Prepared || S.Phase == EPhase::Cooking || S.Phase == EPhase::Active)) return {};
        }
        if (Available == Capacity || Next == 0) return {};
        FTicket Job{{*Current, Key}, Next++, Available, Bytes};
        Pool[Available] = {Job, EPhase::Queued, false};
        Used += Bytes;
        ++Occupied;
        return Job;
    }

    std::optional<FTicket> Take(const FInterest& Interest)
    {
        auto* S = Best(EPhase::Queued, Interest);
        if (!S) return {};
        S->Phase = EPhase::Preparing;
        return S->Job;
    }

    // After a false return the caller discards any worker-owned data.
    bool Complete(const FTicket& Job, std::size_t PreparedBytes)
    {
        auto* S = Find(Job);
        if (!S || (S->Phase != EPhase::Preparing && S->Phase != EPhase::Cancelled)) return false;
        if (S->Phase == EPhase::Cancelled || !PreparedBytes || PreparedBytes > Job.ReservedBytes)
        {
            Free(*S);
            return false;
        }
        S->Phase = EPhase::Prepared;
        return true;
    }

    // Submit consumes the slot's payload and initiates asynchronous registration.
    // Failed or stale registrations still pass through budgeted cleanup.
    bool Confirm(const FTicket& Job, FProof Proof)
    {
        auto* S = Find(Job);
        if (!S || (S->Phase != EPhase::Cooking && S->Phase != EPhase::Obsolete)) return false;
        const bool Physical = Job.Id.Chunk.Layer == ELayer::Collision;
        const bool Safe = !Physical || (Proof.CollisionCooked && Proof.ObstaclesReady &&
            (!Job.Id.Recipe.Creek || Proof.FinalCreekGeometry));
        const bool Accept = S->Phase == EPhase::Cooking && Proof.Registered && Safe;
        S->Phase = Accept ? EPhase::Active : EPhase::Retiring;
        return Accept;
    }

    bool Cancel(const FTicket& Job)
    {
        auto* S = Find(Job);
        return S && !S->Pinned && CancelSlot(*S);
    }

    // Core owns the union of player interests. Never release occupied ground
    // before all pawns have transferred to a separately verified surface.
    bool Pin(const FTicket& Job, bool Required)
    {
        auto* S = Find(Job);
        if (!S || Job.Id.Chunk.Layer != ELayer::Collision ||
            (S->Phase != EPhase::Active && !(S->Phase == EPhase::Retiring && !Required))) return false;
        S->Pinned = Required;
        return true;
    }

    // Closed swept bounds, in metres. Include both sides of an exact seam.
    // Checking the enclosing rectangle can conservatively defer a diagonal.
    bool CanTraverse(double FromX, double FromY, double ToX, double ToY, double Margin) const
    {
        if (!Current || !(Margin >= 0) || !std::isfinite(FromX) || !std::isfinite(FromY) ||
            !std::isfinite(ToX) || !std::isfinite(ToY)) return false;
        const double R = Current->Radius;
        const double Span = R / 8.;
        const double Left = (std::min)(FromX, ToX) - Margin;
        const double Bottom = (std::min)(FromY, ToY) - Margin;
        const double Right = (std::max)(FromX, ToX) + Margin;
        const double Top = (std::max)(FromY, ToY) + Margin;
        if (Left <= -R || Bottom <= -R || Right >= R || Top >= R) return false;
        return CanEnter(int(std::ceil(Left / Span)) - 1, int(std::ceil(Bottom / Span)) - 1,
                        int(std::floor(Right / Span)), int(std::floor(Top / Span)));
    }

    // Inclusive chunk bounds. Visibility is deliberately irrelevant.
    bool CanEnter(int MinX, int MinY, int MaxX, int MaxY) const
    {
        if (!Current || MinX > MaxX || MinY > MaxY || MinX < -8 || MinY < -8 || MaxX >= 8 || MaxY >= 8)
            return false;
        for (int Y = MinY; Y <= MaxY; ++Y)
        for (int X = MinX; X <= MaxX; ++X)
        {
            const FChunk Key{X, Y, ELayer::Collision};
            if (std::none_of(Pool.begin(), Pool.end(), [&](const FSlot& S) {
                return S.Phase == EPhase::Active && S.Job.Id.Chunk == Key;
            })) return false;
        }
        return true;
    }

    // One indivisible operation can overrun. Measure it and stop immediately
    // afterwards. Use a monotonic microsecond clock owned by the game thread.
    template<typename Clock, typename Submit, typename Release>
    std::uint64_t Pump(const FInterest& Interest, FBudget Budget, Clock NowUs, Submit Add, Release Remove)
    {
        const std::uint64_t Start = NowUs();
        while (NowUs() - Start < Budget.BudgetUs)
        {
            auto* S = Budget.Adds ? Best(EPhase::Prepared, Interest) : nullptr;
            if (Budget.Removals && (!S || S->Job.Id.Chunk.Layer != ELayer::Collision))
            {
                auto Old = std::find_if(Pool.begin(), Pool.end(), [](const FSlot& Slot) {
                    return Slot.Phase == EPhase::Retiring && !Slot.Pinned;
                });
                if (Old != Pool.end())
                {
                    --Budget.Removals;
                    if (NowUs() - Start >= Budget.BudgetUs || !Remove(Old->Job)) break;
                    Free(*Old);
                    continue;
                }
            }
            if (!S || NowUs() - Start >= Budget.BudgetUs) break;
            --Budget.Adds;
            S->Phase = Add(S->Job) ? EPhase::Cooking : EPhase::Retiring;
        }
        return NowUs() - Start;
    }

    std::size_t ReservedBytes() const { return Used; }
    std::size_t Count() const { return Occupied; }

private:
    bool CancelSlot(FSlot& S)
    {
        switch (S.Phase)
        {
        case EPhase::Queued: Free(S); break;
        case EPhase::Preparing: S.Phase = EPhase::Cancelled; break;
        case EPhase::Cooking: S.Phase = EPhase::Obsolete; break;
        case EPhase::Prepared: case EPhase::Active: S.Phase = EPhase::Retiring; break;
        default: return false;
        }
        return true;
    }

    FSlot* Find(const FTicket& Job)
    {
        if (Job.Slot >= Capacity || !Job.Serial) return nullptr;
        auto& S = Pool[Job.Slot];
        return S.Phase != EPhase::Free && S.Job == Job ? &S : nullptr;
    }

    void Free(FSlot& S)
    {
        Used -= S.Job.ReservedBytes;
        --Occupied;
        S = {};
    }

    FSlot* Best(EPhase Phase, const FInterest& Interest)
    {
        FSlot* Result = nullptr;
        double Lowest = 0;
        for (auto& S : Pool)
        {
            if (S.Phase != Phase) continue;
            const auto& Key = S.Job.Id.Chunk;
            const double Score = Interest.Score(Key, S.Job.Id.Recipe.Radius);
            if (!std::isfinite(Score)) continue;
            if (Result)
            {
                const auto& Other = Result->Job.Id.Chunk;
                const bool Collision = Key.Layer == ELayer::Collision;
                if (Collision != (Other.Layer == ELayer::Collision))
                {
                    if (!Collision) continue;
                }
                else if (Score > Lowest || (Score == Lowest && Key >= Other)) continue;
            }
            Result = &S;
            Lowest = Score;
        }
        return Result;
    }

    std::array<FSlot, Capacity> Pool{};
    std::optional<FRecipe> Current;
    std::uint64_t Next = 1;
    std::size_t Maximum, Reserve, Used = 0, Occupied = 0;
};
}
