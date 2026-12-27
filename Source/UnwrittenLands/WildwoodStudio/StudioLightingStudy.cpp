#include "StudioLightingStudy.h"
#include "StudioSSSTrial.h"
#include "StudioRoute.h"
#include "StudioHanamiCanonicalTransport.h"
#include "../UI/FieldVideo.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "EngineUtils.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/MeshComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameViewportClient.h"
#include "SceneView.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "RenderingThread.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace WildwoodStudio
{
namespace
{
// Exact authored Lantern Hollow Foundry environment reference (not a claim
// that these artistic lux values describe measured outdoor solar irradiance).
constexpr float ReferenceKelvin=4750.f,ReferenceIntensity=9.6f,ReferenceSky=1.15f;
const FRotator ReferenceAngle(-31.,142.,0.);
bool PrivateReadback(UWorld& World)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    if(!Visiting(&World)||!FApp::IsUnattended()||!(FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage")))||
        !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
        !FParse::Param(Args,TEXT("StudioLightingReadback"))||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-"))&&
        FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"));
#else
    return false;
#endif
}
float CVar(const TCHAR* Name)
{
    const auto* V=IConsoleManager::Get().FindConsoleVariable(Name);return V?V->GetFloat():-1.f;
}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
struct FSequenceState
{
    TWeakObjectPtr<UWorld> World;
    int32 Arm=INDEX_NONE;uint32 Epoch=0;uint64 Start=0;
    TOptional<float> Fixed;
    TOptional<bool> InitialGather,InitialReflection;
    const FSceneView* ConfiguredView=nullptr;uint64 ConfiguredFrame=0;
};
FSequenceState TransportSequence;
// Private, implementation-local lease, NOT a second weather owner.
struct FShaftPhaseState
{
    const FStudioReferenceKey* Lease=nullptr;
    TWeakObjectPtr<UWorld> World;
    float Original=.2f,Expected=.2f;
};
FShaftPhaseState ShaftPhase;
// Private optical concentration experiment. One physical aerosol population
// scale changes both its scattering and absorption; never adjust sky color,
// participating local fog, Rayleigh, exposure or the captured-sky multiplier.
struct FAerosolStudyState
{
    const FStudioReferenceKey* Lease=nullptr;
    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<USkyAtmosphereComponent> Atmosphere;
    float OriginalScatter=0.f,OriginalAbsorb=0.f,Factor=1.f;
};
FAerosolStudyState AerosolStudy;
bool AerosolStudyScope(UWorld& World,const FString& Arm)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir,EVText,Mode,Unused;float EV=0.f;
    if((Arm!=TEXT("baseline")&&Arm!=TEXT("clear65"))||!PrivateReadback(World)||!HanamiYoshinoCommandScope()||
        HanamiAttendedPreviewRequested()||LocalPreviewRequested()||FParse::Param(Args,TEXT("StudioHanamiMeadowEcotone"))||FParse::Value(Args,TEXT("StudioHanamiMeadowEcotone="),Unused)||!FParse::Value(Args,TEXT("UserDir="),Dir)||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-Aerosol-"))||
        !FParse::Value(Args,TEXT("StudioLightTransport="),Mode)||Mode!=TEXT("baseline")||
        !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.00001f)||
        FParse::Value(Args,TEXT("StudioShaftPhaseStudy="),Unused)||FParse::Value(Args,TEXT("StudioHanamiMappedPigment="),Unused))return false;
    // Same actual combined spring art/geometry as the reviewed 9d08 source.
    for(const TCHAR* Flag:{TEXT("StudioReferenceVolume"),TEXT("StudioHanamiMappedV7"),TEXT("StudioHanamiPrimaryDepth"),
        TEXT("StudioHanamiSpringFloorTrial"),TEXT("StudioHanamiSpringHabitatV8"),TEXT("StudioHanamiNaturalPassageTrial"),TEXT("StudioHanamiIndyAdultTrial"),
        TEXT("StudioHanamiMeadowV9"),TEXT("StudioHanamiThe8CResearch"),TEXT("StudioHanamiMeadowIrregular"),TEXT("StudioHanamiStableStreamPacing"),
        TEXT("StudioHanamiPetalGroundTrial"),TEXT("WildwoodStudioGroundTrial")})
        if(!FParse::Param(Args,Flag))return false;
    for(const TCHAR* Flag:{TEXT("StudioDirectKeyWitness"),TEXT("StudioDirectKeyTrial"),TEXT("StudioReferenceKey"),TEXT("StudioReferenceGrade"),
        TEXT("StudioHighlightContrastWitness"),TEXT("StudioHighlightContrastTrial"),TEXT("StudioTransportSequence"),TEXT("StudioGIScreenTraceSequence"),
        TEXT("StudioMicroclimateFogTrial"),TEXT("StudioWaterClearFilmSightline"),TEXT("StudioRayFogInjectionWitness"),TEXT("StudioMaterialMatched")})
        if(FParse::Param(Args,Flag))return false;
    return true;
}
void ReadAerosolSource(const USkyAtmosphereComponent& SkyAtmosphere,const TCHAR* Stage,uint64 Frame)
{
    UE_LOG(LogTemp,Display,TEXT("STUDIO_AEROSOL_SOURCE stage=%s frame=%llu component=%s mie_scatter=%.9g mie_absorb=%.9g mie_s_rgb=%.9g,%.9g,%.9g mie_a_rgb=%.9g,%.9g,%.9g mie_g=%.9g mie_height=%.9g rayleigh_scale=%.9g rayleigh_rgb=%.9g,%.9g,%.9g rayleigh_height=%.9g ozone_scale=%.9g ozone_rgb=%.9g,%.9g,%.9g radius_km=%.9g atmosphere_km=%.9g multi=%.9g sky_factor=%.9g,%.9g,%.9g sky_aerial_factor=%.9g,%.9g,%.9g aerial_distance=%.9g aerial_start=%.9g fog_contribution=%.9g ground_rgb=%d,%d,%d ozone_tent=%.9g,%.9g,%.9g transmittance_min_elevation=%.9g samples=%.9g transform_mode=%d cooked_luts=%.0f"),
        Stage,Frame,*SkyAtmosphere.GetPathName(),SkyAtmosphere.MieScatteringScale,SkyAtmosphere.MieAbsorptionScale,
        SkyAtmosphere.MieScattering.R,SkyAtmosphere.MieScattering.G,SkyAtmosphere.MieScattering.B,
        SkyAtmosphere.MieAbsorption.R,SkyAtmosphere.MieAbsorption.G,SkyAtmosphere.MieAbsorption.B,SkyAtmosphere.MieAnisotropy,SkyAtmosphere.MieExponentialDistribution,
        SkyAtmosphere.RayleighScatteringScale,SkyAtmosphere.RayleighScattering.R,SkyAtmosphere.RayleighScattering.G,SkyAtmosphere.RayleighScattering.B,SkyAtmosphere.RayleighExponentialDistribution,
        SkyAtmosphere.OtherAbsorptionScale,SkyAtmosphere.OtherAbsorption.R,SkyAtmosphere.OtherAbsorption.G,SkyAtmosphere.OtherAbsorption.B,
        SkyAtmosphere.BottomRadius,SkyAtmosphere.AtmosphereHeight,SkyAtmosphere.MultiScatteringFactor,
        SkyAtmosphere.SkyLuminanceFactor.R,SkyAtmosphere.SkyLuminanceFactor.G,SkyAtmosphere.SkyLuminanceFactor.B,
        SkyAtmosphere.SkyAndAerialPerspectiveLuminanceFactor.R,SkyAtmosphere.SkyAndAerialPerspectiveLuminanceFactor.G,SkyAtmosphere.SkyAndAerialPerspectiveLuminanceFactor.B,
        SkyAtmosphere.AerialPespectiveViewDistanceScale,SkyAtmosphere.AerialPerspectiveStartDepth,SkyAtmosphere.HeightFogContribution,
        int32(SkyAtmosphere.GroundAlbedo.R),int32(SkyAtmosphere.GroundAlbedo.G),int32(SkyAtmosphere.GroundAlbedo.B),
        SkyAtmosphere.OtherTentDistribution.TipAltitude,SkyAtmosphere.OtherTentDistribution.TipValue,SkyAtmosphere.OtherTentDistribution.Width,
        SkyAtmosphere.TransmittanceMinLightElevationAngle,SkyAtmosphere.TraceSampleCountScale,int32(SkyAtmosphere.TransformMode),CVar(TEXT("r.SkyAtmosphere.UseCookedLUTs")));
}
bool AerosolOwned()
{
    const auto* Atm=AerosolStudy.Atmosphere.Get();
    return Atm&&Atm->GetWorld()==AerosolStudy.World.Get()&&Atm->IsRegistered()&&
        FMath::IsNearlyEqual(Atm->MieScatteringScale,AerosolStudy.OriginalScatter*AerosolStudy.Factor,1.e-8f)&&
        FMath::IsNearlyEqual(Atm->MieAbsorptionScale,AerosolStudy.OriginalAbsorb*AerosolStudy.Factor,1.e-8f);
}

const TCHAR* SequenceModes[]={TEXT("baseline"),TEXT("baseline"),TEXT("no-direct"),TEXT("no-diffuse"),TEXT("no-sky"),TEXT("no-fog"),TEXT("baseline"),TEXT("baseline")};
bool GIScope(UWorld& World)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir,Region,Unused;
    if(!PrivateReadback(World)||LocalPreviewRequested()||!FParse::Value(Args,TEXT("UserDir="),Dir)||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-GIScreen-"))||
        !FParse::Value(Args,TEXT("StudioTransportRegion="),Region)||Region!=TEXT("Forest")||
        FParse::Value(Args,TEXT("StudioFixedEV="),Unused)||FParse::Value(Args,TEXT("StudioTransportMatchedEV="),Unused))return false;
    const bool Shaded=FParse::Param(Args,TEXT("StudioGIShadedStudy"));
    if(Shaded&&!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-GIScreen-Shaded-")))return false;
    for(const TCHAR* Flag:{TEXT("StudioCC0Production"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioReferenceVolume")})
        if(!FParse::Param(Args,Flag))return false;
    // Exact diagnostic scope; no unrelated Studio/World opt-in toggles.
    TArray<FString> Tokens;FString(Args).ParseIntoArrayWS(Tokens);
    for(const FString& Token:Tokens)
    {
        if(!Token.StartsWith(TEXT("-")))continue;
        const FString Key=Token.RightChop(1);
        if(!Key.StartsWith(TEXT("Studio"))&&!Key.StartsWith(TEXT("WildwoodStudio")))continue;
        if(Key==TEXT("StudioTransportRegion=Forest")||Key==TEXT("StudioTransportSequence")||
            Key==TEXT("StudioGIScreenTraceSequence")||Key==TEXT("StudioGIShadedStudy")||Key==TEXT("StudioCC0Production")||
            Key==TEXT("WildwoodStudioGroundTrial")||Key==TEXT("WildwoodStudioCoverage")||
            Key==TEXT("WildwoodStudioProject")||Key==TEXT("StudioReferenceVolume")||
            Key==TEXT("StudioLightingReadback")||Key==TEXT("StudioSeatWitness")||
            Key==TEXT("StudioGroundLifeWitness")||Key==TEXT("StudioGroundFootprintWitness"))continue;
        return false;
    }
    return true;
}
bool SequenceEnabled(UWorld& World)
{
    const TCHAR* Args=FCommandLine::Get();
    return IsInGameThread()&&PrivateReadback(World)&&FParse::Param(Args,TEXT("WildwoodStudioCoverage"))&&
        FParse::Param(Args,TEXT("StudioTransportSequence"))&&!FParse::Param(Args,TEXT("StudioReferenceGrade"))&&
        !FParse::Param(Args,TEXT("StudioReferenceKey"))&&
        (GIScreenTraceSequenceRequested()?GIScope(World):!FParse::Param(Args,TEXT("StudioReferenceVolume")));
}
#endif
bool ReferenceStillOwned(FStudioLightBaseline B)
{
    return B.Angle.Equals(ReferenceAngle,.001)&&B.Kelvin==ReferenceKelvin&&B.UsesTemperature&&
        B.Intensity==ReferenceIntensity&&B.SkyIntensity==ReferenceSky;
}
}
bool PreserveReferenceGrade(const APlayerController& PC,const FMinimalViewInfo& View,bool WalkingLens)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceGrade"));
    if(!Requested||!WalkingLens||!IsInGameThread()||!PC.IsLocalController()||!PC.GetWorld()||
        !PC.GetPawn()||PC.GetViewTarget()!=PC.GetPawn()||!PrivateReadback(*PC.GetWorld()))return false;
    // Foundry's authored level has no AIsland, so its walking lens receives
    // no procedural daylight augmentation. Retain the actual incoming POV,
    // not a guessed film curve or fixed exposure. User FieldVideo/optics work
    // remains independent and is applied by their existing owners afterward.
    if(GFrameCounter%60==0)
    {
        const auto& P=View.PostProcessSettings;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_REFERENCE_GRADE frame=%llu preserved_incoming=1 blend=%.4f bias=%.5f bias_override=%d highlight=%.5f highlight_override=%d shadow=%.5f shadow_override=%d bloom=%.5f bloom_override=%d"),
            GFrameCounter,View.PostProcessBlendWeight,P.AutoExposureBias,int32(P.bOverride_AutoExposureBias),
            P.LocalExposureHighlightContrastScale,int32(P.bOverride_LocalExposureHighlightContrastScale),
            P.LocalExposureShadowContrastScale,int32(P.bOverride_LocalExposureShadowContrastScale),P.BloomIntensity,int32(P.bOverride_BloomIntensity));
    }
    return true;
#else
    (void)PC;(void)View;(void)WalkingLens;
    return false;
#endif
}
bool GIScreenTraceSequenceRequested()
{
    return FParse::Param(FCommandLine::Get(),TEXT("StudioGIScreenTraceSequence"));
}
bool GIScreenShadedStudyEnabled(UWorld& World)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return GIScreenTraceSequenceRequested()&&FParse::Param(FCommandLine::Get(),TEXT("StudioGIShadedStudy"))&&SequenceEnabled(World);
#else
    (void)World;return false;
#endif
}
void ConfigureGIScreenTraceView(UWorld& World,FSceneViewFamily& Family,FSceneView& View)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!GIScreenTraceSequenceRequested()||!SequenceEnabled(World)||TransportSequence.World.Get()!=&World||
        TransportSequence.Arm<0||TransportSequence.Arm>=5||GFrameCounter<TransportSequence.Start||
        !World.GetGameInstance()||World.GetGameInstance()->GetNumLocalPlayers()!=1||Family.Scene!=World.Scene||Family.Views.Num()!=1||Family.Views[0]!=&View||
        !World.GetGameViewport()||Family.RenderTarget!=World.GetGameViewport()->Viewport||
        !View.bIsGameView||View.bIsSceneCapture||View.StereoPass!=EStereoscopicPass::eSSP_FULL||Family.bIsHDR||Family.ExposureSettings.bFixed||
        !Family.EngineShowFlags.LumenScreenTraces||CVar(TEXT("r.Lumen.ScreenProbeGather.ScreenTraces"))!=1.f)return;
    const auto* PC=World.GetFirstPlayerController();
    if(!PC||!PC->IsLocalController()||!PC->GetPawn()||PC->GetViewTarget()!=PC->GetPawn())return;
    auto& P=View.FinalPostProcessSettings;
    const bool Incoming=P.LumenFinalGatherScreenTraces,Reflection=P.LumenReflectionsScreenTraces;
    if(TransportSequence.Arm==0&&!TransportSequence.InitialGather.IsSet())
    {
        TransportSequence.InitialGather=Incoming;TransportSequence.InitialReflection=Reflection;
    }
    if(!TransportSequence.InitialGather.IsSet()||Incoming!=TransportSequence.InitialGather.GetValue()||
        !TransportSequence.InitialReflection.IsSet()||Reflection!=TransportSequence.InitialReflection.GetValue())return;
    const int32 Arm=TransportSequence.Arm;
    P.LumenFinalGatherScreenTraces=(Arm==0||Arm==4)?Incoming:(Arm!=2);
    TransportSequence.ConfiguredView=&View;TransportSequence.ConfiguredFrame=GFrameCounter;
