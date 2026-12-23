#pragma once

#include <array>
#include <cstdint>
#include <limits>

namespace Quartermaster
{
// Initial bank fixture only. The fixed stock and supports are not a global inventory
// or a live equipment import. The host owns world identity, range and permissions.
enum class Support : std::uint8_t { Pad, Hands, Bench, Crate, Drawer, Belt, Rail };
enum class Operation : std::uint8_t { PickUp, Deliver, BuildRail, HangLine, PutAway, TakeLine };
enum class Result : std::uint8_t { Applied, Replay, Conflict, Stale, Denied, Blocked, Invalid };
struct Access { bool Reachable; bool Authorized; bool TargetClear; };
struct Command
{
    std::uint64_t Id = 0;
    std::uint64_t Expected = 0;
    Operation Action = Operation::PickUp;
    bool operator==(const Command&) const = default;
};
struct State
{
    static constexpr std::size_t ReceiptCount = 32;
    std::uint32_t Format = 1;
    std::uint64_t Revision = 0;
    Support Crate = Support::Pad;
    Support Spare = Support::Crate;
    Support Line = Support::Belt;
    int LineMillimeters = 12000;
    bool Sealed = true;
    bool Inputs = true; // The one board and two pegs coexist until atomically incorporated.
    bool Rail = false;
    std::array<Command,ReceiptCount> Receipts{};
    bool operator==(const State&) const = default;
};

inline State MakeFirstDelivery() { return {}; }

inline bool ValidOperation(Operation Action)
{
    return static_cast<unsigned>(Action) <= static_cast<unsigned>(Operation::TakeLine);
}

inline bool Valid(const State& S)
{
    if (S.Format!=1 || S.LineMillimeters!=12000 || S.Inputs==S.Rail || S.Sealed!=S.Inputs ||
        (S.Line!=Support::Belt && S.Line!=Support::Rail) ||
        (S.Spare!=Support::Crate && S.Spare!=Support::Drawer) ||
        (S.Line==Support::Rail && !S.Rail) || (S.Spare==Support::Drawer && !S.Rail) ||
        S.Crate!=(S.Revision==0 ? Support::Pad : S.Revision==1 ? Support::Hands : Support::Bench) ||
        S.Rail!=(S.Revision>=3)) return false;
    const auto Count = S.Revision < State::ReceiptCount ? S.Revision : State::ReceiptCount;
    for (std::uint64_t I=0; I<Count; ++I)
    {
        const auto Index=S.Revision-Count+I;
        const auto& Receipt=S.Receipts[Index%State::ReceiptCount];
        if (!Receipt.Id || Receipt.Expected!=Index || !ValidOperation(Receipt.Action)) return false;
        if (I && S.Receipts[(Index-1)%State::ReceiptCount].Id>=Receipt.Id) return false;
    }
    for (std::uint64_t I=Count; I<State::ReceiptCount; ++I)
        if (S.Receipts[I]!=Command{}) return false;
    return true;
}

namespace Detail
{
// Restore first reverses a retained suffix, so its temporary baseline has
// no earlier receipt history. Public application validates full state.
inline Result ApplyTrusted(State& S, Command C, Access Facts)
{
    if (!C.Id || !ValidOperation(C.Action)) return Result::Invalid;
    if (!Facts.Authorized) return Result::Denied;
    for (const auto& R : S.Receipts)
        if (R.Id==C.Id) return R==C ? Result::Replay : Result::Conflict;
    const auto LastId=S.Revision ? S.Receipts[(S.Revision-1)%State::ReceiptCount].Id : 0;
    if (C.Expected!=S.Revision || C.Id<=LastId) return Result::Stale;
    if (!Facts.Reachable) return Result::Denied;
    if (!Facts.TargetClear) return Result::Blocked;
    if (S.Revision==std::numeric_limits<std::uint64_t>::max()) return Result::Invalid;

    State Next=S;
    switch (C.Action)
    {
    case Operation::PickUp:
        if (S.Crate!=Support::Pad) return Result::Blocked;
        Next.Crate=Support::Hands;
        break;
    case Operation::Deliver:
        if (S.Crate!=Support::Hands) return Result::Blocked;
        Next.Crate=Support::Bench;
        break;
    case Operation::BuildRail:
        if (S.Crate!=Support::Bench || !S.Sealed || !S.Inputs || S.Rail) return Result::Blocked;
        Next.Sealed=false;
        Next.Inputs=false;
        Next.Rail=true;
        break;
    case Operation::HangLine:
        if (!S.Rail || S.Line!=Support::Belt) return Result::Blocked;
        Next.Line=Support::Rail;
        break;
    case Operation::PutAway:
        if (S.Sealed || S.Crate!=Support::Bench || S.Spare!=Support::Crate) return Result::Blocked;
        Next.Spare=Support::Drawer;
        break;
    case Operation::TakeLine:
        if (S.Line!=Support::Rail) return Result::Blocked;
        Next.Line=Support::Belt;
        break;
    }
    Next.Receipts[S.Revision%State::ReceiptCount]=C;
    ++Next.Revision;
    S=Next;
    return Result::Applied;
}

}

inline Result Apply(State& S,Command C,Access Facts)
{
    if (!Valid(S)) return Result::Invalid;
    return Detail::ApplyTrusted(S,C,Facts);
}

// Never install a failed load. For untrusted save input, replay the full history
// while present; once aged out, prove the retained suffix against the final state.
inline Result Restore(const State& Saved, State& Out)
{
    if (!Valid(Saved)) return Result::Invalid;
    auto Start=Saved;
    const auto Count=Saved.Revision < State::ReceiptCount ? Saved.Revision : State::ReceiptCount;
    const auto First=Saved.Revision-Count;
    for (auto I=Saved.Revision; I>First; --I)
    {
        const auto C=Saved.Receipts[(I-1)%State::ReceiptCount];
        switch (C.Action)
        {
        case Operation::PickUp: if (Start.Crate!=Support::Hands) return Result::Invalid; Start.Crate=Support::Pad; break;
        case Operation::Deliver: if (Start.Crate!=Support::Bench) return Result::Invalid; Start.Crate=Support::Hands; break;
        case Operation::BuildRail:
            if (!Start.Rail || Start.Line!=Support::Belt || Start.Spare!=Support::Crate)
                return Result::Invalid;
            Start.Rail=false; Start.Inputs=true; Start.Sealed=true; break;
        case Operation::HangLine: if (Start.Line!=Support::Rail) return Result::Invalid; Start.Line=Support::Belt; break;
        case Operation::PutAway: if (Start.Spare!=Support::Drawer) return Result::Invalid; Start.Spare=Support::Crate; break;
        case Operation::TakeLine: if (Start.Line!=Support::Belt) return Result::Invalid; Start.Line=Support::Rail; break;
        }
    }
    Start.Revision=First;
    Start.Receipts={};
    if (!First && Start!=MakeFirstDelivery()) return Result::Invalid;
    for (auto I=First; I<Saved.Revision; ++I)
        if (Detail::ApplyTrusted(Start,Saved.Receipts[I%State::ReceiptCount],{true,true,true})!=Result::Applied)
            return Result::Invalid;
    if (Start!=Saved) return Result::Invalid;
    Out=Saved;
    return Result::Applied;
}
}
