#pragma once
#include "Interior.h"
#if __has_include("../Architect/MillSeats.h") && __has_include("../Architect/Repair.h")
#include "../Architect/MillSeats.h"
#include "../Architect/Repair.h"

namespace Echoes
{
// Joint preflight for Continuum's staged generation, before mounting.
// Core supplies the pinned datum, measured stock and confirmed transverse
// offset from the accepted proposal. Never move a saved beam to make it fit.
// Homestead still owns the live support, collision and occupancy decision.
template<class Repair,class Pieces>
std::optional<Visit> RestoredBay(const Site& Pin,const Repair& R,const Receipt& Link,
                                 const Pieces& Homes,Architect::Survey Survey,int AcrossMm)
{
    const auto View=Revisit(Pin.Past,R,Link);
    if (!View || !Architect::SameBay(Survey,R.Site)) return {};
    const auto Kit=Interior(Pin,*View);
    if (!Architect::ReadSeats(Pin,Kit,Survey) ||
        Architect::Anchors(Survey,Homes,R.Accepted.PieceId,AcrossMm)!=Architect::Block::Clear) return {};
    if (View->Beam.State==Origin::Installed &&
        (Survey.Delivered!=Quartermaster::ItemRef{R.Delivered.Item,R.Delivered.History} ||
         Architect::RoomClearance(Kit,Survey,{Survey.Stock,AcrossMm})!=Architect::Block::Clear)) return {};
    return View;
}
}
#endif
