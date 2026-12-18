#pragma once
#include <cmath>
#include <cstdint>

namespace Unwritten::Perception
{
// One GT tick, local to the current island. Seconds in, microseconds out.
// Only the optional editor diff uses these slots. No components or payloads.
struct FTileStages
{
    double Update{}, Retirement{}, Placement{}, Setup{}, Registration{}, Submission{};
    std::uint32_t Removed{}, Destroyed{}, Generated{}, Batches{}, Plants{}, Scans{}, Updates{};
};

class FTileClock
{
    enum class EStep { Empty, Tick, Remove, Generate, Configure, Register, Submit, Finished, Invalid };
    EStep Step{};
    std::uint64_t Frame{}, Sequence{};
    double Start{}, Last{}, Mark{};
    FTileStages Values{};

    bool At(EStep Expected, EStep Next, double Now)
    {
        if (Step!=Expected || !std::isfinite(Now) || Now<Last)
        {
            Step=EStep::Invalid;
            return false;
        }
        Step=Next;
        Last=Now;
        return true;
    }

public:
    void Begin(std::uint64_t Tick, double Now)
    {
        const bool Duplicate=Step!=EStep::Empty && Tick<=Frame;
        ++Sequence;
        Frame=Tick;
        Step=Duplicate || !std::isfinite(Now) || Now<0. ? EStep::Invalid : EStep::Tick;
        Start=Last=Now;
        Values={};
    }
    void Scan()
    {
        if (Step!=EStep::Tick || Values.Scans) Step=EStep::Invalid;
        Values.Scans=1;
    }
    void Removing(double Now)
    {
        if (At(EStep::Tick,EStep::Remove,Now)) Mark=Now;
    }
    void Removed(double Now, bool Destroyed)
    {
        if (!At(EStep::Remove,EStep::Tick,Now)) return;
        Values.Retirement+=(Now-Mark)*1.e6;
        ++Values.Removed;
        if (Destroyed) ++Values.Destroyed;
    }
    void Generating(double Now)
    {
        if (At(EStep::Tick,EStep::Generate,Now)) Mark=Now;
    }
    bool GeneratingAt(std::uint64_t Tick) const
    {
        return Step==EStep::Generate && Frame==Tick;
    }
    void Placed(double Now, std::uint32_t Population)
    {
        if (!At(EStep::Generate,Population ? EStep::Configure : EStep::Tick,Now)) return;
        if (Population>1440 || Values.Generated>=4) { Step=EStep::Invalid; return; }
        Values.Placement+=(Now-Mark)*1.e6;
        ++Values.Generated;
        if (Population) ++Values.Batches;
        Values.Plants+=Population;
        Mark=Now;
    }
    void Registering(double Now)
    {
        if (!At(EStep::Configure,EStep::Register,Now)) return;
        Values.Setup+=(Now-Mark)*1.e6;
        Mark=Now;
    }
    void Registered(double Now)
    {
        if (!At(EStep::Register,EStep::Submit,Now)) return;
        Values.Registration+=(Now-Mark)*1.e6;
        Mark=Now;
    }
    void Submitted(double Now)
    {
        if (At(EStep::Submit,EStep::Tick,Now)) Values.Submission+=(Now-Mark)*1.e6;
    }
    void End(double Now)
    {
        if (!At(EStep::Tick,EStep::Finished,Now)) return;
        Values.Updates=1;
        Values.Update=(Now-Start)*1.e6;
        if ((!Values.Scans && (Values.Generated || Values.Removed)) ||
            Values.Update>6.e7 || Values.Removed>176) Step=EStep::Invalid;
    }
    // AIsland runs at 10 Hz. The view family can observe the same
    // completed update repeatedly. Never charge the same work twice.
    bool Sample(std::uint64_t Tick, bool First, std::uint64_t& Prior, FTileStages& Out) const
    {
        Out={};
        if (Step==EStep::Empty) return Prior==0;
        if (Step!=EStep::Finished || Frame>Tick) return false;
        if (!First && Sequence==Prior) return Frame<Tick;
        if (!First && (Frame!=Tick || Sequence!=Prior+1)) return false;
        Prior=Sequence;
        if (Frame==Tick) Out=Values;
        return true;
    }
    const FTileStages* Read(std::uint64_t Tick) const
    {
        return Step==EStep::Finished && Tick==Frame ? &Values : nullptr;
    }
};
}
