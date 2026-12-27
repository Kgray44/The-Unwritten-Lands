#pragma once

#include "Arrangement.h"
#include "../Quartermaster/QuartermasterRecords.h"
#include <bit>

namespace Hearth
{
// Optional payload for the existing world transaction. No separate slot,
// global file, seat occupancy, invite, photo, clock or piece transform.
// Core supplies outer integrity and generation identity. Preserve unknown
// or unresolved records verbatim for recovery instead of replacing them.
constexpr unsigned RecordSize=4+8*16+1+12*(8+8+16+3+3*8);
using Record=std::array<Byte,RecordSize>;

inline bool Encode(const Arrangement& A,Record& Out)
{
    if (!WellFormed(A)) return false;
    Quartermaster::RecordDetail::Writer<RecordSize> W;
    auto WriteId=[&](Guid Id){ for (auto Word:Id) W.Put(Word,4); };
    W.Put(0x01314548,4); // HE1, version 1
    const auto& L=A.Room;
    for (auto Id:{L.World,L.Site,L.Door,L.Table,L.Window,L.Fire,L.Chairs[0],L.Chairs[1]}) WriteId(Id);
    W.Put(A.Count,1);
    for (unsigned I=0;I<A.Count;++I)
    {
        const auto& P=A.Items[I];
        W.Put(P.Item);
        W.Put(P.Under);
        WriteId(P.Base);
        W.Put(P.Socket,1);
        W.Put(Byte(P.How),1);
        W.Put(P.Draw,1);
        for (auto V:{P.At.X,P.At.Y,P.Angle}) W.Put(std::bit_cast<ItemId>(V));
    }
    if (!W.Valid) return false;
    Out=W.Finish();
    return true;
}

template<class Owner>
Result Restore(std::span<const Byte> Raw,const Links<Guid>& Expected,Owner& View,Arrangement& Out)
{
    if (Raw.size()!=RecordSize) return {};
    Quartermaster::RecordDetail::Reader R{Raw};
    if (R.Get(4)!=0x01314548) return {};
    auto ReadId=[&](){ Guid Id; for (auto& Word:Id) Word=std::uint32_t(R.Get(4)); return Id; };
    Arrangement A;
    A.Room={ReadId(),ReadId(),ReadId(),ReadId(),ReadId(),ReadId(),{ReadId(),ReadId()}};
    if (A.Room!=Expected) return {};
    A.Count=Byte(R.Get(1));
    if (A.Count>A.Items.size()) return {};
    for (unsigned I=0;I<A.Count;++I)
    {
        auto& P=A.Items[I];
        P.Item=R.Get();
        P.Under=R.Get();
        P.Base=ReadId();
        P.Socket=Byte(R.Get(1));
        P.How=Mount(R.Get(1));
        P.Draw=Byte(R.Get(1));
        P.At={std::bit_cast<double>(R.Get()),std::bit_cast<double>(R.Get())};
        P.Angle=std::bit_cast<double>(R.Get());
    }
    if (!R.Finish()) return {};
    Display Proof;
    const auto Checked=Arrange(A,View,Proof);
    if (Checked.Ready()) Out=A;
    return Checked;
}
}
