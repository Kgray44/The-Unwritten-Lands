#pragma once

#include "ExplorerIdentity.h"

namespace Identity::Portrait
{
// The existing three width settings all use Wren. IDs 3/4 are separately
// sculpted faces. Each has the same rig and a matching swept cut.
inline int Model(const FLook& Look)
{
    const int Shape=Look.Id[Face]<3 ? 0 : Look.Id[Face]-2;
    return Shape*2+(Look.Id[Cut]==3);
}

inline const TCHAR* Source(int ModelId)
{
    static const TCHAR* const Paths[]={
        TEXT("/Game/UnwrittenLands/Characters/Portrait/SM_WrenFace.SM_WrenFace"),
        TEXT("/Game/UnwrittenLands/Characters/Portrait/Identity/SM_WrenTuck.SM_WrenTuck"),
        TEXT("/Game/UnwrittenLands/Characters/Portrait/Identity/SM_KiteLoose.SM_KiteLoose"),
        TEXT("/Game/UnwrittenLands/Characters/Portrait/Identity/SM_KiteTuck.SM_KiteTuck"),
        TEXT("/Game/UnwrittenLands/Characters/Portrait/Identity/SM_CairnLoose.SM_CairnLoose"),
        TEXT("/Game/UnwrittenLands/Characters/Portrait/Identity/SM_CairnTuck.SM_CairnTuck")};
    return ModelId>=0 && ModelId<int(UE_ARRAY_COUNT(Paths)) ? Paths[ModelId] : nullptr;
}
}
