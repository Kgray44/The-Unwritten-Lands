#pragma once
#include "QuartermasterRecords.h"
#include <bit>
#include <cmath>
#include <limits>

namespace Quartermaster {
// One bounded immutable natural-source allocation page, not a world allocator,
// a source/material admission, harvestable object, or save owner. Core must
// reserve the range, map the intact world GUID to the existing domain World,
// and provide the complete occupied-ID set (excluding only this same grant).
constexpr std::size_t MaxNaturalSources=64,MaxNaturalOccupied=4096;
struct NaturalRecipeKey {
    std::int32_t Seed=0;
    std::uint32_t RadiusBits=0,ReliefBits=0;
    std::int32_t Version=0,ForestVersion=0,BankEdition=0;
    bool operator==(const NaturalRecipeKey&)const=default;
};
struct NaturalSourceContext {
    std::array<std::uint32_t,4> Guid{}; // exact Unreal FGuid A/B/C/D, never truncated
    std::uint64_t DomainWorld=0; // external authoritative association, not derived from Guid
    NaturalRecipeKey Recipe{};
    std::uint32_t AuthoredRevision=0,TerrainDigest=0,GeneratorRevision=0,Producer=0,GeneratorDigest=0;
    bool operator==(const NaturalSourceContext&)const=default;
};
struct NaturalSourceIdentity {
    std::uint64_t Parent=0,Event=0;
    std::uint32_t Ordinal=0; // unthinned ordinal, including zero
    bool operator==(const NaturalSourceIdentity&)const=default;
    bool operator<(const NaturalSourceIdentity& R)const{
        return Parent!=R.Parent?Parent<R.Parent:Event!=R.Event?Event<R.Event:Ordinal<R.Ordinal;
    }
};
struct NaturalSourceKey {
    NaturalSourceContext Context{};
    NaturalSourceIdentity Identity{};
    bool operator==(const NaturalSourceKey&)const=default;
};
struct NaturalSourceGrant {
    std::uint64_t Reservation=0,First=0;
    std::uint32_t Count=0; // exactly two reserved IDs per immutable source key
    bool operator==(const NaturalSourceGrant&)const=default;
};
struct NaturalSourceEntry {
    NaturalSourceIdentity Identity{};
    std::uint64_t SourceId=0,ItemId=0;
    bool operator==(const NaturalSourceEntry&)const=default;
};
struct NaturalSourceRegistry {
    NaturalSourceContext Context{};
    NaturalSourceGrant Grant{};
    std::size_t Count=0;
    std::array<NaturalSourceEntry,MaxNaturalSources> Entries{};
    bool operator==(const NaturalSourceRegistry&)const=default;
};
inline bool ValidNaturalSourceContext(const NaturalSourceContext& C)
{
    const float Radius=std::bit_cast<float>(C.Recipe.RadiusBits),Relief=std::bit_cast<float>(C.Recipe.ReliefBits);
    return std::any_of(C.Guid.begin(),C.Guid.end(),[](auto V){return V!=0;})&&C.DomainWorld&&
        std::isfinite(Radius)&&Radius>=256.f&&Radius<=1024.f&&std::isfinite(Relief)&&Relief>=10.f&&Relief<=150.f&&
        C.Recipe.Version>0&&C.Recipe.ForestVersion>=0&&C.Recipe.BankEdition>=0&&
        C.TerrainDigest&&C.GeneratorRevision&&C.Producer&&C.GeneratorDigest;
}
inline bool ValidNaturalSourceIdentity(const NaturalSourceIdentity& K){return K.Parent&&K.Event;}
inline bool NaturalGrantContains(const NaturalSourceGrant& G,std::uint64_t Id)
{
    return Id>=G.First&&Id-G.First<G.Count;
}
inline bool ValidNaturalSourceGrant(const NaturalSourceContext& C,const NaturalSourceGrant& G,std::size_t Count)
{
    return Count&&Count<=MaxNaturalSources&&G.Reservation&&G.First&&G.Count==Count*2&&
        G.First<=std::numeric_limits<std::uint64_t>::max()-(G.Count-1)&&
        G.Reservation!=C.DomainWorld&&!NaturalGrantContains(G,G.Reservation)&&!NaturalGrantContains(G,C.DomainWorld);
}
inline bool ValidNaturalSourceRegistry(const NaturalSourceRegistry& R)
{
    if(!ValidNaturalSourceContext(R.Context)||!ValidNaturalSourceGrant(R.Context,R.Grant,R.Count))return false;
    for(std::size_t I=0;I<R.Entries.size();++I){
        const auto& E=R.Entries[I];
        if(I>=R.Count){if(E!=NaturalSourceEntry{})return false;continue;}
        if(!ValidNaturalSourceIdentity(E.Identity)||NaturalGrantContains(R.Grant,E.Identity.Parent)||NaturalGrantContains(R.Grant,E.Identity.Event)||
           R.Grant.Reservation==E.Identity.Parent||R.Grant.Reservation==E.Identity.Event||(I&&!(R.Entries[I-1].Identity<E.Identity))||
           E.SourceId!=R.Grant.First+2*I||E.ItemId!=E.SourceId+1)return false;
        // One authoritative fall/deposit event cannot acquire two parents.
        for(std::size_t J=0;J<I;++J)if(R.Entries[J].Identity.Event==E.Identity.Event&&
            R.Entries[J].Identity.Parent!=E.Identity.Parent)return false;
    }
    return true;
}
enum class NaturalSourceRegistryResult : std::uint8_t {Applied,Replay,Denied,Invalid,Conflict};
inline NaturalSourceRegistryResult BuildNaturalSourceRegistry(const NaturalSourceContext& C,const NaturalSourceGrant& G,
    std::span<const NaturalSourceKey> Keys,std::span<const std::uint64_t> Occupied,bool Authorized,NaturalSourceRegistry& Out)
{
    using E=NaturalSourceRegistryResult;
    if(!Authorized)return E::Denied;
    if(!ValidNaturalSourceContext(C)||!ValidNaturalSourceGrant(C,G,Keys.size())||Occupied.size()>MaxNaturalOccupied)return E::Invalid;
    // Occupied is an exact externally reserved namespace view. Reject
    // duplicate/zero values rather than infer that a conflicting ID is ours.
    std::array<std::uint64_t,MaxNaturalOccupied> Used{};
    std::copy(Occupied.begin(),Occupied.end(),Used.begin());
    const auto End=Used.begin()+Occupied.size();
    std::sort(Used.begin(),End);
    if(std::find(Used.begin(),End,0)!=End||std::adjacent_find(Used.begin(),End)!=End)return E::Invalid;
    for(auto V:Occupied)if(NaturalGrantContains(G,V))return E::Conflict;
    NaturalSourceRegistry Next;Next.Context=C;Next.Grant=G;Next.Count=Keys.size();
    for(std::size_t I=0;I<Keys.size();++I){
        if(Keys[I].Context!=C||!ValidNaturalSourceIdentity(Keys[I].Identity))return E::Invalid;
        Next.Entries[I].Identity=Keys[I].Identity;
    }
    std::sort(Next.Entries.begin(),Next.Entries.begin()+Next.Count,[](const auto& A,const auto& B){return A.Identity<B.Identity;});
    for(std::size_t I=0;I<Next.Count;++I){
        Next.Entries[I].SourceId=G.First+2*I;Next.Entries[I].ItemId=Next.Entries[I].SourceId+1;
    }
    if(!ValidNaturalSourceRegistry(Next))return E::Invalid;
    // Canonical frozen page; order/residency never earns a new allocation.
    if(Out==NaturalSourceRegistry{}){Out=Next;return E::Applied;}
    if(!ValidNaturalSourceRegistry(Out))return E::Invalid;
    return Out==Next?E::Replay:E::Conflict;
}
enum class NaturalSourceLookupStatus : std::uint8_t {Invalid,Missing,Denied,Ready};
enum class NaturalSourceIdRole : std::uint8_t {Source,Item};
struct NaturalSourceLookup {
    NaturalSourceLookupStatus Status=NaturalSourceLookupStatus::Invalid;
    NaturalSourceKey Key{};
    std::uint64_t SourceId=0,ItemId=0;
};
inline NaturalSourceLookup ResolveNaturalSource(const NaturalSourceRegistry& R,const NaturalSourceKey& Key,bool Authorized)
{
    using E=NaturalSourceLookupStatus;
    if(!Authorized)return {E::Denied};
    if(!ValidNaturalSourceRegistry(R)||Key.Context!=R.Context||!ValidNaturalSourceIdentity(Key.Identity))return {};
    const auto End=R.Entries.begin()+R.Count;
    const auto It=std::lower_bound(R.Entries.begin(),End,Key.Identity,[](const auto& A,const auto& B){return A.Identity<B;});
    if(It==End||It->Identity!=Key.Identity)return {E::Missing};
    return {E::Ready,Key,It->SourceId,It->ItemId};
}
inline NaturalSourceLookup ReverseNaturalSource(const NaturalSourceRegistry& R,const NaturalSourceContext& C,
    std::uint64_t Id,NaturalSourceIdRole Role,bool Authorized)
{
    using E=NaturalSourceLookupStatus;
    if(!Authorized)return {E::Denied};
    if(!Id||!ValidNaturalSourceRegistry(R)||C!=R.Context||(Role!=NaturalSourceIdRole::Source&&Role!=NaturalSourceIdRole::Item))return {};
    if(!NaturalGrantContains(R.Grant,Id))return {E::Missing};
    const auto& P=R.Entries[std::size_t((Id-R.Grant.First)/2)];
    if(Id!=(Role==NaturalSourceIdRole::Source?P.SourceId:P.ItemId))return {E::Missing};
    return {E::Ready,{C,P.Identity},P.SourceId,P.ItemId};
}
// Optional fixed little-endian image for future aggregate owner commit.
// Original FGuid, recipe float bit patterns and all source keys are retained.
// Outer owner still owns integrity, reserved namespace and atomic persistence.
constexpr std::size_t NaturalContextBytes=4*4+8+6*4+5*4;
constexpr std::size_t NaturalGrantBytes=8+8+4,NaturalSourceEntryBytes=8+8+4+8+8;
constexpr std::size_t NaturalSourceRegistryBytes=4+NaturalContextBytes+NaturalGrantBytes+4+MaxNaturalSources*NaturalSourceEntryBytes;
using NaturalSourceRegistryRecord=std::array<std::uint8_t,NaturalSourceRegistryBytes>;
static_assert(NaturalSourceRegistryBytes==2400);
namespace NaturalSourceDetail {
template<class W> void PutContext(W& B,const NaturalSourceContext& C)
{
    for(auto V:C.Guid)B.Put(V,4);B.Put(C.DomainWorld);
    B.Put(std::bit_cast<std::uint32_t>(C.Recipe.Seed),4);B.Put(C.Recipe.RadiusBits,4);B.Put(C.Recipe.ReliefBits,4);
    for(auto V:{C.Recipe.Version,C.Recipe.ForestVersion,C.Recipe.BankEdition})B.Put(std::bit_cast<std::uint32_t>(V),4);
    for(auto V:{C.AuthoredRevision,C.TerrainDigest,C.GeneratorRevision,C.Producer,C.GeneratorDigest})B.Put(V,4);
}
inline NaturalSourceContext GetContext(RecordDetail::Reader& B)
{
    NaturalSourceContext C;
    for(auto& V:C.Guid)V=std::uint32_t(B.Get(4));C.DomainWorld=B.Get();
    C.Recipe.Seed=std::bit_cast<std::int32_t>(std::uint32_t(B.Get(4)));
    C.Recipe.RadiusBits=std::uint32_t(B.Get(4));C.Recipe.ReliefBits=std::uint32_t(B.Get(4));
    C.Recipe.Version=std::bit_cast<std::int32_t>(std::uint32_t(B.Get(4)));
    C.Recipe.ForestVersion=std::bit_cast<std::int32_t>(std::uint32_t(B.Get(4)));
    C.Recipe.BankEdition=std::bit_cast<std::int32_t>(std::uint32_t(B.Get(4)));
    C.AuthoredRevision=std::uint32_t(B.Get(4));C.TerrainDigest=std::uint32_t(B.Get(4));
    C.GeneratorRevision=std::uint32_t(B.Get(4));C.Producer=std::uint32_t(B.Get(4));C.GeneratorDigest=std::uint32_t(B.Get(4));return C;
}
}
inline NaturalSourceRegistryRecord EncodeNaturalSourceRegistry(const NaturalSourceRegistry& R)
{
    if(!ValidNaturalSourceRegistry(R))return {};
    RecordDetail::Writer<NaturalSourceRegistryBytes> B;B.Put(0x31534e51,4); // QNS1
    NaturalSourceDetail::PutContext(B,R.Context);
    B.Put(R.Grant.Reservation);B.Put(R.Grant.First);B.Put(R.Grant.Count,4);B.Put(R.Count,4);
    for(const auto& E:R.Entries){
        B.Put(E.Identity.Parent);B.Put(E.Identity.Event);B.Put(E.Identity.Ordinal,4);B.Put(E.SourceId);B.Put(E.ItemId);
    }
    return B.At==NaturalSourceRegistryBytes?B.Finish():NaturalSourceRegistryRecord{};
}
inline bool DecodeNaturalSourceRegistry(std::span<const std::uint8_t> Bytes,const NaturalSourceContext& C,
    const NaturalSourceGrant& G,std::span<const NaturalSourceKey> ExpectedKeys,
    std::span<const std::uint64_t> Occupied,bool Authorized,NaturalSourceRegistry& Out)
{
    if(!Authorized||Bytes.size()!=NaturalSourceRegistryBytes||!ValidNaturalSourceContext(C))return false;
    RecordDetail::Reader B{Bytes};if(B.Get(4)!=0x31534e51)return false;
    NaturalSourceRegistry R;R.Context=NaturalSourceDetail::GetContext(B);
    R.Grant={B.Get(),B.Get(),std::uint32_t(B.Get(4))};R.Count=std::size_t(B.Get(4));
    if(R.Context!=C||R.Grant!=G||!ValidNaturalSourceGrant(C,G,R.Count))return false;
    for(auto& E:R.Entries){
        E.Identity={B.Get(),B.Get(),std::uint32_t(B.Get(4))};E.SourceId=B.Get();E.ItemId=B.Get();
    }
    if(!B.Finish()||B.At!=Bytes.size()||!ValidNaturalSourceRegistry(R))return false;
    const auto Canonical=EncodeNaturalSourceRegistry(R);
    if(!std::equal(Bytes.begin(),Bytes.end(),Canonical.begin()))return false;
    // Restored bytes alone do not authorize a different canonical roster.
    // Compare against the independently admitted deterministic owner keys
    // and current other occupied IDs, including the actual reservation.
    NaturalSourceRegistry Expected;
    if(BuildNaturalSourceRegistry(C,G,ExpectedKeys,Occupied,Authorized,Expected)!=NaturalSourceRegistryResult::Applied||Expected!=R)return false;
    Out=R;return true;
}
}
