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
HanamiPreview02::GroupPhase HanamiPreview02GroupPhase();
bool HanamiPreview02StartGrouped(uint64 Frame);
bool HanamiPreview02AdvanceGrouped(HanamiPreview02::GroupPhase Expected,uint64 Frame);
inline bool HanamiPreview02GroupedScope(){return HanamiPreview02GroupPhase()!=HanamiPreview02::GroupPhase::None;}
inline EPreview02Survey HanamiPreview02Survey(){
    if(!HanamiPreview02Scope()||!FApp::IsUnattended())return EPreview02Survey::None;
    const auto GroupStage=HanamiPreview02GroupPhase();
    if(GroupStage!=HanamiPreview02::GroupPhase::None)return GroupStage==HanamiPreview02::GroupPhase::Forest?EPreview02Survey::Forest:GroupStage==HanamiPreview02::GroupPhase::Field?EPreview02Survey::Field:EPreview02Survey::None;
    static const auto Survey=[](){FString Value;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Survey="),Value))return EPreview02Survey::None;
        return Value==TEXT("forest")?EPreview02Survey::Forest:Value==TEXT("field")?EPreview02Survey::Field:EPreview02Survey::None;}();
    return Survey;
}
inline bool HanamiPreview02SurveyScope(){return HanamiPreview02Survey()!=EPreview02Survey::None;}
inline bool HanamiPreview02EyePair(){return HanamiPreview02SurveyScope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02EyePair"));}
// Game-thread only. No persistent exposure settings: ConfigureLightTransport
// owns each transient family. Epoch invalidates earlier renderer/meter history.
struct FPreview02EyePairState {bool Auto=false;uint32 Epoch=1;uint64 Start=0;};
inline FPreview02EyePairState Preview02EyePairState;
inline void SetPreview02EyePairAuto(bool Auto,uint64 Frame){
    check(IsInGameThread());if(!HanamiPreview02EyePair())return;
    Preview02EyePairState.Auto=Auto;++Preview02EyePairState.Epoch;Preview02EyePairState.Start=Frame+1;
}
inline bool HanamiPreview02FieldSurvey(){return HanamiPreview02Survey()==EPreview02Survey::Field;}
inline bool HanamiPreview02LongWalk(){
    const auto GroupStage=HanamiPreview02GroupPhase();
    if(GroupStage!=HanamiPreview02::GroupPhase::None)return GroupStage==HanamiPreview02::GroupPhase::Long;
    const TCHAR* Args=FCommandLine::Get();return HanamiPreview02Scope()&&FApp::IsUnattended()&&!HanamiPreview02SurveyScope()&&FParse::Param(Args,TEXT("WildwoodStudioCoverage"))&&FParse::Param(Args,TEXT("StudioHanamiWalk"));
}
}
