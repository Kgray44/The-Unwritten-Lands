// Use the pinned Echoes overlay before the existing Unreal include paths.
#include "../../Source/UnwrittenLands/Fellowship/GuestSightUE.h"

void FellowshipSightSyntax(const Fellowship::IVisitHost& Host,const AHorizonController& PC,
    Fellowship::Link Owner,const Fellowship::Visit& Principal,const Echoes::Audience& Who,
    const Fellowship::Request& R,const Echoes::Site& Pin,const Echoes::FMillFixture& Kit)
{
    if (PC.GetNetMode()==NM_Client) Fellowship::FGuestSight::InView(PC,Kit,Pin);
    else Fellowship::FGuestSight::Inspect(Host,PC,Owner,Principal,Who,R,Pin,Kit);
}