#else
    (void)World;(void)Family;(void)View;
#endif
}
bool SetTransportSequence(UWorld& World,int32 Arm,TOptional<float> FixedEV,uint32& Epoch)
{
    Epoch=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const bool GI=GIScreenTraceSequenceRequested();
    if(!SequenceEnabled(World)||Arm<0||Arm>=(GI?5:int32(UE_ARRAY_COUNT(SequenceModes)))||
        (TransportSequence.World.IsValid()&&TransportSequence.World.Get()!=&World)||Arm!=TransportSequence.Arm+1||
        (FixedEV.IsSet()!=(!GI&&Arm>0&&Arm<7))||
        (FixedEV.IsSet()&&(!FMath::IsFinite(FixedEV.GetValue())||FixedEV.GetValue()< -10.f||FixedEV.GetValue()>16.f))||
        (Arm>1&&Arm<7&&TransportSequence.Fixed!=FixedEV))return false;
    TransportSequence.World=&World;TransportSequence.Arm=Arm;TransportSequence.Fixed=FixedEV;
    TransportSequence.Start=GFrameCounter+1;Epoch=++TransportSequence.Epoch;
    TransportSequence.ConfiguredView=nullptr;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SEQUENCE_ARM arm=%d epoch=%u start=%llu mode=%s fixed=%d ev=%.7g"),Arm,Epoch,TransportSequence.Start,GI?TEXT("baseline"):SequenceModes[Arm],int32(FixedEV.IsSet()),FixedEV.Get(0.f));
    return true;
#else
    (void)World;(void)Arm;(void)FixedEV;return false;
#endif
}
void EndTransportSequence(UWorld& World)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(IsInGameThread()&&TransportSequence.World.Get()==&World){TransportSequence.World.Reset();TransportSequence.Arm=INDEX_NONE;TransportSequence.Fixed.Reset();TransportSequence.Start=0;TransportSequence.InitialGather.Reset();TransportSequence.InitialReflection.Reset();TransportSequence.ConfiguredView=nullptr;TransportSequence.ConfiguredFrame=0;}
#else
    (void)World;
