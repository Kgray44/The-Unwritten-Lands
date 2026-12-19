#pragma once
#include "CoreMinimal.h"

class ACharacter;
struct FHomePose
{
    FTransform Anchor=FTransform::Identity;
    int32 Action=0; // 1 chair, 2 door pull
    double StartSeconds=0.;
    double Duration=0.;
};
bool ReadHomePose(const ACharacter& Walker,FHomePose& Out);
