#pragma once

#include "CoreMinimal.h"

class APlayerController;

// One presentation for the current open run. No inventory, input or path edits.
// RunId is the stable run identity, not the changing pointer/interaction binding.
namespace ExplorerSpool
{
    bool Equip(APlayerController& PC,uint64 RunId,double RadiusCm,FLinearColor Jacket,double StockCm=2400.);
    // Measured total including the visible preview, in cm. Null until anchored.
    // EndWorldCm is copied immediately. Never add the hanging lead to paid stock.
    bool Feed(APlayerController& PC,uint64 RunId,double PaidCm,const FVector* EndWorldCm=nullptr);
    bool Ready(APlayerController& PC,uint64 RunId);
    void Stow(APlayerController& PC,uint64 RunId=0);
}