#endif
}
bool ConfigureLightTransport(UWorld& World,FSceneViewFamily& Family,FStudioTransportIdentity* Identity)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const FString CommandMode=[](){FString Value;FParse::Value(FCommandLine::Get(),TEXT("StudioLightTransport="),Value);return Value;}();
    static const bool Sequential=FParse::Param(FCommandLine::Get(),TEXT("StudioTransportSequence"));
    if(Sequential&&(!SequenceEnabled(World)||!CommandMode.IsEmpty()||TransportSequence.World.Get()!=&World||TransportSequence.Arm<0||Family.FrameCounter<TransportSequence.Start))return false;
    const bool GI=GIScreenTraceSequenceRequested();
    if(GI&&(!Sequential||Family.Views.Num()!=1||Family.Views[0]!=TransportSequence.ConfiguredView||Family.FrameCounter!=TransportSequence.ConfiguredFrame))return false;
    const bool PreviewSurvey=(HanamiPreview02SurveyScope()||HanamiPreview02MappedWaveArm()!=0)&&PrivateReadback(World);
    const FString Mode=PreviewSurvey?FString(TEXT("baseline")):Sequential?FString(GI?TEXT("baseline"):SequenceModes[TransportSequence.Arm]):CommandMode;
    const bool PreviewEyePair=PreviewSurvey&&HanamiPreview02EyePair();
    if(Identity)*Identity=PreviewEyePair?FStudioTransportIdentity{Preview02EyePairState.Epoch,Preview02EyePairState.Start}:Sequential?FStudioTransportIdentity{TransportSequence.Epoch,TransportSequence.Start}:FStudioTransportIdentity{1,0};
    if(Mode.IsEmpty()||!IsInGameThread()||(!PrivateReadback(World)&&!HanamiAttendedPreviewEnabled(&World))||!Family.bIsMainViewFamily||Family.Views.Num()!=1||
        Family.Scene!=World.Scene||!World.GetGameViewport()||Family.RenderTarget!=World.GetGameViewport()->Viewport||
        !Family.Views[0]||!Family.Views[0]->bIsGameView||Family.Views[0]->bIsSceneCapture||Family.bIsHDR)return false;
    if(Mode!=TEXT("baseline")&&Mode!=TEXT("no-direct")&&Mode!=TEXT("no-diffuse")&&Mode!=TEXT("no-sky")&&Mode!=TEXT("no-fog"))return false;
    const auto* PC=World.GetFirstPlayerController();
    if(!PC||!PC->IsLocalController()||!PC->GetPawn())return false;
    const bool Canonical=PC->GetViewTarget()!=PC->GetPawn();
    if(Canonical&&((!PreviewSurvey&&!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiCanonicalEye")))||
        !ProjectEnabled(&World)||!PrivateReadback(World)||Sequential||Mode!=TEXT("baseline")||
        !CanonicalTransport::Matches(*PC,Family)))return false;
    float FixedEV=0.f;
    FString FixedText;
    const bool CommandFixed=FParse::Value(FCommandLine::Get(),TEXT("StudioFixedEV="),FixedText);
    if(PreviewSurvey&&(Sequential||CommandFixed||!CommandMode.IsEmpty()))return false;
    if(Sequential&&CommandFixed)return false;
    const bool HasFixed=(PreviewSurvey&&(!PreviewEyePair||!Preview02EyePairState.Auto))||(Sequential?TransportSequence.Fixed.IsSet():CommandFixed);
    if(PreviewSurvey)FixedEV=HanamiPreview02ReferenceEV();else if(Sequential&&HasFixed)FixedEV=TransportSequence.Fixed.GetValue();
    // No silent inferred exposure. Use actual measured baseline history to
    // choose a documented calibrated fixed EV, or retain auto exposure.
    if(HasFixed&&((!PreviewSurvey&&!Sequential&&!LexTryParseString(FixedEV,*FixedText))||!FMath::IsFinite(FixedEV)||FixedEV< -10.f||FixedEV>16.f))return false;
    const bool AutoEye=HanamiAutoEyeRequested();
    if(AutoEye&&(!HanamiAutoEyeScope(FCommandLine::Get())||HasFixed||Sequential||Mode!=TEXT("baseline")))return false;
    if(!AutoEye&&!(PreviewEyePair&&Preview02EyePairState.Auto)){if(Canonical&&(!HasFixed||!FMath::IsNearlyEqual(FixedEV,PreviewSurvey?HanamiPreview02ReferenceEV():-4.614979f,.00001f)))return false;}
    if(Family.ExposureSettings.bFixed)return false; // another owner owns it
    auto& Flags=Family.EngineShowFlags;
    // BaseColor visualization intentionally suppresses lighting. Only the
    // explicit matched V3 debug arm may retain its measured fixed EV without
    // requiring lit-family flags; never turn those flags back on.
    const bool MaterialWeightView=FParse::Param(FCommandLine::Get(),TEXT("StudioMaterialMatched"))&&
        FParse::Param(FCommandLine::Get(),TEXT("StudioGroundEcologyV3"))&&
        (FParse::Param(FCommandLine::Get(),TEXT("StudioGroundWeightsA"))||FParse::Param(FCommandLine::Get(),TEXT("StudioGroundWeightsB")))&&
        Flags.VisualizeBuffer&&Family.Views[0]->CurrentBufferVisualizationMode==FName(TEXT("BaseColor"))&&Mode==TEXT("baseline")&&HasFixed&&!Sequential;
    FString GroundTransmissionDir;
    const TCHAR* ReviewArgs=FCommandLine::Get();
    const auto CurrentBuffer=Family.Views[0]->CurrentBufferVisualizationMode;
    const bool SSSRequested=FParse::Param(ReviewArgs,TEXT("StudioGroundSSSControl"));
    const auto SSSArm=SSSTrial::Selection(&World);
    const bool ValidTransmissionProfile=SSSRequested?
        (SSSArm!=SSSTrial::Arm::Invalid&&SSSArm!=SSSTrial::Arm::Ordinary):
        (FParse::Value(ReviewArgs,TEXT("UserDir="),GroundTransmissionDir)&&
         FPaths::GetCleanFilename(GroundTransmissionDir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-GroundTransmission-")));
    const bool GroundTransmissionView=FParse::Param(ReviewArgs,TEXT("StudioGroundTransmissionWitness"))&&
        FParse::Param(ReviewArgs,TEXT("StudioGroundAccentMotion"))&&FParse::Param(ReviewArgs,TEXT("StudioGroundAccentMacro"))&&
        ValidTransmissionProfile&&
        Flags.VisualizeBuffer&&(CurrentBuffer==FName(TEXT("BaseColor"))||CurrentBuffer==FName(TEXT("ShadingModel"))||CurrentBuffer==FName(TEXT("SubsurfaceColor"))||
            (FParse::Param(ReviewArgs,TEXT("StudioGroundMaterialPhysicsWitness"))&&(CurrentBuffer==FName(TEXT("Roughness"))||CurrentBuffer==FName(TEXT("WorldNormal")))))&&
        Mode==TEXT("baseline")&&HasFixed&&!Sequential;
    FString FernMotionBuffer;
    const bool FernMotionBufferView=FParse::Param(ReviewArgs,TEXT("StudioFernTransmissionMotion"))&&SSSTrial::FernCandidate(SSSArm)&&
        FParse::Value(ReviewArgs,TEXT("StudioFernMotionBuffer="),FernMotionBuffer)&&
        (FernMotionBuffer==TEXT("BaseColor")||FernMotionBuffer==TEXT("ShadingModel"))&&
        Flags.VisualizeBuffer&&CurrentBuffer==FName(*FernMotionBuffer)&&Mode==TEXT("baseline")&&HasFixed&&!Sequential;
    if(!MaterialWeightView&&!GroundTransmissionView&&!FernMotionBufferView&&(!Flags.DirectLighting||!Flags.GlobalIllumination||!Flags.LumenGlobalIllumination||!Flags.SkyLighting||!Flags.Fog))return false;
    if(Mode==TEXT("no-direct"))Flags.SetDirectLighting(false);
    if(Mode==TEXT("no-diffuse"))Flags.SetLumenGlobalIllumination(false);
    if(Mode==TEXT("no-sky"))Flags.SetSkyLighting(false);
    if(Mode==TEXT("no-fog"))Flags.SetFog(false);
    if(HasFixed){Family.ExposureSettings.FixedEV100=FixedEV;Family.ExposureSettings.bFixed=true;}
    if(AerosolStudy.Lease&&AerosolStudy.World.Get()==&World&&Family.FrameCounter%24==1)
        UE_LOG(LogTemp,Display,TEXT("STUDIO_AEROSOL_RENDER frame=%llu atmosphere=%d sky_cvar=%.0f clouds=%d direct=%d gi=%d sky=%d fog=%d hwgi=%.0f mode=%.0f vsm=%.0f fixed=%d ev=%.6f"),
            Family.FrameCounter,int32(Flags.Atmosphere),CVar(TEXT("r.SkyAtmosphere")),int32(Flags.Cloud),int32(Flags.DirectLighting),int32(Flags.LumenGlobalIllumination),
            int32(Flags.SkyLighting),int32(Flags.Fog),CVar(TEXT("r.Lumen.HardwareRayTracing")),CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode")),CVar(TEXT("r.Shadow.Virtual.Enable")),
            int32(Family.ExposureSettings.bFixed),Family.ExposureSettings.FixedEV100);
    if(Family.FrameCounter%24==1)
        UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_FAMILY frame=%llu mode=%s fixed=%d fixed_ev=%.6f direct=%d gi=%d lumen_diffuse=%d sky=%d fog=%d"),
            Family.FrameCounter,*Mode,int32(Family.ExposureSettings.bFixed),Family.ExposureSettings.FixedEV100,int32(Flags.DirectLighting),
            int32(Flags.GlobalIllumination),int32(Flags.LumenGlobalIllumination),int32(Flags.SkyLighting),int32(Flags.Fog));
    return true;
#else
    (void)World;(void)Family;(void)Identity;return false;
#endif
}
void ReviewHighlightContrast(const APlayerController& PC,FMinimalViewInfo& View,bool WalkingLens)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();
    if(!FParse::Param(Args,TEXT("StudioHighlightContrastWitness"))||!WalkingLens||!IsInGameThread()||
        !PC.GetWorld()||!PC.IsLocalController()||!PC.GetPawn()||PC.GetViewTarget()!=PC.GetPawn()||
        !PrivateReadback(*PC.GetWorld())||!FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||
        FParse::Param(Args,TEXT("StudioReferenceGrade"))||FParse::Param(Args,TEXT("StudioReferenceKey"))||
        FParse::Param(Args,TEXT("StudioTransportSequence"))||!FParse::Param(Args,TEXT("StudioMaterialMatched"))||
        FParse::Param(Args,TEXT("StudioGroundWeightsA"))||FParse::Param(Args,TEXT("StudioGroundWeightsB")))return;
    FString TransportMode,FixedText;float FixedEV=0.f;
    if(!FParse::Value(Args,TEXT("StudioLightTransport="),TransportMode)||TransportMode!=TEXT("baseline")||
        !FParse::Value(Args,TEXT("StudioFixedEV="),FixedText)||!LexTryParseString(FixedEV,*FixedText)||
        !FMath::IsFinite(FixedEV)||FixedEV< -10.f||FixedEV>16.f||
        !PC.GetWorld()->GetGameViewport()||!PC.GetWorld()->GetGameViewport()->Viewport||
        PC.GetWorld()->GetGameViewport()->Viewport->IsHDRViewport())return;
    // Only the existing proven hardware Lumen + VSM mode-0 route. No
    // renderer CVar is written, and the native family still must attest it.
    if(CVar(TEXT("r.RayTracing"))!=1.f||CVar(TEXT("r.RayTracing.Enable"))!=1.f||
        CVar(TEXT("r.Lumen.HardwareRayTracing"))!=1.f||CVar(TEXT("r.DynamicGlobalIlluminationMethod"))!=1.f||
        CVar(TEXT("r.Shadow.Virtual.Enable"))!=1.f||CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode"))!=0.f)return;
    auto& P=View.PostProcessSettings;
    const bool Trial=FParse::Param(Args,TEXT("StudioHighlightContrastTrial"));
    const float Before=P.LocalExposureHighlightContrastScale;
    // Actual a2 full daylight walking lens measured these values. Reject any
    // changed owner/curve, rather than editing an unrelated scene or quality.
    const bool Exact=P.LocalExposureMethod==ELocalExposureMethod::Bilateral&&
        P.bOverride_LocalExposureHighlightContrastScale&&P.bOverride_LocalExposureShadowContrastScale&&
        !P.LocalExposureHighlightContrastCurve&&!P.LocalExposureShadowContrastCurve&&
        FMath::IsNearlyEqual(Before,.60f,.0001f)&&FMath::IsNearlyEqual(P.LocalExposureShadowContrastScale,.73f,.0001f);
    if(Trial&&Exact)P.LocalExposureHighlightContrastScale=.85f;
    if(GFrameCounter%24==1)
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HIGHLIGHT_CONTRAST frame=%llu trial=%d admitted=%d before=%.6f after=%.6f shadow=%.6f fixed_ev=%.6f bias=%.6f bloom=%.6f"),
            GFrameCounter,int32(Trial),int32(Exact),Before,P.LocalExposureHighlightContrastScale,P.LocalExposureShadowContrastScale,
            FixedEV,P.AutoExposureBias,P.BloomIntensity);
#else
    (void)PC;(void)View;(void)WalkingLens;
#endif
}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace {
struct FPhotometricLease {
    const FStudioReferenceKey* Owner=nullptr;TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<USkyAtmosphereComponent> Atmosphere;int32 Arm=0;
    float OriginalBase=0.f,OriginalActual=0.f,OriginalKelvin=0.f,OriginalActualKelvin=0.f;bool Solar=false;
    float OriginalCacheEV=0.f;bool OwnsCache=false,Owner04Live=false;
    bool Art=false,ArtInjectionOwned=false;int32 ArtInjectionPrior=0;
    float ArtPhasePrior=0.f,ArtSunScatterPrior=0.f,ArtMieScatterPrior=0.f,ArtMieAbsorbPrior=0.f;
    TWeakObjectPtr<UDirectionalLightComponent> ForestEyeSun;
    ECastRayTracedShadow::Type ArtRayPrior=ECastRayTracedShadow::UseProjectSetting;

};
FPhotometricLease PhotometricLease;
// UE5.9 PostProcessEyeAdaptation.cpp: fixed cached radiance offset, not eye EV.
// Engine safe range=offset-12 .. offset+8, official physical-range suggestion 8.
// LumenScene/RadioCache invalidate actual caches when this scale changes.
constexpr float PhotometricCachedLightingEV=8.f;
constexpr TCHAR PhotometricCacheCVar[]=TEXT("r.EyeAdaptation.CachedLightingPreExposure");
TAtomic<bool> PhotometricCacheActive(false);
TAtomic<bool> Owner05LiveEyeActive(false);

// IAU 2015 Resolution B3 nominal solar effective temperature (5772 K).
// https://www.iau.org/static/resolutions/IAU2015_English.pdf
// An optional renderer RGB blackbody approximation to the top-of-atmosphere source,
// not a spectral atmosphere measurement or a gameplay white-balance override.
constexpr float NominalSolarKelvin=5772.f;
bool RichSolarSpectrum(int32 Arm){return Arm==2&&HanamiPreview02RichVisual()&&(HanamiPreview02ArtOverhaul()||HanamiPreview02CompositeSpectrumArm()==2||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SolarSpectrum")));}

// A coherent, explicitly authored clear-day optical candidate, not measured
// local aerosol or an arbitrary color grade. Keep actual sky/atmosphere,
// original Lumen indirect multipliers, extinction and live weather owners.
constexpr float ArtFogPhase=.65f,ArtDirectionalVolume=1.5f,ArtAerosolFactor=.70f;
constexpr TCHAR ArtRayFogCVar[]=TEXT("r.VolumetricFog.InjectRaytracedLights");
bool ArtTransportOwned(const UDirectionalLightComponent* Sun,const UExponentialHeightFogComponent* Fog,const USkyAtmosphereComponent* Atm)
{
    return Sun&&Fog&&Atm&&FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,ArtFogPhase)&&
        FMath::IsNearlyEqual(Sun->VolumetricScatteringIntensity,ArtDirectionalVolume)&&
        FMath::IsNearlyEqual(Atm->MieScatteringScale,PhotometricLease.ArtMieScatterPrior*ArtAerosolFactor,1.e-8f)&&
        FMath::IsNearlyEqual(Atm->MieAbsorptionScale,PhotometricLease.ArtMieAbsorbPrior*ArtAerosolFactor,1.e-8f)&&
        Sun->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled&&CVar(ArtRayFogCVar)==1.f&&
        CVar(TEXT("r.RayTracing"))==1.f&&CVar(TEXT("r.RayTracing.Enable"))==1.f&&CVar(TEXT("r.Lumen.HardwareRayTracing"))==1.f&&
        CVar(TEXT("r.DynamicGlobalIlluminationMethod"))==1.f&&CVar(TEXT("r.Shadow.Virtual.Enable"))==1.f&&
        FMath::IsNearlyEqual(Fog->FogDensity,.0096f,.000001f)&&FMath::IsNearlyEqual(Fog->VolumetricFogExtinctionScale,1.f)&&
        FMath::IsNearlyEqual(Sun->IndirectLightingIntensity,1.f);
}
bool ReadPhotometric(const USkyAtmosphereComponent* Atmosphere,const UDirectionalLightComponent* Sun,const USkyLightComponent* Sky,const TCHAR* Stage,int32 Arm){
    if(!Atmosphere||!Sun||!Sky||!Atmosphere->IsRegistered()||!Sun->IsRegistered()||!Sky->IsRegistered()||
       !Sky->IsRealTimeCaptureEnabled()||Sky->SourceType!=SLS_CapturedScene||!Sun->IsUsedAsAtmosphereSunLight()||Sun->GetAtmosphereSunLightIndex()!=0||
       !FMath::IsNearlyEqual(Atmosphere->MultiScatteringFactor,1.f,.00001f)||!FMath::IsNearlyEqual(Sun->IndirectLightingIntensity,1.f,.00001f)||
       !FMath::IsNearlyEqual(Sky->IndirectLightingIntensity,1.f,.00001f)||!FMath::IsNearlyEqual(Sky->Intensity,1.f,.00001f))return false;
    // Engine computes the same top-of-planet directional transmittance for its solar render proxy.
    const FVector Direction=-Sun->GetDirection();
    auto* MutableAtmosphere=const_cast<USkyAtmosphereComponent*>(Atmosphere);
    const float ActualUnit=MutableAtmosphere->GetAtmosphericLightToMatchIlluminanceOnGround(Direction,1.f);
    const float ZenithUnit=MutableAtmosphere->GetAtmosphericLightToMatchIlluminanceOnGround(FVector::UpVector,1.f);
    const FLinearColor Trans=MutableAtmosphere->GetAtmosphereTransmitanceOnGroundAtPlanetTop(const_cast<UDirectionalLightComponent*>(Sun));
    const FLinearColor Energy=Sun->GetColoredLightBrightness();
    const float Expected=Arm==2?PhotometricSolarSourceLux:PhotometricReferenceLux;
    const float SourceKelvin=RichSolarSpectrum(Arm)?NominalSolarKelvin:4900.f;
    if(!FMath::IsFinite(ActualUnit)||!FMath::IsFinite(ZenithUnit)||ActualUnit<ZenithUnit||ZenithUnit<1.f||
       !FMath::IsNearlyEqual(Sun->GetComponentRotation().Pitch,-24.,.01)||!FMath::IsNearlyEqual(Sun->Intensity,Expected,.01f)||
       !FMath::IsNearlyEqual(Sun->Temperature,SourceKelvin,.1f)||!Sun->bUseTemperature||!FMath::IsNearlyEqual(Sun->LightSourceAngle,.5357f,.002f)||
       !FMath::IsFinite(Trans.R+Trans.G+Trans.B)||Trans.R<=0.f||Trans.G<=0.f||Trans.B<=0.f||FMath::Max3(Trans.R,Trans.G,Trans.B)>1.f)return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PHOTOMETRIC stage=%s arm=%d frame=%llu actual_source_lux=%.6f source_kelvin=%.2f solar_spectrum=%d elevation_deg=%.6f angle_unit_outer=%.9g zenith_unit_outer=%.9g uncolored_direct_normal_model_lux=%.6f uncolored_horizontal_model_lux=%.6f trans_rgb=%.8g,%.8g,%.8g source_energy_rgb=%.9g,%.9g,%.9g sky_scale=%.6f sun_indirect=%.6f sky_indirect=%.6f multi=%.6f sentinel_ev=%.8f atmospheric_model=1 measured_field_lux=0 release=0"),
        Stage,Arm,uint64(GFrameCounter),Sun->Intensity,Sun->Temperature,int32(RichSolarSpectrum(Arm)),FMath::RadiansToDegrees(FMath::Asin(Direction.Z)),ActualUnit,ZenithUnit,Sun->Intensity/ActualUnit,Sun->Intensity*Direction.Z/ActualUnit,
        Trans.R,Trans.G,Trans.B,Energy.R,Energy.G,Energy.B,Sky->Intensity,Sun->IndirectLightingIntensity,Sky->IndirectLightingIntensity,Atmosphere->MultiScatteringFactor,Arm==2?PhotometricNormalizedFixedEV:-4.614979f);return true;
}
}
#endif
bool HanamiCalibratedCacheExposureActive()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return PhotometricCacheActive.Load();
#else
    return false;
