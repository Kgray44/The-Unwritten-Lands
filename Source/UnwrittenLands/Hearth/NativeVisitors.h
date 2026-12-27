#pragma once

#include "Visitors.h"
#include "../Homestead/HomeRules.h"
#if __has_include("../Fellowship/ControllerVisit.h")
#include "../Fellowship/ControllerVisit.h"
#else
#include <Fellowship/ControllerVisit.h>
#endif

namespace Hearth
{
// Invoke inside Fellowship's authenticated read on the authority, before
// returning a private view to that controller. Never accept From from a
// client. Clear on a rejected read and clear locally on channel teardown.
template<class Owner>
RoomView VisitMill(const Fellowship::IVisitHost& Host,const Fellowship::Visit& Session,
                   Fellowship::Link From,const AHorizonController& Peer,const UHomestead& Homes,
                   const Links<FGuid>& Room,Owner& Contents)
{
    Fellowship::FLiveVisit Live;
    if (!IsInGameThread() || !Peer.HasAuthority() || Peer.GetNetMode()!=NM_ListenServer ||
        !Host.Resolve(Peer,From,Live) || !IsValid(Live.Land) || Live.Land!=&Homes.Island() ||
        Homes.GetWorld()!=Peer.GetWorld()) return {};
    return ObserveRoom<EHomeKind>(Session,From,Live.Rights,Live.World,Peer,*Live.Land,Homes,
        Room,Live.Land->GetActorLocation(),HomeRules::Bounds,Contents);
}
}
