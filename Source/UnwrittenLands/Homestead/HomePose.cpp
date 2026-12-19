#include "HomePose.h"
#include "Homestead.h"
#include "../Horizon.h"
#include "../Equipment/FieldCamera.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"

bool ReadHomePose(const ACharacter& Walker,FHomePose& Out)
{
    Out={};
    const AGameStateBase* Clock=Walker.GetWorld()->GetGameState();
    const auto* Kit=Walker.FindComponentByClass<UFieldCamera>();
    if (!Clock || !Walker.GetPlayerState() || (Kit && Kit->CameraPhase()!=0) ||
        !Walker.GetCharacterMovement()->IsMovingOnGround() || Walker.GetVelocity().SizeSquared()>4.) return false;
    TActorIterator<AIsland> It(Walker.GetWorld());
    if (!It || !It->Ready) return false;
    const auto* Home=It->FindComponentByClass<UHomestead>();
    if (!Home || Home->State().World!=It->WorldId) return false;
    for (const auto& Use : Home->Uses)
    {
        const double Age=Clock->GetServerWorldTimeSeconds()-Use.Start;
        if (!Use.Player || Use.Player!=Walker.GetPlayerState() || Age<0. || Age>=Use.Duration ||
            !Home->State().Find(Use.Id) || !Use.StartPosition.Equals(Walker.GetActorLocation(),3.) ||
            (Use.StartForward|Walker.GetActorForwardVector())<.98) continue;
        Out={Use.Anchor,Use.Action,Use.Start,Use.Duration};
        return true;
    }
    return false;
}
