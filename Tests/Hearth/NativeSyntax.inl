// MSVC /TP /Zs with the editor module's definitions and generated includes.
// Instantiate owner boundaries only. This translation unit is never linked.
#include "../../Source/UnwrittenLands/Hearth/NativePassage.h"
#include "../../Source/UnwrittenLands/Hearth/NativeCurtain.h"
#include "../../Source/UnwrittenLands/Hearth/Table.h"
#include "../../Source/UnwrittenLands/Hearth/ArrangementRecord.h"
#include "../../Source/UnwrittenLands/Hearth/Evening.h"
#ifdef HEARTH_TOUCHSTONE
#include <Touchstone/NativeUse.h>
#endif
#ifdef HEARTH_FELLOWSHIP
#include "../../Source/UnwrittenLands/Hearth/NativeVisitors.h"
#endif

namespace Hearth
{
#ifdef HEARTH_TOUCHSTONE
void CheckFieldUse(AHorizonController& PC,UHomeBuilder& Builder,const UHomestead& Homes,
                   const Links<FGuid>& Room,FLevelPassage& Path,Touchstone::FFieldRoute& Route,
                   Touchstone::Context Input,FKey Binding,Touchstone::Id Object,
                   const Touchstone::FLooseSource& Bank)
{
    RoomChecks<FLevelPassage> Live{Homes,Path};
    Seats<UHomeBuilder,FGuid,decltype(Live)> Actions{Builder,Room,Live};
    const auto Read=[&]{ return Touchstone::FFieldSample::Read(PC,Input,Binding,Actions,Object,Bank); };
    const auto Frame=Read();
    const auto Cue=Route.Draw(PC,Frame);
    if (Route.Press(Frame,Cue.Physical,1)==Touchstone::Edge::Locked)
        Route.Commit(Read(),Cue.Physical,Actions);
}
#endif

struct FDisplayOwnerSyntax
{
    bool Matches(const Links<Guid>&) const;
    bool Measure(ItemId,Shape&) const;
    bool Clear(const Setting&,const Placed&) const;
    bool Resolve(Guid,Byte,Surface&) const;
    double Clearance(Box,double) const;
    Arrangement Current() const;
#ifdef HEARTH_FELLOWSHIP
    int Serial() const;
    Fellowship::Key Generation() const;
    Fellowship::Key SiteKey(Guid) const;
    Appearance PublicLook(ItemId,Fellowship::Link) const;
#endif
};

#ifdef HEARTH_FELLOWSHIP
RoomView CheckVisitor(const Fellowship::IVisitHost& Host,const Fellowship::Visit& Visit,
                      Fellowship::Link Guest,const AHorizonController& PC,const UHomestead& Homes,
                      const Links<FGuid>& Room,FDisplayOwnerSyntax& Items)
{
    return VisitMill(Host,Visit,Guest,PC,Homes,Room,Items);
}
#endif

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
