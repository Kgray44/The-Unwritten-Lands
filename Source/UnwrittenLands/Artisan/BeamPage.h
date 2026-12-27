#pragma once
#include "CoreMinimal.h"
#include "BeamStudy.h"

class SWidget;
namespace WayfinderII { struct FFieldInk; }

namespace Artisan
{
// Wayfinder pushes this content in the existing Field crafting focus scope.
// It supplies unit formatting, current availability, submit and back routing.
// Check reads the owner's cached local view. No world query in paint.
struct FBeamPageActions
{
    TFunction<FString(int32)> Length;
    TFunction<FString(const BeamStudy&)> Check;
    TFunction<BeamResult(const BeamStudy&)> Submit;
    TFunction<void()> Back;
};

TSharedRef<SWidget> MakeBeamPage(const WayfinderII::FFieldInk& Ink,const BeamStudy& Study,FBeamPageActions Actions);
}
