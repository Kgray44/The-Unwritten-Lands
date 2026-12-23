#pragma once
#include "CoreMinimal.h"

// Private observation, meaningful only together with the verified print's
// world. A zero member key is valid. Never persist the animal's location.
struct FFieldSighting
{
    uint32 Habitat=0;
    uint32 Member=0;
    uint8 Kind=0;

    bool Valid() const;
    FString Species() const;
    bool Individual() const;
};
