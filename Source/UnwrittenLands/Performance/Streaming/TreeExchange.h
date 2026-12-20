#pragma once
#include "TreeBatch.h"
#include <optional>

// One game-thread ledger per display grant, underneath the existing O02
// work ticket. No component calls, visibility decisions or authority here.
// Keep this object alive across travel until every old callback has drained.
namespace Unwritten::Streaming::TreeBatch
{
struct FKey
{
    U64 Visit{},Revision{}; // visit and immutable page generation, never recycled
    int X{},Y{}; // signed 16 m cell
    bool operator==(const FKey&) const = default;
    bool Valid() const { return Visit && Revision && X>=-64 && X<64 && Y>=-64 && Y<64; }
};

struct FRoom
{
    U64 Cpu{},Gpu{};
    unsigned Sections{},ViewBatches{};
    bool Fits(FRoom B) const
    {
        return B.Cpu<=Cpu && B.Gpu<=Gpu && B.Sections<=Sections && B.ViewBatches<=ViewBatches;
    }
    FRoom Less(FRoom B) const
    {
        return {Cpu-(std::min)(Cpu,B.Cpu),Gpu-(std::min)(Gpu,B.Gpu),
            Sections-(std::min)(Sections,B.Sections),ViewBatches-(std::min)(ViewBatches,B.ViewBatches)};
    }
};

struct FGrant
{
    FKey Key{};
    U64 Serial{};
    bool operator==(const FGrant&) const = default;
};

struct FPulse
{
    U64 Frame{},CopyBytes{},UploadBytes{},RemainingUs{};
    bool Current{}; // host rechecks O02 + immutable manifest + visit
    U64 EstimateUs{}; // optional owner estimate for this section, else observed peak
};

template<unsigned N>
class TExchange
{
    static_assert(N && N<=16384);
    struct FLive { FKey Key{}; FRoom Cost{}; };
    enum class EPhase { Idle, Preparing, Submitting, Draining };
    std::array<FLive,N> Live{};
    EPhase Phase{};
    FLimits Limit;
    FRoom Total{},AfterFence{};
    FLive Next{};
    FGrant Pending{};
    unsigned Slot{},Done{};
    U64 Sequence{},LastFrame{},LongestUs{},TimeLeft{},Overruns{};
    const FPage* Source{}; // equality only, never dereference while on worker

    static FRoom Add(FRoom A,FRoom B) // called only after capacity check
    {
        return {A.Cpu+B.Cpu,A.Gpu+B.Gpu,A.Sections+B.Sections,A.ViewBatches+B.ViewBatches};
    }
    bool Match(FGrant G,EPhase P) const { return G.Serial && G==Pending && Phase==P; }
    void Drain(FRoom Target)
    {
        AfterFence=Target;
        Source=nullptr;
        Phase=EPhase::Draining;
    }

public:
    explicit TExchange(FLimits Caps) : Limit(Caps) {}
    TExchange(const TExchange&)=delete;
    TExchange& operator=(const TExchange&)=delete;
    FRoom Used() const { return Total; } // includes in-flight, cancelled and retiring
    bool Idle() const { return Phase==EPhase::Idle; }
    U64 PeakSubmitUs() const { return LongestUs; }
    U64 OverBudget() const { return Overruns; }
    bool Active(FKey K) const
    {
        if (!K.Valid()) return false;
        for (const auto& L:Live) if (L.Key==K) return true;
        return false;
    }
    // Total allowance for this owner, including all its current residents.
    // A pressure reduction below Used blocks additions. Never evict by view.
    void SetLimits(FLimits Caps) { Limit=Caps; }
    FLimits Available() const
    {
        const FRoom Maximum{Limit.MaxCpuBytes,Limit.MaxGpuBytes,Limit.MaxBatches,Limit.MaxViewBatches};
        const auto Left=Idle() ? Maximum.Less(Total) : FRoom{};
        return {Limit.MaxVertices,Limit.MaxIndices,Left.Sections,Left.ViewBatches,
                Left.Cpu,Left.Gpu,Limit.MaxCopyBytes,Limit.MaxUploadBytes};
    }