#endif
}
bool HanamiOwner05LiveEyeEvidenceActive()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return Owner05LiveEyeActive.Load();
#else
    return false;
#endif
}
bool HanamiCalibratedForestEyeSource(UWorld& World,float& Ratio,FVector& SunDirection)
{
    Ratio=0.f;SunDirection=FVector::ZeroVector;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(!IsInGameThread()||!HanamiPreview02ArtOverhaul()||!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CalibratedForestEye"))||
       !PhotometricLease.Owner||PhotometricLease.World.Get()!=&World||PhotometricLease.Owner04Live||PhotometricLease.Arm!=2||!PhotometricLease.Art||
       !PhotometricLease.OwnsCache||!PhotometricCacheActive.Load()||CVar(PhotometricCacheCVar)!=8.f)return false;
    const auto* Sun=PhotometricLease.ForestEyeSun.Get();const auto* Atm=PhotometricLease.Atmosphere.Get();
    if(!Sun||!Atm||!Sun->IsRegistered()||Sun->GetWorld()!=&World||!Sun->IsUsedAsAtmosphereSunLight()||Sun->GetAtmosphereSunLightIndex()!=0||
       !FMath::IsNearlyEqual(PhotometricLease.OriginalActual,PhotometricReferenceLux,.0001f)||
       !FMath::IsNearlyEqual(Sun->Intensity,PhotometricSolarSourceLux,.01f)||Sun->IndirectLightingIntensity!=1.f||
       CVar(TEXT("r.RayTracing"))!=1.f||CVar(TEXT("r.RayTracing.Enable"))!=1.f||CVar(TEXT("r.Lumen.HardwareRayTracing"))!=1.f||
       CVar(TEXT("r.DynamicGlobalIlluminationMethod"))!=1.f||CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode"))!=0.f)return false;
    Ratio=Sun->Intensity/PhotometricLease.OriginalActual;SunDirection=-Sun->GetForwardVector();
    return FMath::IsFinite(Ratio)&&Ratio>1.f&&SunDirection.Z>0.f&&!SunDirection.ContainsNaN();
#else
    (void)World;return false;
#endif
}
bool FStudioReferenceKey::Begin(UWorld& World,UDirectionalLightComponent* Sun,USkyLightComponent* Sky,
    UExponentialHeightFogComponent* Fog,FStudioLightBaseline B)
{
    if(Active||VolumeActive||DirectKeyActive||!IsInGameThread())return false;
    Diagnostic=PrivateReadback(World);LocalPlayable=LocalPreviewEnabled(&World)||HanamiAttendedPreviewEnabled(&World);
    const bool Owner04Live=HanamiReviewedOwner()&&HanamiAttendedPreviewEnabled(&World);
    // Ordinary play and old destinations are unchanged even with stray flags.
    if(HanamiPreview02PhotometricArm()&&(!Diagnostic||!LocalPlayable))return false;
    if(!Diagnostic&&!LocalPlayable)return true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Art's exact disposable manifest reaches the world-light lease before
    // the ordinary HUD startup. Start the SAME saved graphics owner first;
    // it is idempotent and reads this reviewed profile, not a second CVar
    // writer. Ordinary/default/attended owner routes retain their startup.
    if(HanamiPreview02ArtOverhaul()){
        const bool Reviewed05=HanamiPreview05Owner()&&HanamiAttendedPreviewEnabled(&World);
        if(Reviewed05){
            if(!LocalPlayable||Diagnostic||!Owner04Live||FApp::IsUnattended()||HanamiPreview02GroupedScope())return false;
        }else if(!HanamiPreview02Scope()||!Diagnostic||!LocalPlayable||Owner04Live||!HanamiPreview02GroupedScope()||HanamiPreview02PhotometricArm()!=2)return false;
        const float BeforeMaster=CVar(TEXT("r.RayTracing.Enable")),BeforeGI=CVar(TEXT("r.Lumen.HardwareRayTracing"));
        FieldVideo::Start();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_RENDERER_STARTUP typed_scope=1 owner04=0 owner05=%d before_master=%.0f before_hwgi=%.0f actual_master=%.0f actual_hwgi=%.0f actual_rt=%.0f actual_mode=%.0f shadow_supported=%.0f actual_capable=%d actual_running=%d saved_hardware=%d saved_lumen=%d existing_video_owner=1 release=0"),
            int32(Reviewed05),BeforeMaster,BeforeGI,CVar(TEXT("r.RayTracing.Enable")),CVar(TEXT("r.Lumen.HardwareRayTracing")),CVar(TEXT("r.RayTracing")),
            CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode")),CVar(TEXT("r.RayTracing.Shadows.Supported")),int32(FieldVideo::Capable()),int32(FieldVideo::Running()),int32(FieldVideo::Quality().Hardware),int32(FieldVideo::Quality().Lumen));
        if(!FieldVideo::Capable()||!FieldVideo::Running()||!FieldVideo::Quality().Hardware||!FieldVideo::Quality().Lumen||
            CVar(TEXT("r.RayTracing"))!=1.f||CVar(TEXT("r.RayTracing.Enable"))!=1.f||CVar(TEXT("r.Lumen.HardwareRayTracing"))!=1.f||
            CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode"))!=0.f||CVar(TEXT("r.RayTracing.Shadows.Supported"))!=1.f)return false;
    }
#endif
    WorldOwner=&World;SunOwner=Sun;SkyOwner=Sky;FogOwner=Fog;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_BASE owner_angle=%.4f,%.4f kelvin=%.2f use_temperature=%d key=%.5f sky=%.5f"),
        B.Angle.Pitch,B.Angle.Yaw,B.Kelvin,int32(B.UsesTemperature),B.Intensity,B.SkyIntensity);
    if(LocalPlayable||FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceVolume")))
    {
        const auto* Args=FCommandLine::Get();
        // The local player's quality setting remains theirs to edit; do not
        // force a global renderer override or refuse ordinary lower quality.
        if(LocalPlayable&&(CVar(TEXT("r.Fog"))<=0.f||CVar(TEXT("r.VolumetricFog"))<=0.f)){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_LOCAL_PREVIEW_VOLUME skipped=1 quality_disabled=1"));return !Owner04Live&&!HanamiPreview02PhotometricArm();
        }
        // Do not compete with existing Radiance shaft ownership or bypass
        // live renderer quality. Re-enable only the authored component bit.
        if(FParse::Param(Args,TEXT("RadianceForest"))||FParse::Param(Args,TEXT("RadianceShafts"))||
            FParse::Param(Args,TEXT("RadianceCloudShadow"))||FParse::Param(Args,TEXT("NoRadianceForest"))||
            CVar(TEXT("r.Fog"))<=0.f||CVar(TEXT("r.VolumetricFog"))<=0.f||
            !Fog||!Sun||!Fog->IsRegistered()||!Sun->IsRegistered()||Fog->GetWorld()!=&World||Sun->GetWorld()!=&World||
            !Fog->ShouldRender()||!Fog->ShouldComponentAddToScene()||!Fog->bRenderInMainPass||Fog->bHoldout||
            !(Fog->FogDensity>0.f&&Fog->FogMaxOpacity>0.f&&Fog->VolumetricFogDistance>0.f&&Fog->VolumetricFogExtinctionScale>0.f)||
            !Sun->CastShadows||!Sun->CastDynamicShadows||!Sun->bCastVolumetricShadow)
        {UE_LOG(LogTemp,Error,TEXT("STUDIO_REFERENCE_VOLUME rejected owner_or_quality"));return false;}
        const bool WasEnabled=Fog->bEnableVolumetricFog;
        if(!WasEnabled)Fog->SetVolumetricFog(true);
        VolumeActive=!WasEnabled&&Fog->bEnableVolumetricFog;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_REFERENCE_VOLUME admitted=%d changed=%d before=%d after=%d"),
            int32(Fog->bEnableVolumetricFog),int32(VolumeActive),int32(WasEnabled),int32(Fog->bEnableVolumetricFog));
        if(!Fog->bEnableVolumetricFog)return false;
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const int32 PhotometricArm=Owner04Live?2:HanamiPreview02PhotometricArm();
    if(PhotometricArm){
        if(PhotometricLease.Owner||!LocalPlayable||(!Owner04Live&&(!Diagnostic||!HanamiPreview02GroupedScope()))||!Sun||!Sky||!Fog||!Fog->bEnableVolumetricFog||
           Sun->GetWorld()!=&World||Sky->GetWorld()!=&World||!FMath::IsNearlyEqual(B.Intensity,PhotometricReferenceLux)||
           !FMath::IsNearlyEqual(B.SkyIntensity,1.f)||!FMath::IsNearlyEqual(Sun->Intensity,PhotometricReferenceLux)||
           !FMath::IsNearlyEqual(Fog->FogDensity,.0096f,.000001f)||!FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,.2f)||
           !FMath::IsNearlyEqual(Fog->VolumetricFogExtinctionScale,1.f)||!FMath::IsNearlyEqual(Sun->VolumetricScatteringIntensity,1.f)){End(B);return false;}
        USkyAtmosphereComponent* Atm=nullptr;
        for(TActorIterator<ASkyAtmosphere> It(&World);It;++It){auto* A=It->FindComponentByClass<USkyAtmosphereComponent>();
            if(!A||!A->IsRegistered()||!A->IsVisible()||A->bHiddenInGame||It->IsHidden())continue;
            if(Atm){End(B);return false;}Atm=A;}
        const auto Owner04SourceValid=[&](float Expected){return Atm&&Atm->IsRegistered()&&Sun->IsRegistered()&&Sky->IsRegistered()&&Sky->IsRealTimeCaptureEnabled()&&Sky->SourceType==SLS_CapturedScene&&Sun->IsUsedAsAtmosphereSunLight()&&Sun->GetAtmosphereSunLightIndex()==0&&FMath::IsNearlyEqual(Atm->MultiScatteringFactor,1.f)&&FMath::IsNearlyEqual(Sun->IndirectLightingIntensity,1.f)&&FMath::IsNearlyEqual(Sky->IndirectLightingIntensity,1.f)&&FMath::IsNearlyEqual(Sun->Intensity,Expected,.01f)&&!Sun->GetDirection().ContainsNaN()&&FMath::IsFinite(Sun->Temperature);};
        if(Owner04Live?!Owner04SourceValid(PhotometricReferenceLux):!ReadPhotometric(Atm,Sun,Sky,TEXT("authored"),1)){End(B);return false;}
        PhotometricLease={this,&World,Atm,PhotometricArm,B.Intensity,Sun->Intensity,B.Kelvin,Sun->Temperature,RichSolarSpectrum(PhotometricArm)};PhotometricLease.Owner04Live=Owner04Live;PhotometricLease.ForestEyeSun=Sun;
        if(PhotometricArm==2){
            auto* Cache=IConsoleManager::Get().FindConsoleVariable(PhotometricCacheCVar);
            if(!Cache||!FMath::IsFinite(Cache->GetFloat())||Cache->GetFloat()<-16.f||Cache->GetFloat()>16.f){End(B);return false;}
            PhotometricLease.OriginalCacheEV=Cache->GetFloat();PhotometricLease.OwnsCache=true;
            Cache->SetWithCurrentPriority(PhotometricCachedLightingEV);
            if(!FMath::IsNearlyEqual(Cache->GetFloat(),PhotometricCachedLightingEV,.0001f)){End(B);return false;}
            // Complete the one-time RT CVar propagation before the calibrated
            // light writes enqueue the new sky/Lumen captures. No per-frame flush.
            FlushRenderingCommands();PhotometricCacheActive.Store(!Owner04Live||HanamiReviewedOwnerSmoke());
            Owner05LiveEyeActive.Store(Owner04Live&&HanamiPreview05Smoke());
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CACHED_LIGHTING_LEASE stage=admitted arm=2 prior_ev=%.6f actual_ev=%.6f safe_min=-4 safe_max=16 physical_cache_scale_only=1 eye_policy_unchanged=1 release=0"),PhotometricLease.OriginalCacheEV,Cache->GetFloat());
            B.Intensity=PhotometricSolarSourceLux;Sun->SetIntensity(B.Intensity);if(PhotometricLease.Solar){B.Kelvin=NominalSolarKelvin;Sun->SetTemperature(B.Kelvin);}
        }
        if(HanamiPreview02ArtOverhaul()){
            auto* Inject=IConsoleManager::Get().FindConsoleVariable(ArtRayFogCVar);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_TRANSPORT_PRECONDITIONS owner04=%d arm=%d atmosphere=%d cast=%d dynamic=%d volumetric_shadow=%d support=%.0f rt=%.0f rt_enable=%.0f hwgi=%.0f mie_scatter=%.9g mie_absorb=%.9g injection_present=%d injection_prior=%d release=0"),
                int32(Owner04Live),PhotometricArm,int32(Atm!=nullptr),int32(Sun->CastShadows),int32(Sun->CastDynamicShadows),int32(Sun->bCastVolumetricShadow),
                CVar(TEXT("r.RayTracing.Shadows.Supported")),CVar(TEXT("r.RayTracing")),CVar(TEXT("r.RayTracing.Enable")),CVar(TEXT("r.Lumen.HardwareRayTracing")),
                Atm?Atm->MieScatteringScale:-1.f,Atm?Atm->MieAbsorptionScale:-1.f,int32(Inject!=nullptr),Inject?Inject->GetInt():-1);
            if((Owner04Live&&!HanamiPreview05Owner())||PhotometricArm!=2||!Atm||!Sun->CastShadows||!Sun->CastDynamicShadows||!Sun->bCastVolumetricShadow||
               CVar(TEXT("r.RayTracing.Shadows.Supported"))!=1.f||CVar(TEXT("r.RayTracing"))!=1.f||CVar(TEXT("r.RayTracing.Enable"))!=1.f||CVar(TEXT("r.Lumen.HardwareRayTracing"))!=1.f||
               !FMath::IsFinite(Atm->MieScatteringScale)||Atm->MieScatteringScale<=0.f||!FMath::IsFinite(Atm->MieAbsorptionScale)||Atm->MieAbsorptionScale<0.f){End(B);return false;}
            if(!Inject||(Inject->GetInt()!=0&&Inject->GetInt()!=1)){End(B);return false;}
            PhotometricLease.Art=true;PhotometricLease.ArtPhasePrior=Fog->VolumetricFogScatteringDistribution;
            PhotometricLease.ArtSunScatterPrior=Sun->VolumetricScatteringIntensity;PhotometricLease.ArtMieScatterPrior=Atm->MieScatteringScale;
            PhotometricLease.ArtMieAbsorbPrior=Atm->MieAbsorptionScale;PhotometricLease.ArtRayPrior=Sun->GetCastRaytracedShadow();
            PhotometricLease.ArtInjectionPrior=Inject->GetInt();PhotometricLease.ArtInjectionOwned=true;
            Inject->SetWithCurrentPriority(1);
            Fog->SetVolumetricFogScatteringDistribution(ArtFogPhase);Sun->SetVolumetricScatteringIntensity(ArtDirectionalVolume);
            Atm->SetMieScatteringScale(PhotometricLease.ArtMieScatterPrior*ArtAerosolFactor);
            Atm->SetMieAbsorptionScale(PhotometricLease.ArtMieAbsorbPrior*ArtAerosolFactor);
            Sun->SetCastRaytracedShadows(ECastRayTracedShadow::Enabled);
            if(!ArtTransportOwned(Sun,Fog,Atm)){End(B);return false;}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_TRANSPORT admission=1 source_lux=%.6f nominal_solar_kelvin=%.2f fog_phase=%.6f directional_volume=%.6f clear_aerosol_factor=%.6f fog_extinction=%.6f real_sky=1 hwgi=1 ray_sun=1 injection=1 cache_ev=8 authored_art_response=1 measured_atmosphere=0 actual_gpu_path_pending=1 release=0"),Sun->Intensity,Sun->Temperature,Fog->VolumetricFogScatteringDistribution,Sun->VolumetricScatteringIntensity,ArtAerosolFactor,Fog->VolumetricFogExtinctionScale);
        }
        // Same captured SkyAtmosphere, Lumen transport, material parameters and native eye.
        // The existing Sunset owner continues to apply the actual rain/angle/temperature.
        if(Owner04Live?!Owner04SourceValid(PhotometricSolarSourceLux):!ReadPhotometric(Atm,Sun,Sky,TEXT("admitted"),PhotometricArm)){End(B);return false;}
        if(Owner04Live){if(HanamiPreview05Owner()){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW05_LIVE_LIGHT owner=1 actual_source_lux=%.6f cache_ev=%.6f live_climate=1 fixture_ev=0 ordinary_auto=1 release=0"),Sun->Intensity,CVar(PhotometricCacheCVar));}else {UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW04_LIVE_LIGHT owner=1 actual_source_lux=%.6f cache_ev=%.6f live_climate=1 fixture_ev=0 ordinary_auto=1 release=0"),Sun->Intensity,CVar(PhotometricCacheCVar));}}
        if(HanamiPreview02CompositeSpectrumArm())
        {
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_COMPOSITE_SPECTRUM arm=%d actual_source_lux=%.6f actual_source_kelvin=%.2f cache_ev=%.6f same_source_lux=1 original_atmosphere=1 no_grade_change=1 nominal_solar_not_measured=1 release=0"),HanamiPreview02CompositeSpectrumArm(),Sun->Intensity,Sun->Temperature,CVar(PhotometricCacheCVar));
        }
        return true;
    }
    FString AerosolArm;
    if(FParse::Value(FCommandLine::Get(),TEXT("StudioAtmosphereAerosol="),AerosolArm))
    {
        if(AerosolStudy.Lease||!Diagnostic||LocalPlayable||!AerosolStudyScope(World,AerosolArm)||!Sun||!Sky||!Fog||
            !Sky->IsRegistered()||Sky->GetWorld()!=&World||!Sky->IsRealTimeCaptureEnabled()||Sky->SourceType!=SLS_CapturedScene||
            !Sun->IsUsedAsAtmosphereSunLight()||Sun->GetAtmosphereSunLightIndex()!=0||!Fog->bEnableVolumetricFog||
            !FMath::IsNearlyEqual(B.Intensity,8.f)||!FMath::IsNearlyEqual(B.Kelvin,4900.f)||!FMath::IsNearlyEqual(B.SkyIntensity,1.f)||
            !FMath::IsNearlyEqual(Fog->FogDensity,.0096f,.000001f)||!FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,.2f)||
            !FMath::IsNearlyEqual(Fog->VolumetricFogExtinctionScale,1.f)||!FMath::IsNearlyEqual(Sun->VolumetricScatteringIntensity,1.f))
        {UE_LOG(LogTemp,Error,TEXT("STUDIO_AEROSOL rejected owner_or_scope"));End(B);return false;}
        USkyAtmosphereComponent* Atm=nullptr;
        for(TActorIterator<ASkyAtmosphere> It(&World);It;++It)
        {
            auto* Candidate=It->FindComponentByClass<USkyAtmosphereComponent>();
            if(!Candidate||!Candidate->IsRegistered()||!Candidate->IsVisible()||Candidate->bHiddenInGame||It->IsHidden())continue;
            if(Atm){UE_LOG(LogTemp,Error,TEXT("STUDIO_AEROSOL rejected multiple_visible_atmospheres"));End(B);return false;}
            Atm=Candidate;
        }
        if(!Atm){UE_LOG(LogTemp,Error,TEXT("STUDIO_AEROSOL rejected no_visible_atmosphere"));End(B);return false;}
        ReadAerosolSource(*Atm,TEXT("AuthoredBefore"),GFrameCounter);
        // Do not treat an authored luminance tint or disabled aerosol as a
        // physically neutral atmosphere. Its real before readback is retained.
        if(!FMath::IsFinite(Atm->MieScatteringScale)||Atm->MieScatteringScale<=0.f||
           !FMath::IsFinite(Atm->MieAbsorptionScale)||Atm->MieAbsorptionScale<0.f||
           !Atm->SkyLuminanceFactor.Equals(FLinearColor::White,.0001f)||
           !Atm->SkyAndAerialPerspectiveLuminanceFactor.Equals(FLinearColor::White,.0001f)||
           !FMath::IsNearlyEqual(Atm->AerialPespectiveViewDistanceScale,1.f,.0001f)||!Atm->bRenderInMainPass||Atm->bHoldout||CVar(TEXT("r.SkyAtmosphere"))!=1.f||CVar(TEXT("r.SkyAtmosphere.UseCookedLUTs"))!=0.f)
        {UE_LOG(LogTemp,Error,TEXT("STUDIO_AEROSOL rejected authored_art_direction_or_invalid_aerosol"));End(B);return false;}
        AerosolStudy.Lease=this;AerosolStudy.World=&World;AerosolStudy.Atmosphere=Atm;
        AerosolStudy.OriginalScatter=Atm->MieScatteringScale;AerosolStudy.OriginalAbsorb=Atm->MieAbsorptionScale;
        AerosolStudy.Factor=AerosolArm==TEXT("clear65")?.65f:1.f;
        if(AerosolStudy.Factor!=1.f)
        {
            Atm->SetMieScatteringScale(AerosolStudy.OriginalScatter*AerosolStudy.Factor);
            Atm->SetMieAbsorptionScale(AerosolStudy.OriginalAbsorb*AerosolStudy.Factor);
        }
        const bool Exact=AerosolOwned();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_AEROSOL admitted=%d arm=%s factor=%.6f weather_measured=0 fixed_ev=-4.614979"),
            int32(Exact),*AerosolArm,AerosolStudy.Factor);
        if(!Exact){End(B);return false;}
        return true;
    }
    FString ShaftArm;
    if(FParse::Value(FCommandLine::Get(),TEXT("StudioShaftPhaseStudy="),ShaftArm))
    {
        const TCHAR* Args=FCommandLine::Get();FString Dir,Transport,EVText;float EV=0.f;
        const bool Trial=ShaftArm==TEXT("phase45");
        if((!Trial&&ShaftArm!=TEXT("baseline"))||ShaftPhase.Lease||!Diagnostic||LocalPlayable||
            !FParse::Value(Args,TEXT("UserDir="),Dir)||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-ShaftPhase-"))||
            !FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||!FParse::Param(Args,TEXT("StudioMaterialMatched"))||!FParse::Param(Args,TEXT("StudioReferenceVolume"))||
            !FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||
            !FParse::Value(Args,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(EV,*EVText)||!FMath::IsNearlyEqual(EV,-4.614979f,.00001f)||
            FParse::Param(Args,TEXT("StudioDirectKeyWitness"))||FParse::Param(Args,TEXT("StudioDirectKeyTrial"))||
            FParse::Param(Args,TEXT("StudioReferenceKey"))||FParse::Param(Args,TEXT("StudioReferenceGrade"))||
            FParse::Param(Args,TEXT("StudioHighlightContrastWitness"))||FParse::Param(Args,TEXT("StudioHighlightContrastTrial"))||
            FParse::Param(Args,TEXT("StudioTransportSequence"))||!Sun||!Sky||!Fog||
            !Fog->bEnableVolumetricFog||!Sun->CastShadows||!Sun->CastDynamicShadows||!Sun->bCastVolumetricShadow||
            !FMath::IsNearlyEqual(Fog->FogDensity,.0096f,.000001f)||!FMath::IsNearlyEqual(Fog->VolumetricFogExtinctionScale,1.f)||
            !FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,.2f)||!FMath::IsNearlyEqual(Fog->VolumetricFogDistance,6000.f)||
            !FMath::IsNearlyEqual(Sun->VolumetricScatteringIntensity,1.f)||!FMath::IsNearlyEqual(B.Intensity,8.f)||
            !FMath::IsNearlyEqual(B.Kelvin,4900.f)||!FMath::IsNearlyEqual(B.SkyIntensity,1.f)||!B.UsesTemperature||
            !Sky->IsRealTimeCaptureEnabled())
        {UE_LOG(LogTemp,Error,TEXT("STUDIO_SHAFT_PHASE rejected owner_or_scope"));End(B);return false;}
        ShaftPhase.Lease=this;ShaftPhase.World=&World;
        ShaftPhase.Original=Fog->VolumetricFogScatteringDistribution;
        ShaftPhase.Expected=Trial?.45f:ShaftPhase.Original;
        if(Trial)Fog->SetVolumetricFogScatteringDistribution(ShaftPhase.Expected);
        const bool Exact=FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,ShaftPhase.Expected);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHAFT_PHASE admitted=%d arm=%s original=%.6f actual=%.6f fixed_ev=%.6f"),
            int32(Exact),*ShaftArm,ShaftPhase.Original,Fog->VolumetricFogScatteringDistribution,EV);
        if(!Exact){End(B);return false;}
        return true;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("StudioDirectKeyWitness"))||FParse::Param(FCommandLine::Get(),TEXT("StudioDirectKeyTrial")))
    {
        const TCHAR* StudyArgs=FCommandLine::Get();FString Mode,EVText;float FixedEV=0.f;
        const bool Trial=FParse::Param(StudyArgs,TEXT("StudioDirectKeyTrial"));
        // Exactly the actual 020e clear-day physical baseline, not a general
        // lighting or post-process owner. Leave the sky multiplier and actual
        // realtime capture untouched: the captured sky may respond to the sun.
        if(!Diagnostic||LocalPlayable||!FParse::Param(StudyArgs,TEXT("StudioDirectKeyWitness"))||
            !FParse::Param(StudyArgs,TEXT("StudioMaterialMatched"))||!FParse::Param(StudyArgs,TEXT("WildwoodStudioCoverage"))||
            FParse::Param(StudyArgs,TEXT("StudioGroundWeightsA"))||FParse::Param(StudyArgs,TEXT("StudioGroundWeightsB"))||
            FParse::Param(StudyArgs,TEXT("StudioReferenceKey"))||FParse::Param(StudyArgs,TEXT("StudioReferenceGrade"))||
            FParse::Param(StudyArgs,TEXT("StudioHighlightContrastWitness"))||FParse::Param(StudyArgs,TEXT("StudioHighlightContrastTrial"))||
            FParse::Param(StudyArgs,TEXT("StudioTransportSequence"))||!FParse::Value(StudyArgs,TEXT("StudioLightTransport="),Mode)||Mode!=TEXT("baseline")||
            !FParse::Value(StudyArgs,TEXT("StudioFixedEV="),EVText)||!LexTryParseString(FixedEV,*EVText)||!FMath::IsNearlyEqual(FixedEV,-4.614979f,.00001f)||
            !Sun||!Sky||!Sun->IsRegistered()||!Sky->IsRegistered()||Sun->GetWorld()!=&World||Sky->GetWorld()!=&World||
            Sun->Mobility!=EComponentMobility::Movable||Sky->Mobility!=EComponentMobility::Movable||!Sun->IsUsedAsAtmosphereSunLight()||Sun->GetAtmosphereSunLightIndex()!=0||
            Sky->SourceType!=SLS_CapturedScene||!Sky->IsRealTimeCaptureEnabled()||!Sun->CastShadows||!Sun->CastDynamicShadows||!Sun->bCastVolumetricShadow||
            !FMath::IsNearlyEqual(B.Intensity,8.f)||!FMath::IsNearlyEqual(B.SkyIntensity,1.f)||!FMath::IsNearlyEqual(B.Kelvin,4900.f)||!B.UsesTemperature||
            !FMath::IsNearlyEqual(Sun->Intensity,8.f)||!FMath::IsNearlyEqual(Sky->Intensity,1.f))
        {UE_LOG(LogTemp,Error,TEXT("STUDIO_DIRECT_KEY rejected owner_or_scope"));End(B);return false;}
        DirectKeyWitness=true;DirectKeyOriginalBase=B.Intensity;DirectKeyOriginalActual=Sun->Intensity;
        if(Trial){DirectKeyActive=true;B.Intensity=6.f;Sun->SetIntensity(B.Intensity);}
        const bool Exact=FMath::IsNearlyEqual(Sun->Intensity,Trial?6.f:8.f)&&FMath::IsNearlyEqual(Sky->Intensity,1.f)&&Sky->IsRealTimeCaptureEnabled();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_DIRECT_KEY admitted=%d trial=%d original_lux=%.6f actual_lux=%.6f sky_multiplier=%.6f fixed_ev=%.6f captured_sky_unlocked=1"),
            int32(Exact),int32(Trial),DirectKeyOriginalActual,Sun->Intensity,Sky->Intensity,FixedEV);
        if(!Exact){End(B);return false;}
        return true;
    }
