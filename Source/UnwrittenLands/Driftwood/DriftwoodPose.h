#pragma once
#include "CoreMinimal.h"
class ACharacter;

// World cm. Seat +X forward, +Z up. Grips +Z to T-handle, +X blade normal.
struct FDriftwoodPose
{
    FTransform Seat, LeftGrip, RightGrip;
    double StartSeconds=0., Duration=0., Progress=0.;
    double SeatOffsetCm=0.;
    double Lean=0., Reach=0.;
    int32 Side=1, Direction=0;
    double WindUp=0., Press=0., FollowThrough=0., FreeHand=0.;
    double GripSide=1.; // continuous port (-1) to starboard (+1) hand exchange
};
bool ReadDriftwoodPose(const ACharacter& Walker,FDriftwoodPose& Out);