    // Plan with Available(), then recheck on the owner before the detached
    // worker emits the first mesh. Keep the page at the same stable address.
    std::optional<FGrant> Reserve(FKey K,const FPage& P)
    {
        if (!Idle() || !K.Valid() || Sequence==~U64(0) || P.Failure!=EFailure::None ||
            !P.BatchCount || P.BatchCount>MaxStems || !P.Cost.CpuBytes || !P.Cost.GpuBytes ||
            P.Cost.ActualVertices || P.Cost.ResidentCpuBytes>P.Cost.CpuBytes) return {};
        const auto Left=Available();
        if (P.BatchCount>Left.MaxBatches || P.Cost.ViewBatches>Left.MaxViewBatches ||
            P.Cost.CpuBytes>Left.MaxCpuBytes || P.Cost.GpuBytes>Left.MaxGpuBytes) return {};
        for (unsigned I=0; I<P.BatchCount; ++I)
        {
            const auto& B=P.Batches[I];
            if (B.CellX!=K.X || B.CellY!=K.Y || B.Vertices>Left.MaxVertices ||
                B.Indices>Left.MaxIndices || B.CopyBytes>Left.MaxCopyBytes ||
                B.UploadBytes>Left.MaxUploadBytes) return {};
        }
        unsigned Target=N;
        for (unsigned I=0; I<N; ++I)
        {
            const auto& A=Live[I].Key;
            if (A.Visit==K.Visit && A.X==K.X && A.Y==K.Y)
            {
                if (K.Revision<=A.Revision) return {};
                Target=I;
                break;
            }
            if (!A.Visit && Target==N) Target=I;
        }
        if (Target==N) return {};
        const FRoom Peak{P.Cost.CpuBytes,P.Cost.GpuBytes,P.BatchCount,unsigned(P.Cost.ViewBatches)};
        Next={K,Peak};
        Next.Cost.Cpu=P.Cost.ResidentCpuBytes;
        Slot=Target;
        AfterFence=Total; // cancellation leaves the old display intact
        Total=Add(Total,Peak);
        Pending={K,++Sequence};
        Source=&P;
        Done=0;
        Phase=EPhase::Preparing;
        return Pending;
    }

    // Only after worker completion, with a fresh grant for the exact frame.
    // Submit once, hidden, and always report the synchronous elapsed time.
    std::optional<unsigned> Submit(FGrant G,const FPage& P,FPulse Now)
    {
        const FRoom Maximum{Limit.MaxCpuBytes,Limit.MaxGpuBytes,Limit.MaxBatches,Limit.MaxViewBatches};
        if (!Match(G,EPhase::Preparing) || &P!=Source || !Now.Current || !P.Ready() ||
            Done>=P.BatchCount || Now.Frame<=LastFrame || !Now.RemainingUs ||
            Now.RemainingUs<(Now.EstimateUs ? Now.EstimateUs : LongestUs) || !Maximum.Fits(Total)) return {};
        const auto& B=P.Batches[Done];
        if (B.CopyBytes>Now.CopyBytes || B.UploadBytes>Now.UploadBytes ||
            B.CopyBytes>Limit.MaxCopyBytes || B.UploadBytes>Limit.MaxUploadBytes ||
            B.Vertices>Limit.MaxVertices || B.Indices>Limit.MaxIndices) return {};
        TimeLeft=Now.RemainingUs;
        LastFrame=Now.Frame;
        Phase=EPhase::Submitting;
        return Done;
    }
    bool Recorded(FGrant G,U64 ElapsedUs,bool Ok)
    {
        if (!Match(G,EPhase::Submitting)) return false;
        LongestUs=(std::max)(LongestUs,ElapsedUs);
        if (ElapsedUs>TimeLeft) ++Overruns;
        if (!Ok) Drain(AfterFence);
        else { ++Done; Phase=EPhase::Preparing; }
        return true;
    }

    // GT only, in the same non-reentrant handoff as the complete cell swap.
    // Proof includes current immutable membership, all required passes,
    // registration, bounds, safe coverage and unchanged physical support.
    bool Activate(FGrant G,const FPage& P,bool Proof)
    {
        if (!Match(G,EPhase::Preparing) || &P!=Source || !Proof || !P.Ready() || Done!=P.BatchCount)
            return false;
        const auto Retained=AfterFence.Less(Live[Slot].Cost);
        Live[Slot]=Next;
        Drain(Add(Retained,Next.Cost));
        return true;
    }
    bool Cancel(FGrant G)
    {
        if (!Match(G,EPhase::Preparing)) return false;
        Drain(AfterFence);
        return true;
    }
    std::optional<FGrant> Retire(FKey K,bool SafeReplacement)
    {
        if (!Idle() || !K.Valid() || !SafeReplacement || Sequence==~U64(0)) return {};
        for (auto& A:Live)
            if (A.Key==K)
            {
                Pending={K,++Sequence};
                Drain(Total.Less(A.Cost));
                A={};
                return Pending;
            }
        return {};
    }
    // Caller proves worker completion, upload and render fences, component
    // release and staging/scratch destruction. Retained pools need a separate
    // standing reservation. No timeouts or "probably finished" releases.
    bool Released(FGrant G,bool Fenced)
    {
        if (!Match(G,EPhase::Draining) || !Fenced) return false;
        Total=AfterFence;
        Pending={};
        Phase=EPhase::Idle;
        return true;
    }
};
}
