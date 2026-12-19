#include "ReelStorage.h"
#include "../Horizon.h"
#include "Net/UnrealNetwork.h"

void AHorizonController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AHorizonController,ReelEquipment,COND_OwnerOnly);
}

bool AHorizonController::EnsureReel()
{
    if (!IsInGameThread() || !HasAuthority() || GetNetMode()!=NM_Standalone) return false;
    ReelHost::Kit Verified;
    if (!ReelHost::Legacy(ReelEquipment)) return ReelHost::Unpack(ReelEquipment,Verified);
    std::array<ReelHost::Id,9> Keys;
    for (auto& K:Keys) K=ReelHost::Fresh();
    return ReelHost::Pack(ReelHost::Kit::Issue(ReelHost::Fresh(),ReelHost::Fresh(),Keys),ReelEquipment);
}

bool AHorizonController::BookmarkReel(UWaymark& Mark)
{
    if (Refit || (GrappleTrial() && !EnsureReel())) return false;
    Mark.Reel=ReelEquipment;
    return true;
}

bool AHorizonController::CheckReelReturn(UWaymark& Mark)
{
    if (Refit || !HasAuthority() || GetNetMode()!=NM_Standalone) return false;
    if (ReelHost::Legacy(Mark.Reel)) return BookmarkReel(Mark);
    ReelHost::Kit Saved;
    if (!ReelHost::Unpack(Mark.Reel,Saved)) return false;
    // A return to an earlier location cannot mint a second copy, undo an
    // exchange, or recharge this traveller's device.
    if (ReelEquipment.Device==Mark.Reel.Device)
    {
        if (ReelEquipment.OwnerId!=Mark.Reel.OwnerId) return false;
        const double Remaining=ReelHost::Remaining(ReelEquipment.EnergyJ,Mark.Reel.EnergyJ);
        if (Mark.Reel.Revision<=ReelEquipment.Revision) Mark.Reel=ReelEquipment;
        Mark.Reel.EnergyJ=Remaining;
    }
    return true;
}
