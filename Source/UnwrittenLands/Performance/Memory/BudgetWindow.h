#pragma once

// Game-thread state. Requests and replies are detached values. Observation
// failure retires a reading, never the engine's frame timing session.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace Unwritten::Memory
{
struct FSegment
{
    std::uint64_t Used{}, Budget{};
    bool Valid() const { return Budget != 0; }
    double Fraction() const { return static_cast<double>(Used) / static_cast<double>(Budget); }
    std::uint64_t Spare() const { return Budget > Used ? Budget-Used : 0; }
    std::uint64_t Excess() const { return Used > Budget ? Used-Budget : 0; }
};

enum class EPressure : std::uint8_t { Unknown, Normal, Warning, Critical };

// Matches the experimental 75/90% bands in the O06 reference. A fresh
// reading is required for every second of a recovery, with 50% jitter
// allowance. Never infer recovery over a pause, stale sample or error.
class FPressure
{
    EPressure Level{EPressure::Normal};
    std::optional<double> Since;
    double Previous{-1.};

public:
    EPressure Update(double Time, FSegment Local)
    {
        if (!Local.Valid() || !std::isfinite(Time) || Time < 0 || Time <= Previous)
        {
            Since.reset();
            return EPressure::Unknown;
        }
        if (Time-Previous > 1.5) Since.reset();
        Previous = Time;
        const double Fraction = Local.Fraction();
        if (Fraction >= .90)
        {
            Level = EPressure::Critical;
            Since.reset();
        }
        else if (Level != EPressure::Critical && Fraction >= .75)
        {
            Level = EPressure::Warning;
            Since.reset();
        }
        else if (Level != EPressure::Normal)
        {
            const double Release = Level == EPressure::Critical ? .85 : .70;
            if (Fraction >= Release) Since.reset();
            else if (!Since) Since = Time;
            else if (Time-*Since >= 10.)
            {
                Level = Level == EPressure::Critical ? EPressure::Warning : EPressure::Normal;
                Since.reset();
            }
        }
        return Level;
    }
};

struct FRequest
{
    std::uint64_t Epoch{}, Sequence{}, DispatchFrame{};
    double Dispatched{};
    bool operator==(const FRequest&) const = default;
};

struct FReply
{
    FRequest Request;
    double Started{}, Finished{};
    FSegment Local, Nonlocal;
};

struct FStreamGauges
{
    // Collection at dispatch, independent of the DXGI segment samples.
    // -1 denotes unavailable. The manager's source age is unknown.
    std::int64_t Pool{-1}, Required{-1}, Over{-1};
    double Cached{-1.};
};

struct FObservation
{
    FReply Query;
    double Collected{};
    std::uint64_t CollectFrame{};
    EPressure Pressure{EPressure::Unknown};
    bool TimingValid{}, Expired{};
    FStreamGauges Stream{};
};

class FBudgetWindow
{
public:
    static constexpr std::size_t Capacity = 64;
    static constexpr double StaleSeconds = 3.;

    void Start()
    {
        ++Epoch;
        Active = true;
        Scheduled = Completed = 0;
        Next = 0.;
        Pressure = {};
        Pending.reset();
    }

    void Stop()
    {
        Active = false;
        Pending.reset();
    }

    std::optional<FRequest> Begin(double Now, std::uint64_t Frame)
    {
        if (!Active || Pending || !std::isfinite(Now) || Now < Next) return {};
        Pending = FRequest{Epoch, ++Scheduled, Frame, Now};
        Next = Now + 1.;
        return Pending;
    }

    const FObservation* Publish(FReply Reply, double Now, std::uint64_t Frame, FStreamGauges Stream = {})
    {
        if (!Active || !Pending || *Pending != Reply.Request) return nullptr;
        Pending.reset();
        const auto& R = Reply.Request;
        const bool Valid = std::isfinite(Now) && std::isfinite(Reply.Started) && std::isfinite(Reply.Finished) &&
                           R.Dispatched <= Reply.Started && Reply.Started <= Reply.Finished &&
                           Reply.Finished <= Now && R.DispatchFrame <= Frame;
        const bool Expired = Valid && Now-R.Dispatched > StaleSeconds;
        if (Valid) Next = Reply.Started + 1.;
        if (!Valid || Expired)
        {
            Reply.Local = Reply.Nonlocal = {};
            Stream = {};
        }
        if (!Reply.Local.Valid()) Reply.Local = {};
        if (!Reply.Nonlocal.Valid()) Reply.Nonlocal = {};
        auto& Out = History[Completed++ % Capacity];
        Out = {Reply, Now, Frame, Pressure.Update(Reply.Started, Reply.Local), Valid, Expired, Stream};
        return &Out;
    }

    std::size_t Count() const { return static_cast<std::size_t>((std::min)(Completed, std::uint64_t(Capacity))); }

    const FObservation* At(std::size_t I) const
    {
        return I < Count() ? &History[(Completed-Count()+I)%Capacity] : nullptr;
    }

    const FObservation* Current(double Now) const
    {
        if (!Active || !Completed || !std::isfinite(Now)) return nullptr;
        const auto& Last = History[(Completed-1)%Capacity];
        if (Now < Last.Collected || Now-Last.Query.Request.Dispatched > StaleSeconds ||
            (!Last.Query.Local.Valid() && !Last.Query.Nonlocal.Valid())) return nullptr;
        return &Last;
    }

private:
    std::array<FObservation, Capacity> History{};
    FPressure Pressure;
    std::optional<FRequest> Pending;
    std::uint64_t Epoch{}, Scheduled{}, Completed{};
    double Next{};
    bool Active{};
};
}
