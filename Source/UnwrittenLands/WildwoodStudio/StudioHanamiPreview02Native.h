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
enum class EPreview02Survey{None,Forest,Field};
inline EPreview02Survey HanamiPreview02Survey(){
    if(!HanamiPreview02Scope()||!FApp::IsUnattended())return EPreview02Survey::None;
    static const auto Survey=[](){FString Value;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Survey="),Value))return EPreview02Survey::None;
        return Value==TEXT("forest")?EPreview02Survey::Forest:Value==TEXT("field")?EPreview02Survey::Field:EPreview02Survey::None;}();
    return Survey;
}
inline bool HanamiPreview02SurveyScope(){return HanamiPreview02Survey()!=EPreview02Survey::None;}
inline bool HanamiPreview02FieldSurvey(){return HanamiPreview02Survey()==EPreview02Survey::Field;}
inline bool HanamiPreview02LongWalk(){const TCHAR* Args=FCommandLine::Get();return HanamiPreview02Scope()&&FApp::IsUnattended()&&!HanamiPreview02SurveyScope()&&FParse::Param(Args,TEXT("WildwoodStudioCoverage"))&&FParse::Param(Args,TEXT("StudioHanamiWalk"));}
}