#endif
    if(!FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceKey")))return true;
    if(!Sun||!Sky||!Sun->IsRegistered()||!Sky->IsRegistered()||
        Sun->GetWorld()!=&World||Sky->GetWorld()!=&World||
        Sun->Mobility!=EComponentMobility::Movable||Sky->Mobility!=EComponentMobility::Movable||
        !Sun->IsUsedAsAtmosphereSunLight()||Sun->GetAtmosphereSunLightIndex()!=0||
        Sky->SourceType!=SLS_CapturedScene||!FMath::IsFinite(B.Kelvin)||!FMath::IsFinite(B.Intensity)||!FMath::IsFinite(B.SkyIntensity))
    {
        UE_LOG(LogTemp,Error,TEXT("STUDIO_REFERENCE_KEY rejected existing source owners unavailable"));End(B);return false;
    }
    OriginalAngle=B.Angle;OriginalKelvin=B.Kelvin;OriginalUsesTemperature=B.UsesTemperature;
    OriginalIntensity=B.Intensity;OriginalSky=B.SkyIntensity;
    OriginalActualAngle=Sun->GetComponentRotation();OriginalActualKelvin=Sun->Temperature;
    OriginalActualUsesTemperature=Sun->bUseTemperature;OriginalActualIntensity=Sun->Intensity;
    OriginalActualSky=Sky->Intensity;OriginalRealtime=Sky->bRealTimeCapture;
    Active=true;
    // Preserve normal time/rain computation; only change its initial
    // authored key and physically captured sky base. No additional light,
    // fog, exposure, postprocess, shadow or renderer setting is touched.
    B.Angle=ReferenceAngle;B.Kelvin=ReferenceKelvin;B.UsesTemperature=true;
    B.Intensity=ReferenceIntensity;B.SkyIntensity=ReferenceSky;
    Sun->SetWorldRotation(B.Angle);Sun->SetUseTemperature(B.UsesTemperature);
    Sun->SetTemperature(B.Kelvin);Sun->SetIntensity(B.Intensity);
    Sky->SetIntensity(B.SkyIntensity);
    if(!OriginalRealtime)Sky->SetRealTimeCaptureEnabled(true);
    const bool Exact=Sun->GetComponentRotation().Equals(B.Angle,.001)&&Sun->bUseTemperature&&
        FMath::IsNearlyEqual(Sun->Temperature,B.Kelvin)&&FMath::IsNearlyEqual(Sun->Intensity,B.Intensity)&&
        FMath::IsNearlyEqual(Sky->Intensity,B.SkyIntensity)&&Sky->IsRealTimeCaptureEnabled();
    UE_LOG(LogTemp,Display,TEXT("STUDIO_REFERENCE_KEY admitted=%d key=%.5f kelvin=%.2f pitch=%.4f yaw=%.4f sky=%.5f capture=%d"),
        int32(Exact),Sun->Intensity,Sun->Temperature,Sun->GetComponentRotation().Pitch,Sun->GetComponentRotation().Yaw,
        Sky->Intensity,int32(Sky->IsRealTimeCaptureEnabled()));
    if(!Exact){End(B);return false;}
    return true;
}
void FStudioReferenceKey::Read(const AActor& Owner,const FString& Stage)const
{
    if(!IsInGameThread()||!Owner.GetWorld()||Owner.GetWorld()!=WorldOwner.Get()||Stage.IsEmpty())return;
    if(LocalPlayable&&LocalPreviewEnabled(Owner.GetWorld())){
        const auto* LocalFog=FogOwner.Get();const auto* LocalSun=SunOwner.Get();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_LOCAL_PREVIEW_RENDERER stage=%s rt=%.0f rt_enabled=%.0f hwgi=%.0f gi=%.0f vsm=%.0f rt_sun=%d volume=%.0f component_volume=%d"),
            *Stage,CVar(TEXT("r.RayTracing")),CVar(TEXT("r.RayTracing.Enable")),CVar(TEXT("r.Lumen.HardwareRayTracing")),CVar(TEXT("r.DynamicGlobalIlluminationMethod")),CVar(TEXT("r.Shadow.Virtual.Enable")),LocalSun?int32(LocalSun->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled):-1,CVar(TEXT("r.VolumetricFog")),int32(LocalFog&&LocalFog->bEnableVolumetricFog));
    }
    if(!Diagnostic||!PrivateReadback(*Owner.GetWorld()))return;
    const auto* Sun=SunOwner.Get();const auto* Sky=SkyOwner.Get();const auto* Fog=FogOwner.Get();
    const uint64 Frame=GFrameCounter;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_STAGE stage=%s frame=%llu profile=%s gi_method=%.0f lumen_diffuse=%.0f hardware_lumen=%.0f vsm=%.0f volumetric=%.0f fog=%.0f"),
        *Stage,Frame,Active?TEXT("reference_key"):TEXT("baseline"),CVar(TEXT("r.DynamicGlobalIlluminationMethod")),CVar(TEXT("r.Lumen.DiffuseIndirect.Allow")),
        CVar(TEXT("r.Lumen.HardwareRayTracing")),CVar(TEXT("r.Shadow.Virtual.Enable")),CVar(TEXT("r.VolumetricFog")),CVar(TEXT("r.Fog")));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_LENS_CALIBRATION stage=%s frame=%llu attenuation=%.8g extended=%.0f"),*Stage,Frame,CVar(TEXT("r.EyeAdaptation.LensAttenuation")),CVar(TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange")));
    if(Sun)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_KEY stage=%s frame=%llu component=%s pitch=%.5f yaw=%.5f lux=%.6f kelvin=%.2f use_temperature=%d cast_shadow=%d dynamic=%d volumetric_shadow=%d scatter=%.4f disk=%.4f"),
        *Stage,Frame,*Sun->GetPathName(),Sun->GetComponentRotation().Pitch,Sun->GetComponentRotation().Yaw,Sun->Intensity,Sun->Temperature,int32(Sun->bUseTemperature),
        int32(Sun->CastShadows),int32(Sun->CastDynamicShadows),int32(Sun->bCastVolumetricShadow),Sun->VolumetricScatteringIntensity,Sun->LightSourceAngle);
    if(Sky)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_SKY stage=%s frame=%llu component=%s intensity=%.6f indirect=%.5f scatter=%.5f shadow=%d realtime_requested=%d realtime_effective=%d source=%d"),
        *Stage,Frame,*Sky->GetPathName(),Sky->Intensity,Sky->IndirectLightingIntensity,Sky->VolumetricScatteringIntensity,int32(Sky->CastShadows),
        int32(Sky->bRealTimeCapture),int32(Sky->IsRealTimeCaptureEnabled()),int32(Sky->SourceType));
    if(DirectKeyWitness&&Sun&&Sky)UE_LOG(LogTemp,Display,TEXT("STUDIO_DIRECT_KEY_STAGE stage=%s frame=%llu trial=%d actual_lux=%.6f expected_clear_lux=%.6f sky_multiplier=%.6f capture=%d rt_enable=%.0f hwgi=%.0f vsm=%.0f lighting=%.0f"),
        *Stage,Frame,int32(DirectKeyActive),Sun->Intensity,DirectKeyActive?6.f:8.f,Sky->Intensity,int32(Sky->IsRealTimeCaptureEnabled()),
        CVar(TEXT("r.RayTracing.Enable")),CVar(TEXT("r.Lumen.HardwareRayTracing")),CVar(TEXT("r.Shadow.Virtual.Enable")),CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode")));
    if(Fog)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_FOG stage=%s frame=%llu density=%.7f falloff=%.5f start_cm=%.2f extinction=%.5f phase=%.5f volume=%d distance_cm=%.2f"),
        *Stage,Frame,Fog->FogDensity,Fog->FogHeightFalloff,Fog->StartDistance,Fog->VolumetricFogExtinctionScale,Fog->VolumetricFogScatteringDistribution,
        int32(Fog->bEnableVolumetricFog),Fog->VolumetricFogDistance);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(PhotometricLease.Owner==this&&!PhotometricLease.Owner04Live&&PhotometricLease.World.Get()==Owner.GetWorld()){
        if(PhotometricLease.Art){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_TRANSPORT_STAGE stage=%s owned=%d actual_gpu_path_pending=1 release=0"),*Stage,int32(ArtTransportOwned(SunOwner.Get(),FogOwner.Get(),PhotometricLease.Atmosphere.Get())));
        }
        if(PhotometricLease.OwnsCache){const float CacheEV=CVar(PhotometricCacheCVar);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CACHED_LIGHTING_STAGE stage=%s actual_ev=%.6f owned=%d release=0"),*Stage,CacheEV,int32(FMath::IsNearlyEqual(CacheEV,PhotometricCachedLightingEV,.0001f)));}

        if(!ReadPhotometric(PhotometricLease.Atmosphere.Get(),Sun,Sky,*Stage,PhotometricLease.Arm))
            UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_PHOTOMETRIC_HOLD stage=%s clear_reference_unmatched=1 release=0"),*Stage);
    }
    if(AerosolStudy.Lease==this&&AerosolStudy.World.Get()==Owner.GetWorld())
    {
        UE_LOG(LogTemp,Display,TEXT("STUDIO_AEROSOL_STAGE stage=%s frame=%llu ready=%d actual_capture=%d sky_lower_black=%d lower_rgb=%.9g,%.9g,%.9g"),*Stage,Frame,int32(AerosolOwned()),int32(Sky&&Sky->IsRealTimeCaptureEnabled()),
            Sky?int32(Sky->bLowerHemisphereIsBlack):-1,Sky?Sky->LowerHemisphereColor.R:-1.f,Sky?Sky->LowerHemisphereColor.G:-1.f,Sky?Sky->LowerHemisphereColor.B:-1.f);
        if(const auto* Atm=AerosolStudy.Atmosphere.Get())ReadAerosolSource(*Atm,*Stage,Frame);
    }
    if(ShaftPhase.Lease==this&&ShaftPhase.World.Get()==Owner.GetWorld()&&Fog&&Sun&&Sky)
    {
        const auto* Camera=UGameplayStatics::GetPlayerCameraManager(&Owner,0);
        const double Cosine=Camera?FVector::DotProduct(Camera->GetCameraCacheView().Rotation.Vector(),-Sun->GetForwardVector()):2.;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHAFT_PHASE_STAGE stage=%s frame=%llu expected=%.6f actual=%.6f camera_sun_cos=%.8f rt=%.0f rt_enable=%.0f hwgi=%.0f gi=%.0f vsm=%.0f lighting=%.0f ray_sun=%d fog_inject_rt=%.0f grid=%.0f slices=%.0f"),
            *Stage,Frame,ShaftPhase.Expected,Fog->VolumetricFogScatteringDistribution,Cosine,
            CVar(TEXT("r.RayTracing")),CVar(TEXT("r.RayTracing.Enable")),CVar(TEXT("r.Lumen.HardwareRayTracing")),
            CVar(TEXT("r.DynamicGlobalIlluminationMethod")),CVar(TEXT("r.Shadow.Virtual.Enable")),CVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode")),
            int32(Sun->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled),CVar(TEXT("r.VolumetricFog.InjectRaytracedLights")),
            CVar(TEXT("r.VolumetricFog.GridPixelSize")),CVar(TEXT("r.VolumetricFog.GridSizeZ")));
        // Native renderer pass execution is independently qualified by GPU trace;
        // component eligibility alone is not proof of the selected forward proxy.
        if(FParse::Param(FCommandLine::Get(),TEXT("StudioRayFogInjectionWitness")))
            UE_LOG(LogTemp,Display,TEXT("STUDIO_RAY_FOG_ELIGIBILITY stage=%s frame=%llu support=%.0f rt_enable=%d atmosphere=%d movable=%d shadow=%d dynamic=%d volumetric_shadow=%d ray_sun=%d injection=%.0f"),
                *Stage,Frame,CVar(TEXT("r.RayTracing.Shadows.Supported")),int32(CVar(TEXT("r.RayTracing.Enable"))==1.f),
                int32(Sun->IsUsedAsAtmosphereSunLight()),int32(Sun->Mobility==EComponentMobility::Movable),int32(Sun->CastShadows),
                int32(Sun->CastDynamicShadows),int32(Sun->bCastVolumetricShadow),
                int32(Sun->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled),CVar(TEXT("r.VolumetricFog.InjectRaytracedLights")));
    }
