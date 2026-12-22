#pragma once
#include "StockLength.h"
#include <array>
#include <limits>

namespace Quartermaster
{
enum class ClaimStep : std::uint8_t { Reserve, Stage, Consume, Release, Retire };
enum class ClaimStatus : std::uint8_t { Reserved, Staged, Consumed };
enum class ClaimResult : std::uint8_t { Applied, Replay, Conflict, Denied, Stale, Unavailable, Invalid };
struct MaterialClaim
{
    std::uint64_t Id=0, Project=0, Piece=0;
    Segment Part{};
    ClaimStatus Status=ClaimStatus::Reserved;
    bool operator==(const MaterialClaim&) const = default;
};
struct ClaimOrder
{
    std::uint64_t World=0, Sequence=0, Revision=0, Project=0, Id=0;
    ClaimStep Step=ClaimStep::Reserve;
    std::uint64_t Piece=0;
    Segment Part{};
    bool operator==(const ClaimOrder&) const = default;
};
struct MaterialClaims
{
    static constexpr std::size_t Capacity=32;
    std::uint64_t World=0, Revision=0;
    ClaimOrder Last{};
    std::array<MaterialClaim,Capacity> Entries{};
    bool operator==(const MaterialClaims&) const = default;
};
inline MaterialClaims NewClaims(std::uint64_t World) { MaterialClaims S; S.World=World; return S; }
inline bool Overlap(Segment A,Segment B) { return A.Begin<B.End && B.Begin<A.End; }
inline bool HasLength(Segment A) { return A.Begin>=0 && A.End>A.Begin; }

inline bool ValidClaimOrder(const ClaimOrder& C)
{
    if (!C.Id || !C.Project || !C.Sequence || !C.World ||
        static_cast<unsigned>(C.Step)>static_cast<unsigned>(ClaimStep::Retire)) return false;
    if (C.Step==ClaimStep::Reserve || C.Step==ClaimStep::Retire) return C.Piece && HasLength(C.Part);
    return !C.Piece && C.Part==Segment{};
}
inline bool ValidClaims(const MaterialClaims& S)
{
    if (!S.World || (!S.Revision && S.Last!=ClaimOrder{})) return false;
    if (S.Revision && (!ValidClaimOrder(S.Last) || S.Last.World!=S.World ||
        S.Last.Revision!=S.Revision-1 || S.Last.Sequence<S.Revision)) return false;
    bool LatestFound=false;
    for (std::size_t I=0; I<S.Entries.size(); ++I)
    {
        const auto& C=S.Entries[I];
        if (!C.Id)
        {
            if (C!=MaterialClaim{}) return false;
            continue;
        }
        if (!S.Revision || !C.Project || !C.Piece || !HasLength(C.Part) ||
            static_cast<unsigned>(C.Status)>static_cast<unsigned>(ClaimStatus::Consumed)) return false;
        if (C.Id==S.Last.Id)
        {
            LatestFound=true;
            if (C.Project!=S.Last.Project || (S.Last.Step==ClaimStep::Release || S.Last.Step==ClaimStep::Retire)) return false;
            if (S.Last.Step==ClaimStep::Reserve && (C.Status!=ClaimStatus::Reserved ||
                C.Piece!=S.Last.Piece || C.Part!=S.Last.Part)) return false;
            if (S.Last.Step==ClaimStep::Stage && C.Status!=ClaimStatus::Staged) return false;
            if (S.Last.Step==ClaimStep::Consume && C.Status!=ClaimStatus::Consumed) return false;
        }
        for (std::size_t J=0; J<I; ++J)
        {
            const auto& P=S.Entries[J];
            if (P.Id==C.Id || (P.Piece==C.Piece && Overlap(P.Part,C.Part))) return false;
        }
    }
    return !S.Revision || LatestFound==(S.Last.Step!=ClaimStep::Release && S.Last.Step!=ClaimStep::Retire);
}

// Caller owns authorization and the current stock/record revision. The stock
// view excludes these claims, which this component checks separately.
inline bool CanAllocate(std::span<const StockPiece> Stock,std::uint64_t Id,Segment Part)
{
    if (Stock.size()>256) return false;
    const StockPiece* Source=nullptr;
    for (const auto& Piece: Stock) if (Piece.Id==Id)
    {
        if (Source) return false;
        Source=&Piece;
    }
    if (!Source || Source->Protected || !Source->LocalAndAllowed ||
        Part.End>Source->LengthMm || Source->Held.size()>128) return false;
    std::int64_t Prev=0;
    for (const auto& Other:Source->Held)
    {
        if (!HasLength(Other) || Other.Begin<Prev || Other.End>Source->LengthMm || Overlap(Other,Part))
            return false;
        Prev=Other.End;
    }
    return true;
}

// The Core transaction supplies verified evidence that the exact consumed
// source no longer exists, its disposition receipt is durable and no active
// operation relies on this retained entry. A local search alone is not proof.
struct ClaimRetirement
{
    std::uint64_t World=0,Project=0,Claim=0,Piece=0;
    Segment Part{};
    std::uint64_t ConsumedSequence=0,Receipt=0;
    bool SourceRetired=false,ReceiptDurable=false,NoActiveReferences=false;
};
inline ClaimResult UpdateClaims(MaterialClaims& S,ClaimOrder C,std::span<const StockPiece> Stock,bool Authorized,
    const ClaimRetirement* Proof=nullptr)
{
    if (!ValidClaims(S) || !ValidClaimOrder(C)) return ClaimResult::Invalid;
    if (!Authorized || C.World!=S.World) return ClaimResult::Denied;
    if(C.Step==ClaimStep::Retire && (!Proof||Proof->World!=C.World||Proof->Project!=C.Project||
        Proof->Claim!=C.Id||Proof->Piece!=C.Piece||Proof->Part!=C.Part||!Proof->Receipt||
        !Proof->ConsumedSequence||Proof->ConsumedSequence>=C.Sequence||!Proof->SourceRetired||
        !Proof->ReceiptDurable||!Proof->NoActiveReferences))return ClaimResult::Denied;
    if (C.Sequence==S.Last.Sequence) return C==S.Last ? ClaimResult::Replay : ClaimResult::Conflict;
    if (C.Revision!=S.Revision || C.Sequence<S.Last.Sequence) return ClaimResult::Stale;
    if (S.Revision==std::numeric_limits<std::uint64_t>::max()) return ClaimResult::Invalid;
    MaterialClaims Next=S;
    MaterialClaim* Match=nullptr;
    MaterialClaim* Vacancy=nullptr;
    for (auto& Existing:Next.Entries)
    {
        if (Existing.Id==C.Id) Match=&Existing;
        if (!Existing.Id && !Vacancy) Vacancy=&Existing;
    }
    if (Match && Match->Project!=C.Project) return ClaimResult::Denied;
    switch (C.Step)
    {
    case ClaimStep::Reserve:
        if (Match || !Vacancy || !CanAllocate(Stock,C.Piece,C.Part)) return ClaimResult::Unavailable;
        for (const auto& Existing:Next.Entries)
            if (Existing.Piece==C.Piece && Overlap(Existing.Part,C.Part)) return ClaimResult::Unavailable;
        *Vacancy={C.Id,C.Project,C.Piece,C.Part,ClaimStatus::Reserved};
        break;
    case ClaimStep::Stage:
        if (!Match || Match->Status!=ClaimStatus::Reserved ||
            !CanAllocate(Stock,Match->Piece,Match->Part)) return ClaimResult::Unavailable;
        Match->Status=ClaimStatus::Staged;
        break;
    case ClaimStep::Consume:
        if (!Match || Match->Status!=ClaimStatus::Staged ||
            !CanAllocate(Stock,Match->Piece,Match->Part)) return ClaimResult::Unavailable;
        Match->Status=ClaimStatus::Consumed;
        break;
    case ClaimStep::Release:
        if (!Match || Match->Status==ClaimStatus::Consumed) return ClaimResult::Unavailable;
        *Match={};
        break;
    case ClaimStep::Retire:
        if (!Match || Match->Status!=ClaimStatus::Consumed || Match->Piece!=C.Piece || Match->Part!=C.Part ||
            Proof->ConsumedSequence>S.Last.Sequence || Stock.size()>256)return ClaimResult::Unavailable;
        if(S.Last.Step==ClaimStep::Consume&&S.Last.Id==C.Id&&S.Last.Sequence!=Proof->ConsumedSequence)return ClaimResult::Unavailable;
        for(const auto& P:Stock)if(P.Id==C.Piece)return ClaimResult::Unavailable;
        for(const auto& E:Next.Entries)if(E.Piece==C.Piece&&E.Status!=ClaimStatus::Consumed)return ClaimResult::Unavailable;
        *Match={};
        break;
    }
    Next.Last=C;
    ++Next.Revision;
    S=Next;
    return ClaimResult::Applied;
}

constexpr std::size_t ClaimRecordSize=4+16+65+41*MaterialClaims::Capacity;
using ClaimRecord=std::array<std::uint8_t,ClaimRecordSize>;
inline ClaimRecord EncodeClaims(const MaterialClaims& S)
{
    ClaimRecord R{};
    std::size_t At=0;
    const auto Put=[&](std::uint64_t V,unsigned N=8)
    {
        for (unsigned I=0; I<N; ++I) R[At++]=static_cast<std::uint8_t>(V>>(8*I));
    };
    Put(0x32434d51,4); // QMC2: retire command; legacy QMC1 reader retained
    Put(S.World); Put(S.Revision);
    const auto& C=S.Last;
    Put(C.World); Put(C.Sequence); Put(C.Revision); Put(C.Project); Put(C.Id);
    Put(static_cast<unsigned>(C.Step),1); Put(C.Piece);
    Put(static_cast<std::uint64_t>(C.Part.Begin)); Put(static_cast<std::uint64_t>(C.Part.End));
    for (const auto& E:S.Entries)
    {
        Put(E.Id); Put(E.Project); Put(E.Piece);
        Put(static_cast<std::uint64_t>(E.Part.Begin)); Put(static_cast<std::uint64_t>(E.Part.End));
        Put(static_cast<unsigned>(E.Status),1);
    }
    return R;
}
inline bool DecodeClaims(std::span<const std::uint8_t> R,std::uint64_t World,MaterialClaims& S)
{
    if (R.size()!=ClaimRecordSize) return false;
    std::size_t At=0;
    const auto Get=[&](unsigned N=8)
    {
        std::uint64_t V=0;
        for (unsigned I=0; I<N; ++I) V|=std::uint64_t(R[At++])<<(8*I);
        return V;
    };
    const auto ReadPart=[&](Segment& Into)
    {
        const auto A=Get(), B=Get(), Max=static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (A>Max || B>Max) return false;
        Into={static_cast<std::int64_t>(A),static_cast<std::int64_t>(B)};
        return true;
    };
    const auto Magic=Get(4);
    if (!World || (Magic!=0x31434d51 && Magic!=0x32434d51) || Get()!=World) return false;
    auto Next=NewClaims(World);
    Next.Revision=Get();
    auto& C=Next.Last;
    C.World=Get(); C.Sequence=Get(); C.Revision=Get(); C.Project=Get(); C.Id=Get();
    C.Step=static_cast<ClaimStep>(Get(1)); C.Piece=Get();
    if(Magic==0x31434d51 && C.Step==ClaimStep::Retire)return false;
    if (!ReadPart(C.Part)) return false;
    for (auto& E:Next.Entries)
    {
        E.Id=Get(); E.Project=Get(); E.Piece=Get();
        if (!ReadPart(E.Part)) return false;
        E.Status=static_cast<ClaimStatus>(Get(1));
    }
    if (!ValidClaims(Next)) return false;
    S=Next;
    return true;
}
}
