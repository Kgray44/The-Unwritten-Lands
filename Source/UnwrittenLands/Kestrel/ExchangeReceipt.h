#pragma once
#include "PartExchangeCustody.h"
namespace Kestrel
{
struct ExchangeReceipt
{
    std::uint64_t World=0,Rig=0,BeforeRevision=0,Transaction=0,Sequence=0;
    Assembly Next{};
    std::size_t Count=0;
    std::array<ComponentExchangeEvidence,6> Custody{};
};
inline bool ValidExchangeReceipt(const ExchangeReceipt& R)
{
    if(!R.World||!R.Rig||!R.BeforeRevision||R.BeforeRevision==UINT64_MAX||!R.Transaction||!R.Sequence||
       !Derive(R.Next).Valid||R.Next.World!=R.World||R.Next.Id!=R.Rig||R.Next.Revision!=R.BeforeRevision+1||
       !R.Count||R.Count>R.Custody.size())return false;
    std::array<std::uint64_t,24> Histories{};std::size_t N=0;
    for(std::size_t I=0;I<R.Count;++I){
        const auto& F=R.Custody[I];if(!F.OwnerVerified||!F.Receipt||F.World!=R.World||F.Rig!=R.Rig||
            F.AssemblyRevision!=R.BeforeRevision||F.Sequence!=R.Sequence||F.InstalledBefore.Item!=F.ReturnedAfter.Item||
            F.IncomingBefore.Item!=F.InstalledAfter.Item||F.InstalledBefore.Item==F.IncomingBefore.Item)return false;
        bool Present=false;
        for(const auto& P:R.Next.Parts){
            if(P.Id==F.ReturnedAfter.Item)return false;
            if(P.Id==F.InstalledAfter.Item&&P.Role==F.Role)Present=true;
        }
        if(!Present)return false;
        for(std::size_t J=0;J<I;++J)if(R.Custody[J].Role==F.Role)return false;
        for(const auto Ref:{F.InstalledBefore,F.IncomingBefore,F.ReturnedAfter,F.InstalledAfter}){
            if(!Ref.Item||!Ref.History||std::find(Histories.begin(),Histories.begin()+N,Ref.History)!=Histories.begin()+N)return false;
            Histories[N++]=Ref.History;
        }
    }
    return true;
}
inline ExchangeReceipt MakeExchangeReceipt(const Assembly& A,const AssemblyEdit& E,EditAccess Access,
    std::span<const ComponentExchangeEvidence> Evidence,std::uint64_t Transaction)
{
    const auto Bound=BindAssemblyExchange(A,E,Access,Evidence);
    if(Bound.Status!=EditResult::Ready||!Transaction)return {};
    ExchangeReceipt R{A.World,A.Id,A.Revision,Transaction,E.Sequence,Bound.Next,Bound.Count,Bound.Custody};
    return ValidExchangeReceipt(R)?R:ExchangeReceipt{};
}
// Fixed word image for atomic save-owner transaction with separate actual
// custody receipts; the checksum detects ordinary corruption, not malicious
// modification. Only the owner can confirm actual events and commit.
using ExchangePacket=std::array<std::uint64_t,212>;
inline ExchangePacket EncodeExchangeReceipt(const ExchangeReceipt& R)
{
    if(!ValidExchangeReceipt(R))return {};
    ExchangePacket P{};std::size_t I=0;
    const auto Put=[&](auto V){P[I++]=static_cast<std::uint64_t>(V);};
    Put(0x3158454b);Put(R.World);Put(R.Rig);Put(R.BeforeRevision);Put(R.Transaction);Put(R.Sequence);Put(R.Count);
    for(auto V:EncodeAssembly(R.Next))Put(V);
    for(std::size_t J=0;J<6;++J){
        if(J<R.Count){
            const auto& E=R.Custody[J];Put(E.Receipt);Put(static_cast<unsigned>(E.Role));
            for(auto Ref:{E.InstalledBefore,E.IncomingBefore,E.ReturnedAfter,E.InstalledAfter}){Put(Ref.Item);Put(Ref.History);}
        }else for(int K=0;K<10;++K)Put(0);
    }
    if(I!=P.size()-1)return {};
    P.back()=SnapshotChecksum({P.data(),P.size()-1});return P;
}
inline bool DecodeExchangeReceipt(const ExchangePacket& P,std::uint64_t World,std::uint64_t Rig,ExchangeReceipt& Out)
{
    if(!World||!Rig||P[0]!=0x3158454b||P[1]!=World||P[2]!=Rig||!P[3]||P[3]==UINT64_MAX||
       P[6]>6||P.back()!=SnapshotChecksum({P.data(),P.size()-1}))return false;
    ExchangeReceipt R;R.World=World;R.Rig=Rig;R.BeforeRevision=P[3];R.Transaction=P[4];R.Sequence=P[5];R.Count=static_cast<std::size_t>(P[6]);
    std::size_t I=7;AssemblyPacket A{};for(auto& V:A)V=P[I++];
    if(!DecodeAssembly(A,World,Rig,R.BeforeRevision+1,R.Next))return false;
    for(std::size_t J=0;J<6;++J){
        if(J>=R.Count){for(int K=0;K<10;++K)if(P[I++])return false;continue;}
        auto& E=R.Custody[J];E.World=World;E.Rig=Rig;E.AssemblyRevision=R.BeforeRevision;E.Sequence=R.Sequence;E.Receipt=P[I++];
        const auto Role=P[I++];if(Role>static_cast<unsigned>(PartRole::Harness))return false;
        E.Role=static_cast<PartRole>(Role);E.InstalledBefore={P[I],P[I+1]};I+=2;E.IncomingBefore={P[I],P[I+1]};I+=2;
        E.ReturnedAfter={P[I],P[I+1]};I+=2;E.InstalledAfter={P[I],P[I+1]};I+=2;E.OwnerVerified=true;
    }
    if(I!=P.size()-1||!ValidExchangeReceipt(R))return false;
    Out=R;return true;
}
enum class ExchangeReadback:std::uint8_t{Exact,Historical,Conflict,Invalid,Denied};
inline ExchangeReadback ReadExchangeReceipt(const ExchangeReceipt& R,const Assembly& Current,bool OwnerVerified)
{
    if(!OwnerVerified)return ExchangeReadback::Denied;
    if(!ValidExchangeReceipt(R)||!Derive(Current).Valid)return ExchangeReadback::Invalid;
    if(Current.World!=R.World||Current.Id!=R.Rig||Current.Revision<R.Next.Revision)return ExchangeReadback::Conflict;
    if(Current.Revision>R.Next.Revision)return ExchangeReadback::Historical;
    return EncodeAssembly(Current)==EncodeAssembly(R.Next)?ExchangeReadback::Exact:ExchangeReadback::Conflict;
}
}