#endif
    if(const auto* Camera=UGameplayStatics::GetPlayerCameraManager(&Owner,0))
    {
        // Actual camera cache, distinct from the final family/GBuffer.
        const auto& View=Camera->GetCameraCacheView();const auto& P=View.PostProcessSettings;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_CAMERA stage=%s frame=%llu eye=%.4f,%.4f,%.4f aim=%.5f,%.5f,%.5f fov=%.4f blend=%.4f bias=%.5f min=%.5f max=%.5f highlight=%.5f shadow=%.5f indirect=%.5f leak=%.5f"),
            *Stage,Frame,View.Location.X,View.Location.Y,View.Location.Z,View.Rotation.Pitch,View.Rotation.Yaw,View.Rotation.Roll,View.FOV,View.PostProcessBlendWeight,
            P.AutoExposureBias,P.AutoExposureMinBrightness,P.AutoExposureMaxBrightness,P.LocalExposureHighlightContrastScale,P.LocalExposureShadowContrastScale,P.IndirectLightingIntensity,P.LumenSkylightLeaking);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_GRADE stage=%s frame=%llu reference_requested=%d bias_override=%d highlight_override=%d shadow_override=%d bloom=%.5f bloom_override=%d"),
            *Stage,Frame,int32(FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceGrade"))),int32(P.bOverride_AutoExposureBias),
            int32(P.bOverride_LocalExposureHighlightContrastScale),int32(P.bOverride_LocalExposureShadowContrastScale),P.BloomIntensity,int32(P.bOverride_BloomIntensity));
    }
    // Actual registered material interfaces; named authored SSS parameters
    // are logged only if they exist. A slot/model is not a GBuffer pixel.
    TInlineComponentArray<UMeshComponent*> Components(&Owner);TSet<const UMaterialInterface*> Seen;
    for(const auto* Mesh:Components)
    {
        if(!IsValid(Mesh)||!Mesh->IsRegistered()||!Mesh->ComponentHasTag(TEXT("WildwoodStudioArt")))continue;
        for(int32 I=0;I<Mesh->GetNumMaterials();++I)
        {
            const auto* Mat=Mesh->GetMaterial(I);
            if(!Mat||Seen.Contains(Mat)||Seen.Num()>=64)continue;
            Seen.Add(Mat);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_MAT stage=%s frame=%llu interface=%s models=%u two_sided=%d foliage=%d blend=%d"),
                *Stage,Frame,*Mat->GetPathName(),uint32(Mat->GetShadingModels().GetShadingModelField()),int32(Mat->IsTwoSided()),
                int32(Mat->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage)),int32(Mat->GetBlendMode()));
            TArray<FMaterialParameterInfo> Params;TArray<FGuid> Ids;Mat->GetAllVectorParameterInfo(Params,Ids);
            for(const auto& Param:Params)
            {
                const FString Name=Param.Name.ToString();
                if(!Name.Contains(TEXT("Subsurface"),ESearchCase::IgnoreCase)&&!Name.Contains(TEXT("SSS"),ESearchCase::IgnoreCase))continue;
                FLinearColor Value;
                if(Mat->GetVectorParameterValue(FHashedMaterialParameterInfo(Param),Value))
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_LIGHT_SSS stage=%s frame=%llu interface=%s parameter=%s value=%.6f,%.6f,%.6f,%.6f"),
                        *Stage,Frame,*Mat->GetPathName(),*Name,Value.R,Value.G,Value.B,Value.A);
            }
        }
        if(Seen.Num()>=64)break;
    }
}
void FStudioReferenceKey::End(FStudioLightBaseline B)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(PhotometricLease.Owner==this&&IsInGameThread()){
        auto* Sun=SunOwner.Get();const float Expected=PhotometricLease.Arm==2?PhotometricSolarSourceLux:PhotometricReferenceLux;
        const bool Owned=FMath::IsNearlyEqual(B.Intensity,Expected)&&(!PhotometricLease.Solar||FMath::IsNearlyEqual(B.Kelvin,NominalSolarKelvin));
        if(Owned&&PhotometricLease.Arm==2){B.Intensity=PhotometricLease.OriginalBase;if(PhotometricLease.Solar)B.Kelvin=PhotometricLease.OriginalKelvin;if(Sun&&Sun->GetWorld()==PhotometricLease.World.Get()){Sun->SetIntensity(PhotometricLease.OriginalActual);if(PhotometricLease.Solar)Sun->SetTemperature(PhotometricLease.OriginalActualKelvin);}}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PHOTOMETRIC_RELEASE arm=%d owned=%d original_base_restored=%d original_kelvin_restored=%d release=0"),PhotometricLease.Arm,int32(Owned),int32(FMath::IsNearlyEqual(B.Intensity,PhotometricLease.OriginalBase)),int32(FMath::IsNearlyEqual(B.Kelvin,PhotometricLease.OriginalKelvin)));
        if(PhotometricLease.Art){
            auto* Fog=FogOwner.Get();auto* Atm=PhotometricLease.Atmosphere.Get();auto* Inject=IConsoleManager::Get().FindConsoleVariable(ArtRayFogCVar);
            const bool ArtOwned=ArtTransportOwned(Sun,Fog,Atm);
            if(Fog&&FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,ArtFogPhase))Fog->SetVolumetricFogScatteringDistribution(PhotometricLease.ArtPhasePrior);
            if(Sun&&FMath::IsNearlyEqual(Sun->VolumetricScatteringIntensity,ArtDirectionalVolume))Sun->SetVolumetricScatteringIntensity(PhotometricLease.ArtSunScatterPrior);
            if(Atm&&FMath::IsNearlyEqual(Atm->MieScatteringScale,PhotometricLease.ArtMieScatterPrior*ArtAerosolFactor,1.e-8f))Atm->SetMieScatteringScale(PhotometricLease.ArtMieScatterPrior);
            if(Atm&&FMath::IsNearlyEqual(Atm->MieAbsorptionScale,PhotometricLease.ArtMieAbsorbPrior*ArtAerosolFactor,1.e-8f))Atm->SetMieAbsorptionScale(PhotometricLease.ArtMieAbsorbPrior);
            if(Sun&&Sun->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled)Sun->SetCastRaytracedShadows(PhotometricLease.ArtRayPrior);
            if(PhotometricLease.ArtInjectionOwned&&Inject&&Inject->GetInt()==1)Inject->SetWithCurrentPriority(PhotometricLease.ArtInjectionPrior);
            const bool Restored=Fog&&Sun&&Atm&&Inject&&FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,PhotometricLease.ArtPhasePrior)&&
                FMath::IsNearlyEqual(Sun->VolumetricScatteringIntensity,PhotometricLease.ArtSunScatterPrior)&&FMath::IsNearlyEqual(Atm->MieScatteringScale,PhotometricLease.ArtMieScatterPrior,1.e-8f)&&
                FMath::IsNearlyEqual(Atm->MieAbsorptionScale,PhotometricLease.ArtMieAbsorbPrior,1.e-8f)&&Sun->GetCastRaytracedShadow()==PhotometricLease.ArtRayPrior&&Inject->GetInt()==PhotometricLease.ArtInjectionPrior;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_TRANSPORT_RELEASE owned=%d restored=%d release=0"),int32(ArtOwned),int32(Restored));
        }
        if(PhotometricLease.OwnsCache){
            PhotometricCacheActive.Store(false);
            Owner05LiveEyeActive.Store(false);
            auto* Cache=IConsoleManager::Get().FindConsoleVariable(PhotometricCacheCVar);
            const bool CacheOwned=Cache&&FMath::IsNearlyEqual(Cache->GetFloat(),PhotometricCachedLightingEV,.0001f);
            if(CacheOwned){Cache->SetWithCurrentPriority(PhotometricLease.OriginalCacheEV);FlushRenderingCommands();}
            const float After=Cache?Cache->GetFloat():0.f;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CACHED_LIGHTING_RELEASE arm=2 owned=%d prior_ev=%.6f actual_ev=%.6f original_restored=%d release=0"),int32(CacheOwned),PhotometricLease.OriginalCacheEV,After,int32(Cache&&FMath::IsNearlyEqual(After,PhotometricLease.OriginalCacheEV,.0001f)));
        }
        if(PhotometricLease.Owner04Live){if(HanamiPreview05Owner()){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW05_LIVE_LIGHT_RELEASE owned=%d base_restored=%d live_climate=1 fixture_ev=0 release=0"),int32(Owned),int32(FMath::IsNearlyEqual(B.Intensity,PhotometricLease.OriginalBase)));}else {UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW04_LIVE_LIGHT_RELEASE owned=%d base_restored=%d live_climate=1 fixture_ev=0 release=0"),int32(Owned),int32(FMath::IsNearlyEqual(B.Intensity,PhotometricLease.OriginalBase)));}}
        PhotometricLease=FPhotometricLease{};
    }
    if(AerosolStudy.Lease==this&&IsInGameThread())
    {
        const bool Owned=AerosolOwned();
        auto* Atm=AerosolStudy.Atmosphere.Get();
        if(Atm&&Atm->GetWorld()==AerosolStudy.World.Get()&&AerosolStudy.Factor!=1.f)
        {
            // If a setter failed midway, return the still-owned field only;
            // never overwrite a different owner changing its component.
            if(FMath::IsNearlyEqual(Atm->MieScatteringScale,AerosolStudy.OriginalScatter*AerosolStudy.Factor,1.e-8f))
                Atm->SetMieScatteringScale(AerosolStudy.OriginalScatter);
            if(FMath::IsNearlyEqual(Atm->MieAbsorptionScale,AerosolStudy.OriginalAbsorb*AerosolStudy.Factor,1.e-8f))
                Atm->SetMieAbsorptionScale(AerosolStudy.OriginalAbsorb);
        }
        const bool Restored=Owned&&Atm&&FMath::IsNearlyEqual(Atm->MieScatteringScale,AerosolStudy.OriginalScatter,1.e-8f)&&FMath::IsNearlyEqual(Atm->MieAbsorptionScale,AerosolStudy.OriginalAbsorb,1.e-8f);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_AEROSOL released owned=%d restored=%d"),int32(Owned),int32(Restored));
        AerosolStudy=FAerosolStudyState{};
    }
    if(ShaftPhase.Lease==this&&IsInGameThread())
    {
        auto* Fog=FogOwner.Get();
        const bool Owned=Fog&&Fog->GetWorld()==ShaftPhase.World.Get()&&FMath::IsNearlyEqual(Fog->VolumetricFogScatteringDistribution,ShaftPhase.Expected);
        if(Owned&&ShaftPhase.Expected!=ShaftPhase.Original)Fog->SetVolumetricFogScatteringDistribution(ShaftPhase.Original);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHAFT_PHASE released owned=%d"),int32(Owned));
        ShaftPhase=FShaftPhaseState{};
    }
