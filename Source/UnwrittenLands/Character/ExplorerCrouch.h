#pragma once

class ACharacter;

namespace ExplorerCrouch
{
    // Owner input only. CharacterMovement sends intent and owns all clearance.
    bool Toggle(ACharacter* Walker);
    void Cancel(ACharacter* Walker);
    // Includes pending entry and a blocked stand. Never force the larger capsule.
    bool Lowered(const ACharacter* Walker);
    // Local presentation sampled on the game thread from actual capsule state.
    double Amount(const ACharacter* Walker);
    // Centimetres in the capsule frame for a root-mounted, standing prop.
    double CarryZ(const ACharacter* Walker);
}
