#pragma once
#include "ProvinceCascade.h"
#include "WaterQuery.h"
#include "../Spindrift.h"

namespace Confluence::Cascade
{
// Consume only an admitted, complete pair of wet rows owned by this
// game-thread publication. Pin.Water and Pin.Query come from the same
// sample. An explicit withdrawal without a successor calls RetirePlunge(false).
// Refusing a candidate by itself leaves the previous selection in place.
template<class Read,class Current,class Publish>
Outcome PresentSelected(USpindrift& SprayOwner,const Terra::Province::Ground& Ground,
    Frame Selected,FGuid World,const Sheet::Feed& Flow,FVector Eye,double Humidity,
    const Read& Pin,const Current& Live,const Publish& Install)
{
    if (!IsInGameThread() || !IsValid(&SprayOwner) || !SprayOwner.IsRegistered())
        return Outcome::Refused;
    const TWeakObjectPtr<USpindrift> Owner(&SprayOwner);
    return Present(Ground,Selected,World,Flow,Eye,Humidity,Pin,Live,Install,
        [Owner,World,Key=Selected.Key](double Time,FVector View,FVector Lip,FVector Hit,
            FVector Incoming,double Rate,double Moisture,const FCoastalWater& Pool)->int32
        {
            auto* Active=Owner.Get();
            if (!Active || !Active->IsRegistered()) return 0;
            return Active->PlungeSpray(World,Key.Terrain,Key.Reach,Time,View,Lip,Hit,Incoming,
                                       Rate,Moisture,Pool);
        });
}
}
