#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace WildwoodStudio::WaveActionMaterialScope {
// Existing action master is the default. A separate exact experimental seam
// material is opt-in only through typed mapped-wave fixture admission.
inline bool SeamRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02MappedWaveSeam"));}
inline const TCHAR* MaterialPath(){
    return SeamRequested()?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveActionSeam.M_WildwoodStudioInlandWaterWaveActionSeam"):
        TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveAction.M_WildwoodStudioInlandWaterWaveAction");
}
}