#endif
    if(DirectKeyActive&&IsInGameThread()){
        const bool Owned=FMath::IsNearlyEqual(B.Intensity,6.f);auto* Sun=SunOwner.Get();
        if(Owned){B.Intensity=DirectKeyOriginalBase;if(Sun&&Sun->GetWorld()==WorldOwner.Get())Sun->SetIntensity(DirectKeyOriginalActual);}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_DIRECT_KEY released owned=%d"),int32(Owned));
    }
    DirectKeyActive=DirectKeyWitness=false;
    if(Active&&IsInGameThread())
    {
        const bool Owned=ReferenceStillOwned(B);auto* Sun=SunOwner.Get();auto* Sky=SkyOwner.Get();
        // Do not overwrite any unrelated owner replacing the base. Normal
        // climate interpolation changes live components, not these base refs.
        if(Owned)
        {
            B.Angle=OriginalAngle;B.Kelvin=OriginalKelvin;B.UsesTemperature=OriginalUsesTemperature;
            B.Intensity=OriginalIntensity;B.SkyIntensity=OriginalSky;
            if(Sun&&Sun->GetWorld()==WorldOwner.Get())
            {Sun->SetWorldRotation(OriginalActualAngle);Sun->SetUseTemperature(OriginalActualUsesTemperature);Sun->SetTemperature(OriginalActualKelvin);Sun->SetIntensity(OriginalActualIntensity);}
            if(Sky&&Sky->GetWorld()==WorldOwner.Get())
            {Sky->SetIntensity(OriginalActualSky);if(Sky->bRealTimeCapture&&!OriginalRealtime)Sky->SetRealTimeCaptureEnabled(false);}
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_REFERENCE_KEY released owned=%d key=%.6f sky=%.6f"),int32(Owned),Sun?Sun->Intensity:-1.f,Sky?Sky->Intensity:-1.f);
    }
    if(VolumeActive&&IsInGameThread())
    {
        auto* Fog=FogOwner.Get();
        if(Fog&&Fog->GetWorld()==WorldOwner.Get()&&Fog->bEnableVolumetricFog)Fog->SetVolumetricFog(false);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_REFERENCE_VOLUME released=%d"),int32(Fog&&!Fog->bEnableVolumetricFog));
    }
    VolumeActive=false;
    Active=Diagnostic=LocalPlayable=false;WorldOwner.Reset();SunOwner.Reset();SkyOwner.Reset();FogOwner.Reset();
}
}
