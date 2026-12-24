#pragma once
#include "CompassManual.h"

namespace CompassManualPages {
TSharedRef<SWidget> Laboratory(FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale);
TSharedRef<SWidget> Presets(TSharedRef<FCompassManualServices> Services,FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale);
TSharedRef<SWidget> Advisor(TSharedRef<FCompassManualServices> Services,FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale);
}
