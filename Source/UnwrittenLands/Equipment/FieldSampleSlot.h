#pragma once
#include "FieldExposure.h"
#include <atomic>
#include <cstring>

namespace FieldKit
{
// One transfer for one exposure. Only the viewport thread schedules work
// and consumes pixels. A cancelled transfer can never be used again.
class SampleSlot
{
public:
    enum class Phase { Empty, Busy, Waiting, Ready, Failed, Closed };
    Phase Status() const { return State.load(); }
    double RenderTime() const { return SourceTime; }

    // Game thread only. A later pose cannot change a frame already enqueued.
    bool ShutterClosed(double First,double Duration) const
    {
        const Phase P=Status();
        return (P==Phase::Waiting || P==Phase::Busy || P==Phase::Ready) &&
            RenderTime()-First>=Duration;
    }

    bool Begin(double Now)
    {
        if (!std::isfinite(Now) || !Change(Phase::Empty,Phase::Busy)) return false;
        SourceTime=Now;
        return true;
    }
    bool Check() { return Change(Phase::Waiting,Phase::Busy); }
    bool Defer() { return Change(Phase::Busy,Phase::Waiting); }
    bool Publish() { return Change(Phase::Busy,Phase::Ready); }
    bool Take() { return Change(Phase::Ready,Phase::Empty); }
    void Reject() { Change(Phase::Busy,Phase::Failed); }
    void Close() { State.store(Phase::Closed); }

    // Pitch from Lock is in pixels, not bytes. Discard padding without
    // touching the staging texture again after it has been unmapped.
    static bool CopyRows(const void* Mapped,int Pitch,int Rows,int Width,int Height,
                         void* Dest,int64_t Bytes)
    {
        if (!Mapped || !Dest || Width<=0 || Height<=0 || Width>4096 || Height>4096 ||
            int64_t(Width)*Height>TimedExposure::MaxPixels || Pitch<Width || Pitch>8192 ||
            Rows<Height || Rows>8192 || Bytes!=int64_t(Width)*Height*4) return false;
        const auto* In=static_cast<const uint8_t*>(Mapped);
        auto* Out=static_cast<uint8_t*>(Dest);
        for (int Y=0; Y<Height; ++Y)
            std::memcpy(Out+4*Y*Width,In+4*Y*Pitch,4*Width);
        return true;
    }

private:
    std::atomic<Phase> State{Phase::Empty};
    double SourceTime=0.;
    bool Change(Phase From,Phase To) { return State.compare_exchange_strong(From,To); }
};
}
