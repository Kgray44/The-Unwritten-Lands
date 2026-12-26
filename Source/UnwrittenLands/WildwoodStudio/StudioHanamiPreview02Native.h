#pragma once
#include "StudioHanamiPreview02Contract.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
namespace WildwoodStudio {
inline constexpr TCHAR HanamiPreview02Option[]=TEXT("HanamiPrivatePreview02");
inline constexpr TCHAR HanamiPreview04Option[]=TEXT("HanamiPrivatePreview04");
inline constexpr TCHAR HanamiPreview05Option[]=TEXT("HanamiPrivatePreview05");
inline bool HanamiPreview05Requested(){FString Value;return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview05"))||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview05="),Value);}
bool HanamiPreview05Owner();
uint32 HanamiPreview05ExpectedGeometry();
bool HanamiPreview05BrackenD();
inline bool HanamiPreview05Smoke(){return HanamiPreview05Owner()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview05Smoke"));}
inline bool HanamiPreview04Requested(){FString Value;return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview04"))||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview04="),Value);}
bool HanamiPreview04Owner();
inline bool HanamiPreview04Smoke(){return HanamiPreview04Owner()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview04Smoke"));}
inline bool HanamiReviewedOwner(){return HanamiPreview04Owner()||HanamiPreview05Owner();}
inline bool HanamiReviewedOwnerSmoke(){return HanamiPreview04Smoke()||HanamiPreview05Smoke();}
inline bool HanamiPreview02Requested(){FString Value;return HanamiPreview05Requested()||HanamiPreview04Requested()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02"))||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02="),Value);}
// Owner recipe is fixed at compile time. This is not a general flag override.
// At explicit production callsites only, old fixtures keep exact raw behavior.
inline bool HanamiOwnerProductionFlag(const TCHAR* Exact){
    if(!HanamiPreview05Requested())return FParse::Param(FCommandLine::Get(),Exact);
    if(!HanamiPreview05Owner())return false;
    const FString Name(Exact);
    return Name==TEXT("StudioHanamiPreview02DetachedPetalsFuller")||
        Name==TEXT("StudioHanamiPreview02DielectricWater")||
        Name==TEXT("StudioHanamiPNConnectedInfill")||
        Name==TEXT("StudioHanamiWildGrassHighArea")||
        Name==TEXT("StudioHanamiWildGrassFar")||
        Name==TEXT("StudioHanamiWildGrassSettledPrefix")||
        Name==TEXT("StudioHanamiWildGrassLowSward")||
        Name==TEXT("StudioHanamiWildGrassTallOpenStock")||
        Name==TEXT("StudioHanamiPreview02FreshwaterScattering")||
        Name==TEXT("StudioHanamiPreview02LeafColorTransfer")||
        Name==TEXT("StudioHanamiPreview02CrownAirLOD")||
        Name==TEXT("StudioHanamiPreview02CrownAirCurtain")||
        Name==TEXT("StudioHanamiPreview02CrownAirFresh")||
        Name==TEXT("StudioHanamiPreview02SharedCanopyAir")||
        Name==TEXT("StudioHanamiPreview02ArtOpenSubstrate")||
        Name==TEXT("StudioHanamiPreview02ArtCoherentOpenSubstrate")||
        Name==TEXT("StudioHanamiShoreDepositBands")||
        Name==TEXT("StudioHanamiOuterCanopyStock")||
        Name==TEXT("StudioHanamiPreview02ArtLocalWater")||
        Name==TEXT("StudioHanamiPreview02LivingSurfaceRoles")||
        Name==TEXT("StudioHanamiPreview02LivingMeadowContinuity")||
        Name==TEXT("StudioHanamiPreview02SedimentContour")||
        Name==TEXT("StudioHanamiPreview02CrownAirPlume")||
        Name==TEXT("StudioHanamiPreview02VertexLivingMeadow")||
        Name==TEXT("StudioHanamiPNBroadRosettes")||
        Name==TEXT("StudioHanamiPNFineEcotone")||
        Name==TEXT("StudioHanamiRiparianNomination");
}
HanamiPreview02::Mask HanamiPreview02Mask();
// Exact centrally admitted compact HST-soil fixture alias only, no owner.
bool HanamiPreview02ArtSurfaceRiparianScope();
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
// Reference source 8 lx is the existing artistic owner. UE 5.9 documents
// a sun source of 120000 lx at zenith; its atmospheric transmittance is
// evaluated by the existing SkyAtmosphere for the *actual* solar direction.
// This is not a target 120000 lx at the 24-degree ground surface.
inline constexpr float PhotometricReferenceLux=8.f,PhotometricSolarSourceLux=120000.f;
inline constexpr float PhotometricNormalizedFixedEV=9.25769588f; // -4.614979 + log2(120000/8)
inline int32 HanamiPreview02PhotometricArm(){
    if(!HanamiPreview02Scope()||!FApp::IsUnattended())return 0;
    static const int32 Arm=[](){FString V;if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CompositeCalibrated")))return 2; if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Photometric="),V))return 0;return V==TEXT("reference")?1:V==TEXT("calibrated")?2:0;}();return Arm;
}
inline float HanamiPreview02ReferenceEV(){return HanamiPreview02PhotometricArm()==2?PhotometricNormalizedFixedEV:-4.614979f;}
inline HanamiPreview02::LandscapeArm HanamiPreview02LandscapeArm(){
    if(HanamiReviewedOwner())return HanamiPreview02::LandscapeArm::Candidate;
    if(!HanamiPreview02Scope()||!FApp::IsUnattended())return HanamiPreview02::LandscapeArm::Off;
    static const auto Arm=[](){FString Value;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Landscape="),Value))return HanamiPreview02::LandscapeArm::Off;
        return Value==TEXT("reference")?HanamiPreview02::LandscapeArm::Reference:Value==TEXT("candidate")?HanamiPreview02::LandscapeArm::Candidate:HanamiPreview02::LandscapeArm::Off;}();return Arm;
}
inline bool HanamiPreview02MappedWoodlandScope(){return HanamiPreview05Owner()||(HanamiPreview02LandscapeArm()==HanamiPreview02::LandscapeArm::Candidate&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02MappedWoodland")));}
inline bool HanamiPreview02RichVisual(){
    if(HanamiReviewedOwner())return true;
    return HanamiPreview02LandscapeArm()==HanamiPreview02::LandscapeArm::Candidate&&FApp::IsUnattended()&&
        FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02RichVisual"));
}
inline bool HanamiPreview02RichMapComposite(){return HanamiPreview05Owner()||(HanamiPreview02RichVisual()&&HanamiPreview02MappedWoodlandScope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02RichMapComposite")));}
// One explicitly disposable art candidate; no owner/default activation. Native
// component owners retain their own exact source and physical admission.
inline bool HanamiPreview02ArtOverhaul(){return HanamiPreview05Owner()||(FApp::IsUnattended()&&HanamiPreview02RichMapComposite()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtOverhaul")));}
inline bool HanamiPreview02SedimentContour(){FString Dir;return HanamiPreview05Owner()||(HanamiPreview02ArtOverhaul()&&HanamiPreview02GroupedScope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SedimentContour"))&&FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)&&(HanamiPreview02ArtSurfaceRiparianScope()||FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HAS-r01"),ESearchCase::CaseSensitive)||(FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-r01"),ESearchCase::CaseSensitive)||(FPaths::GetCleanFilename(Dir).EndsWith(TEXT("-Grouped-EyePair-ArtOverhaul-PNInfill-OpenArea-FarGrass-ShoreBands-LowSward-Outer-HST-Soil-r01"),ESearchCase::CaseSensitive)&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ForestSoilMicrorelief"))))));}
inline bool HanamiPreview02NaturalDryLandforms(){return HanamiPreview05Owner()||(HanamiPreview02ArtOverhaul()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02NaturalDryLandforms")));}
inline bool HanamiPreview02PetalDepositUndercoat(){return HanamiPreview05Owner()||(HanamiPreview02NaturalDryLandforms()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02PetalDepositUndercoat")));}
inline bool HanamiPreview02CanopyPassage(){return HanamiPreview05Owner()||(HanamiPreview02NaturalDryLandforms()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CanopyPassage")));}
inline bool HanamiPreview02StockCanopyCamera(){return HanamiPreview05Owner()||(HanamiPreview02CanopyPassage()&&HanamiPreview02GroupedScope()&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02StockCanopyCamera")));}
inline bool HanamiPreview02PhysicalMicroClasts(){return HanamiPreview05Owner()||(HanamiPreview02CanopyPassage()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02PhysicalMicroClasts")));}
inline bool HanamiPreview02TerrainGeomorphology(){return HanamiPreview05Owner()||(HanamiPreview02PhysicalMicroClasts()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TerrainGeomorphology")));}
inline bool HanamiPreview02HumanLandforms(){return HanamiPreview05Owner()||(HanamiPreview02TerrainGeomorphology()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02HumanLandforms")));}
inline bool HanamiPreview02ForestSoilMicrorelief(){return HanamiPreview05Owner()||(HanamiPreview02HumanLandforms()&&HanamiPreview02SedimentContour()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ForestSoilMicrorelief")));}
inline bool HanamiPreview02BankCutbanks(){return HanamiPreview05Owner()||(HanamiPreview02TerrainGeomorphology()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02BankCutbanks")));}
inline bool HanamiPreview02CrownFallUndercoat(){return HanamiPreview05Owner()||(HanamiPreview02PetalDepositUndercoat()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownFallUndercoat")));}
inline bool HanamiPreview02SoilMantle(){return HanamiPreview05Owner()||(HanamiPreview02ArtOverhaul()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SoilMantle")));}
inline bool HanamiPreview02ShoreMorphology(){return HanamiPreview02ArtOverhaul()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ShoreMorphology"));}
inline bool HanamiPreview02FloorAssemblies(){return HanamiPreview05Owner()||(HanamiPreview02ArtOverhaul()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02FloorAssemblies")));}
// Only separately typed disposable rich composite; original owner/normal
// and legacy raw passage controls remain unchanged.
inline int32 HanamiPreview02PassageArm(){
    if(!HanamiPreview02RichMapComposite()||!FApp::IsUnattended())return 0;
    static const int32 Arm=[](){FString V;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Passage="),V))return 0;return V==TEXT("reference")?1:V==TEXT("candidate")?2:0;}();return Arm;
}
// Separate same-calibrated-radiance spectrum comparison; no owner/default
// change, no new camera/exposure or material control.
inline int32 HanamiPreview02CompositeSpectrumArm(){
    if(!HanamiPreview02RichMapComposite()||!FApp::IsUnattended()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CompositeCalibrated")))return 0;
    static const int32 Arm=[](){FString V;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02CompositeSpectrum="),V))return 0;return V==TEXT("reference")?1:V==TEXT("solar")?2:0;}();return Arm;
}
inline int32 HanamiPreview02WoodlandMapArm(){
    if(HanamiReviewedOwner())return 2;
    if(!HanamiPreview02RichVisual()||!HanamiPreview02MappedWoodlandScope()||!FApp::IsUnattended())return 0;
    static const int32 Arm=[](){FString V;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02WoodlandMap="),V))return 0;return V==TEXT("reference")?1:V==TEXT("candidate")?2:0;}();return Arm;
}
inline bool HanamiPreview02LushGuildCandidate(){
    if(HanamiReviewedOwner())return true;
    if(HanamiPreview02LandscapeArm()!=HanamiPreview02::LandscapeArm::Candidate||!FApp::IsUnattended())return false;
    if(HanamiPreview02RichVisual())return true;
    static const bool Active=[](){FString Value;return FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02LushGuild="),Value)&&Value==TEXT("candidate");}();return Active;
}
inline int32 HanamiPreview02MappedWaveArm(){
    if(!HanamiPreview02Scope()||!FApp::IsUnattended())return 0;
    static const int32 Arm=[](){FString V;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02MappedWave="),V))return 0;
        return V==TEXT("gust")?1:V==TEXT("steady")?2:0;}();return Arm;
}
inline bool HanamiPreview02HorizonCandidate(){
    if(HanamiReviewedOwner())return true;
    if(HanamiPreview02LandscapeArm()!=HanamiPreview02::LandscapeArm::Candidate||!FApp::IsUnattended())return false;
    if(HanamiPreview02RichVisual())return true;
    static const bool Active=[](){FString Value;return FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02Horizon="),Value)&&Value==TEXT("candidate");}();return Active;
}
inline HanamiPreview02::WorldCompositeArm HanamiPreview02CompositeArm(){
    if(HanamiReviewedOwner())return HanamiPreview02::WorldCompositeArm::Candidate;
    if(!HanamiPreview02Scope()||!FApp::IsUnattended())return HanamiPreview02::WorldCompositeArm::Off;
    if(HanamiPreview02LandscapeArm()!=HanamiPreview02::LandscapeArm::Off)return HanamiPreview02::WorldCompositeArm::Candidate;
    static const auto Arm=[](){FString Value;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPreview02WorldComposite="),Value))return HanamiPreview02::WorldCompositeArm::Off;
        return Value==TEXT("reference")?HanamiPreview02::WorldCompositeArm::Reference:Value==TEXT("candidate")?HanamiPreview02::WorldCompositeArm::Candidate:HanamiPreview02::WorldCompositeArm::Off;}();return Arm;
}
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
