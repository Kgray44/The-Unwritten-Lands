#pragma once

#include "CoreMinimal.h"

class APlayerController;

// Presentation only. The field host owns selection, target, authorisation,
// history and the operation. A stroke is a receipt for a successful split.
namespace ExplorerCutter
{
    bool Equip(APlayerController& PC);
    bool Ready(APlayerController& PC);
    void Stow(APlayerController& PC);
    void Stroke(APlayerController& PC,const FVector& CutWorldCm);
}
