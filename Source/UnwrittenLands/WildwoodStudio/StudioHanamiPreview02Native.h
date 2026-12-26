#pragma once
#include "StudioHanamiPreview02Contract.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio {
inline constexpr TCHAR HanamiPreview02Option[]=TEXT("HanamiPrivatePreview02");
inline bool HanamiPreview02Requested(){FString Value;return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02"))||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02="),Value);}
HanamiPreview02::Mask HanamiPreview02Mask();
inline bool HanamiPreview02Scope(){return HanamiPreview02Mask()!=HanamiPreview02::Off;}
inline bool HanamiPreview02Has(HanamiPreview02::Feature Id){return HanamiPreview02::Has(HanamiPreview02Mask(),Id);}
inline bool HanamiPreview02LongWalk(){const TCHAR* Args=FCommandLine::Get();return HanamiPreview02Scope()&&FApp::IsUnattended()&&FParse::Param(Args,TEXT("WildwoodStudioCoverage"))&&FParse::Param(Args,TEXT("StudioHanamiWalk"));}
}
