#pragma once
#include "ReelRecord.h"
#include "ReelKit.h"

namespace ReelHost
{
inline uint64 Fresh()
{
    const FGuid Key=FGuid::NewGuid();
    return (uint64(Key.A)<<32)|Key.D;
}
inline bool Legacy(const FReelRecord& Data)
{
    return !Data.Format && !Data.OwnerId && !Data.Device && !Data.Revision &&
        !Data.Catalog && !Data.EnergyJ && Data.Items.IsEmpty();
}
inline bool Unpack(const FReelRecord& Data,Kit& Out)
{
    if (Data.Format!=1 || Data.Items.Num()!=9) return false;
    const auto At=[&](int32 I)
    {
        const auto& V=Data.Items[I];
        return R::Part{V.Instance,V.Definition,V.Version,V.AngleRad};
    };
    Kit Candidate{{Data.Device,Data.Revision,Data.OwnerId,Data.Catalog,
        At(0),At(1),At(2),At(3),Data.EnergyJ},{At(4),At(5),At(6),At(7),At(8)}};
    if (!Candidate.Valid()) return false;
    Out=Candidate;
    return true;
}
inline bool Pack(const Kit& Source,FReelRecord& Out)
{
    if (!Source.Valid()) return false;
    FReelRecord Next;
    const auto& B=Source.Installed;
    Next.Format=1;
    Next.Device=B.Device;
    Next.Revision=B.Revision;
    Next.OwnerId=B.Owner;
    Next.Catalog=B.CatalogVersion;
    Next.EnergyJ=B.EnergyJ;
    Next.Items.Reserve(9);
    for (const auto& Item:Source.Items())
    {
        auto& P=Next.Items.AddDefaulted_GetRef();
        P.Instance=Item.Instance;
        P.Definition=Item.Definition;
        P.Version=Item.Version;
        P.AngleRad=Item.AngleRad;
    }
    Out=MoveTemp(Next);
    return true;
}
}
