// MSVC /TP /Zs with the editor module's definitions and generated includes.
// Instantiate owner boundaries only. This translation unit is never linked.
#include "../../Source/UnwrittenLands/Hearth/NativePassage.h"
#include "../../Source/UnwrittenLands/Hearth/NativeCurtain.h"
#include "../../Source/UnwrittenLands/Hearth/Table.h"
#include "../../Source/UnwrittenLands/Hearth/ArrangementRecord.h"
#include "../../Source/UnwrittenLands/Hearth/Evening.h"

namespace Hearth
{
struct FDisplayOwnerSyntax
{
    bool Matches(const Links<Guid>&) const;
    bool Measure(ItemId,Shape&) const;
    bool Clear(const Setting&,const Placed&) const;
    bool Resolve(Guid,Byte,Surface&) const;
    double Clearance(Box,double) const;
    Arrangement Current() const;
};

void CheckNativeRoom(UHomeBuilder& Builder,const UHomestead& Homes,const Links<FGuid>& Room,
                     FLevelPassage& Path,FDisplayOwnerSyntax& Items)
{
    RoomChecks<FLevelPassage> Live{Homes,Path};
    Seats<UHomeBuilder,FGuid,decltype(Live)> Actions{Builder,Room,Live};
    Obstacle Reason{};
    Actions.Interact(Actions.Inspect(&Reason));
    const auto Draft=PreviewChair(Builder,Homes,Room,Path);
    ConfirmChair(Builder,Homes,Room,Draft,Path);
    ConfirmTable<EHomeKind>(Builder,Homes,Room,Draft,Homes.Island().GetActorLocation(),
        HomeRules::Bounds,Path,Items,Items.Current());
}
}
