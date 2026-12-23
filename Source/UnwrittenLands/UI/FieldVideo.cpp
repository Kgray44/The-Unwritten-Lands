#include "FieldVideo.h"
#include "../Radiance/TracingPolicy.h"
#include "HighwoodSky.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Containers/Ticker.h"
#include "RenderUtils.h"
#include "Misc/CoreDelegates.h"
#include "HDRHelper.h"
#include "RHI.h"

namespace FieldVideo
{
namespace
{
constexpr auto Section=TEXT("Radiance.Graphics");
FQuality Live;
FOutput Active;
FString DisplayKey;
bool InPreview=false;
const FName Tag(TEXT("FieldVideo"));
IConsoleVariable* Var(const TCHAR* Key) { return IConsoleManager::Get().FindConsoleVariable(Key); }
int32 Value(const TCHAR* Key) { auto* V=Var(Key); return V ? V->GetInt() : -1; }

void Override(const TCHAR* Key,bool Custom,float Setting)
{
    auto* V=Var(Key);
    if (!V || V->TestFlags(ECVF_ReadOnly)) return;
    if (Custom)
    {
        const auto Priority=V->GetFlags()&ECVF_SetByMask;
        if (Priority<=ECVF_SetByProjectSetting || Priority==ECVF_SetByGameOverride)
            V->Set(Setting,ECVF_SetByGameOverride,Tag);
    }
    else V->Unset(ECVF_SetByGameOverride,Tag);
}

void Store(FQuality& Q,bool Write)
{
    auto Property=[Write](const TCHAR* Name,auto& Field,int Limit)
    {
        int32 N=int32(Field);
        if (Write) GConfig->SetInt(Section,Name,N,GGameUserSettingsIni);
        else if (GConfig->GetInt(Section,Name,N,GGameUserSettingsIni) && N>=0 && N<=Limit)
            Field=static_cast<std::remove_reference_t<decltype(Field)>>(N);
    };
#define UL_OPTION(Name,Count) Property(TEXT(#Name),Q.Name,Count)
    UL_OPTION(Hardware,1); UL_OPTION(Sun,1); UL_OPTION(Lumen,1); UL_OPTION(Fog,1);
    UL_OPTION(Reflections,1); UL_OPTION(Samples,2); UL_OPTION(Shelter,ForestAuto);
    UL_OPTION(Grid,3); UL_OPTION(Clouds,3); UL_OPTION(Contact,2); UL_OPTION(Distance,3);
    UL_OPTION(AO,2); UL_OPTION(Indirect,3); UL_OPTION(AA,4); UL_OPTION(Sharp,4);
    UL_OPTION(Dynamic,2); UL_OPTION(Focus,2); UL_OPTION(Bloom,2);
    UL_OPTION(Flare,2); UL_OPTION(Grain,2); UL_OPTION(Fringe,2);
#undef UL_OPTION
    if (Q.Samples!=2) Q.Samples=1;
}

void Apply(const FQuality& Q)
{
    const bool Hardware=Q.Hardware && Running();
    Override(TEXT("r.Lumen.HardwareRayTracing"),true,Hardware && Q.Lumen);
    Override(TEXT("r.Lumen.HardwareRayTracing.LightingMode"),Hardware && Q.Lumen,Q.Reflections==1 ? 2 : 0);
    Override(TEXT("r.VolumetricFog.InjectRaytracedLights"),Hardware && Q.Sun,Q.Fog);
    Override(TEXT("r.RayTracing.Shadows.SamplesPerPixel"),Hardware && Q.Sun,float(Q.Samples));
    Override(TEXT("r.VolumetricFog.GridPixelSize"),Q.Grid!=0,Q.Grid==1 ? 16.f : Q.Grid==2 ? 8.f : 4.f);
    Override(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),Q.Clouds!=0,Q.Clouds==1 ? 64.f : Q.Clouds==2 ? 128.f : 256.f);
    Override(TEXT("r.ContactShadows"),Q.Contact!=0,Q.Contact==2);
    Override(TEXT("r.Shadow.DistanceScale"),Q.Distance!=0,Q.Distance==1 ? .65f : Q.Distance==2 ? 1.f : 1.4f);
    Override(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO"),Q.AO!=0,Q.AO==2);
    Override(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),Q.Indirect!=0,Q.Indirect==1 ? 32.f : Q.Indirect==2 ? 16.f : 8.f);
    Override(TEXT("r.AntiAliasingMethod"),Q.AA!=0,Q.AA==4 ? 0.f : Q.AA==3 ? 4.f : float(Q.AA));
    Override(TEXT("r.Tonemapper.Sharpen"),Q.Sharp!=0,.25f*float(Q.Sharp-1));
    Override(TEXT("r.DynamicRes.OperationMode"),Q.Dynamic!=0,Q.Dynamic==2 ? 2.f : 0.f);
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetWorld())
        for (TActorIterator<ADirectionalLight> It(GEngine->GameViewport->GetWorld());It;++It)
            KeyLight(It->FindComponentByClass<UDirectionalLightComponent>());
}

FString OutputSection(const FString& Key) { return TEXT("Radiance.Output.")+Key; }
void Recovery(bool Pending)
{
    GConfig->SetBool(Section,TEXT("Starting"),Pending,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
}

bool Previewing() { return InPreview; }
void Preview(bool ActiveNow) { InPreview=ActiveNow; }
bool Capable()
{
    return IsRayTracingAllowed() && GRHISupportsRayTracing && GRHISupportsRayTracingShaders &&
        Value(TEXT("r.RayTracing"))==1 && Value(TEXT("r.SkinCache.CompileShaders"))>0;
}
bool Running() { return Capable() && IsRayTracingEnabled(); }
const FQuality& Quality() { return Live; }
FOutput Output() { return Active; }
FTracingState TracingState()
{
    FTracingState S;
    S.Capable=Capable();
    S.Master=Running();
    S.MasterCVar=Value(TEXT("r.RayTracing.Enable"));
    S.LumenCVar=Value(TEXT("r.Lumen.HardwareRayTracing"));
    S.GIQuality=Value(TEXT("sg.GlobalIlluminationQuality"));
    S.ReflectionQuality=Value(TEXT("sg.ReflectionQuality"));
    S.GI=Radiance::Tracing::EffectiveLumen(S.Master,S.LumenCVar,S.GIQuality,
        Value(TEXT("r.DynamicGlobalIlluminationMethod")),Value(TEXT("r.Lumen.DiffuseIndirect.Allow")));
    S.Reflections=Radiance::Tracing::EffectiveLumen(S.Master,S.LumenCVar,S.ReflectionQuality,
        Value(TEXT("r.ReflectionMethod")),Value(TEXT("r.Lumen.Reflections.Allow")));
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetWorld())
        for (TActorIterator<ADirectionalLight> It(GEngine->GameViewport->GetWorld());It;++It)
            if (auto* Light=It->FindComponentByClass<UDirectionalLightComponent>(); Light &&
                Light->IsUsedAsAtmosphereSunLight() && Light->Mobility==EComponentMobility::Movable &&
                Light->CastShadows && Light->CastDynamicShadows)
            {
                ++S.SunLights;
                S.Sun |= S.Master && Light->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled;
            }
    S.Mist=S.Sun && Value(TEXT("r.VolumetricFog.InjectRaytracedLights"))==1 &&
        Value(TEXT("r.VolumetricFog"))==1;
    return S;
}
static void TraceState(const TCHAR* Phase)
{
    const auto S=TracingState();
    UE_LOG(LogTemp,Display,TEXT("RADIANCE_STATE phase=%s capable=%d saved_hw=%d active_hw=%d master_cvar=%d saved_lumen=%d lumen_cvar=%d gi=%d reflections=%d gi_quality=%d reflection_quality=%d saved_sun=%d sun=%d sun_lights=%d saved_mist=%d mist=%d restart=%d"),
        Phase,int(S.Capable),int(Live.Hardware),int(S.Master),S.MasterCVar,int(Live.Lumen),S.LumenCVar,
        int(S.GI),int(S.Reflections),S.GIQuality,S.ReflectionQuality,int(Live.Sun),int(S.Sun),S.SunLights,
        int(Live.Fog),int(S.Mist),int(S.Capable && Live.Hardware!=S.Master));
}
FString SavedStatus()
{
    const auto S=TracingState();
    using namespace Radiance::Tracing;
    switch (Radiance::Tracing::Status(S.Capable,Live.Hardware,S.Master,Live.Lumen,S.GI,S.Reflections))
    {
    case EStatus::Unavailable: return TEXT("Hardware rays unavailable on this device");
    case EStatus::PendingOn: return TEXT("Saved ON / active OFF - fully restart game");
    case EStatus::PendingOff: return TEXT("Saved OFF / active ON - fully restart game");
    case EStatus::Off: return TEXT("Hardware rays off");
    case EStatus::Both: return TEXT("Hardware GI and reflections active");
    case EStatus::GIOnly: return TEXT("Hardware GI active / HW reflections inactive");
    case EStatus::ReflectionsOnly: return TEXT("HW reflections active / hardware GI inactive");
    case EStatus::LumenInactive: return TEXT("Hardware Lumen saved but inactive - check High GI and reflections");
    default: return TEXT("Hardware rays active / Hardware GI off");
    }
}
void Save(const FQuality& Q)
{
    Live=Q;
    Apply(Live);
    Store(Live,true);
    GConfig->Flush(false,GGameUserSettingsIni);
    TraceState(TEXT("apply"));
}
void KeyLight(UDirectionalLightComponent* Light)
{
    if (!Light || !Light->IsUsedAsAtmosphereSunLight() || Light->Mobility!=EComponentMobility::Movable ||
        !Light->CastShadows || !Light->CastDynamicShadows) return;
    const bool Enabled=Live.Sun && Live.Hardware && Running();
    Light->SetCastRaytracedShadows(Enabled ? ECastRayTracedShadow::Enabled : ECastRayTracedShadow::UseProjectSetting);
    UE_LOG(LogTemp,Display,TEXT("RADIANCE_SUN requested=%d actual=%d samples=%d fog=%d"),
        int(Enabled),int(Light->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled),
        Value(TEXT("r.RayTracing.Shadows.SamplesPerPixel")),Value(TEXT("r.VolumetricFog.InjectRaytracedLights")));
}

void Camera(FPostProcessSettings& P,bool HDR)
{
    if (Live.Focus)
    {
        P.bOverride_DepthOfFieldScale=true;
        P.DepthOfFieldScale=Live.Focus==1 ? 0.f : 1.f;
        P.bOverride_DepthOfFieldFocalDistance=true;
        P.DepthOfFieldFocalDistance=Live.Focus==1 ? 0.f : 800.f;
    }
    if (Live.Bloom) { P.bOverride_BloomIntensity=true; P.BloomIntensity=Live.Bloom==1 ? 0.f : .25f; }
    if (Live.Flare) { P.bOverride_LensFlareIntensity=true; P.LensFlareIntensity=Live.Flare==1 ? 0.f : .35f; }
    if (Live.Grain) { P.bOverride_FilmGrainIntensity=true; P.FilmGrainIntensity=Live.Grain==1 ? 0.f : .15f; }
    if (Live.Fringe) { P.bOverride_SceneFringeIntensity=true; P.SceneFringeIntensity=Live.Fringe==1 ? 0.f : .4f; }
    if (!HDR && Active.SDR)
    {
        P.bOverride_ColorGamma=true;
        P.ColorGamma.W*=1.f+.02f*Active.SDR;
    }
    if (HDR && Active.HDR)
    {
        P.bOverride_AutoExposureBias=true;
        P.AutoExposureBias+=.1f*Active.EV;
        P.bOverride_ColorGammaShadows=true;
        P.ColorGammaShadows.W*=1.f+.025f*Active.Black;
    }
}

bool Good(const FPanel& P,const FOutput& V)
{
    return V.HDR ? P.Available && P.Active : !P.Active && !IsHDREnabled();
}

void Present(const FOutput& V)
{
    auto* User=GEngine->GetGameUserSettings();
    if (V.HDR) DisplayKey=Panel().Key;
    Active=V;
    User->SetHDRCalibrationUsed(V.HDR);
    User->SetMaximumHDRDisplayNits(V.Peak);
    User->SetHDRPaperWhiteNits(float(V.White));
    User->SetHDRUILuminanceSeparate(V.HDR);
    User->SetHDRUILuminanceNits(float(V.Ink));
    Override(TEXT("r.HDR.PaperWhite.Mode"),V.HDR,1.f);
    User->SetHDREnabled(V.HDR);
}

void Confirm(const FOutput& V,const FString& Key)
{
    const FString S=OutputSection(Key);
    DisplayKey=Key;
    GConfig->SetBool(*S,TEXT("HDR"),V.HDR,GGameUserSettingsIni);
    GConfig->SetInt(*S,TEXT("Peak"),V.Peak,GGameUserSettingsIni);
    GConfig->SetInt(*S,TEXT("White"),V.White,GGameUserSettingsIni);
    GConfig->SetInt(*S,TEXT("Ink"),V.Ink,GGameUserSettingsIni);
    GConfig->SetInt(*S,TEXT("Black"),V.Black,GGameUserSettingsIni);
    GConfig->SetInt(*S,TEXT("EV"),V.EV,GGameUserSettingsIni);
    GConfig->SetInt(*S,TEXT("SDR"),V.SDR,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void Start()
{
    static bool Started=false;
    if (Started || !GEngine || !GEngine->GetGameUserSettings() || !GConfig) return;
    Started=true;
    const auto* Cmd=FCommandLine::Get();
    bool Failed=false;
    GConfig->GetBool(Section,TEXT("Starting"),Failed,GGameUserSettingsIni);
    const bool Safe=Failed || FParse::Param(Cmd,TEXT("SafeLighting"));
    const FPanel P=Panel(true);
    DisplayKey=P.Key;
    Active.Peak=P.Suggested;
    if (!Safe)
    {
        // First launch of the owner's separate Highwood profile only.
        // Respect an explicit saved off choice, even on a replacement device.
        int32 StoredHardware=0;
        if (FParse::Param(Cmd,TEXT("HighwoodOne")) && Capable() &&
            GRHIAdapterName.Contains(TEXT("RTX 5070 Laptop")) &&
            !GConfig->GetInt(Section,TEXT("Hardware"),StoredHardware,GGameUserSettingsIni) &&
            Value(TEXT("sg.GlobalIlluminationQuality"))>=2 && Value(TEXT("sg.ReflectionQuality"))>=2)
        {
            // Original hardware GI keeps virtual sun shadows and no extra sky fill.
            Live.Hardware=Live.Lumen=true;
            Live.Sun=Live.Fog=false;
            Live.Shelter=0;
        }
        Store(Live,false);
        const FString S=OutputSection(DisplayKey);
        if (!DisplayKey.IsEmpty())
        {
            if (P.Available) GConfig->GetBool(*S,TEXT("HDR"),Active.HDR,GGameUserSettingsIni);
            auto Read=[&](const TCHAR* Name,int& V,int A,int B){
                int N=0;
                if (GConfig->GetInt(*S,Name,N,GGameUserSettingsIni)) V=FMath::Clamp(N,A,B);
            };
            Read(TEXT("Peak"),Active.Peak,300,2000);
            Read(TEXT("White"),Active.White,80,300);
            Read(TEXT("Ink"),Active.Ink,60,300);
            Read(TEXT("Black"),Active.Black,-4,4);
            Read(TEXT("EV"),Active.EV,-10,10);
            Read(TEXT("SDR"),Active.SDR,-10,10);
        }
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    int32 Study=0;
    if (!Safe && FApp::IsUnattended() && FParse::Param(Cmd,TEXT("HeightStudy")) &&
        FParse::Param(Cmd,TEXT("RenderOffscreen")) && FParse::Value(Cmd,TEXT("Rays="),Study) && Study>=1 && Study<=7 && Study!=6)
    {
        Live.Hardware=true;
        Live.Sun=Study==1 || Study==2 || Study==4 || Study==7;
        Live.Fog=Study==2 || Study==4;
        Live.Lumen=Study>=3;
        // Full diffuse hit lighting caused a D3D12 device hang in review.
        // Retain the independent reflections-only path and cached GI.
        Live.Reflections=Study==5 ? 1 : 0;
        int32 Bounce=0;
        if (FParse::Value(Cmd,TEXT("ShelterBounce="),Bounce)) Live.Shelter=FMath::Clamp(Bounce,0,ForestAuto);
        int32 Rays=1;
        if (FParse::Value(Cmd,TEXT("ShelterSamples="),Rays) && (Rays==1 || Rays==2))
            Live.Samples=Rays;
    }
#endif
    const bool Risk=Live.Hardware || Active.HDR;
    if (Risk) Recovery(true);
    if (auto* Master=Var(TEXT("r.RayTracing.Enable")); Master && Capable() &&
        (Master->GetFlags()&ECVF_SetByMask)<ECVF_SetByCommandline && (Master->GetInt()!=0)!=Live.Hardware)
        Master->Set(int32(Live.Hardware),ECVF_SetByCode);
    Apply(Live);
    if (Active.HDR || GEngine->GetGameUserSettings()->IsHDREnabled()) Present(Active);
    const double Deadline=FPlatformTime::Seconds()+5.;
    UE_LOG(LogTemp,Display,TEXT("RADIANCE_DEVICE allowed=%d requested=%d enabled=%d sun=%d lumen=%d lighting=%d fog=%d safe=%d"),
        int(Capable()),int(Live.Hardware),int(Running()),int(Live.Sun),Value(TEXT("r.Lumen.HardwareRayTracing")),
        Value(TEXT("r.Lumen.HardwareRayTracing.LightingMode")),Value(TEXT("r.VolumetricFog.InjectRaytracedLights")),int(Safe));
    TraceState(TEXT("startup"));
    if (Risk || Failed)
    {
        FCoreDelegates::OnPreExit.AddStatic(&Recovery,false);
        const double End=FPlatformTime::Seconds()+30.;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([End](float){
            if (FPlatformTime::Seconds()<End) return true;
            Recovery(false);
            return false;
        }),1.f);
    }
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Deadline](float){
        if (!GEngine || IsEngineExitRequested()) return false;
        if (Active.HDR)
        {
            const auto Now=Panel();
            if (Now.Key!=DisplayKey || !Now.Available || (!Now.Active && FPlatformTime::Seconds()>Deadline && !Previewing()))
            {
                FOutput SDR=Active;
                SDR.HDR=false;
                Present(SDR);
            }
        }
        return true;
    }),.5f);
}

FQuality Preset(int32 I,Scalability::FQualityLevels& L)
{
    const int32 Level=I==0 ? 1 : I==1 || I==4 ? 2 : I==6 ? 4 : 3;
    L.ViewDistanceQuality=L.AntiAliasingQuality=L.ShadowQuality=L.GlobalIlluminationQuality=
        L.ReflectionQuality=L.PostProcessQuality=L.EffectsQuality=L.FoliageQuality=L.ShadingQuality=L.LandscapeQuality=Level;
    FQuality Q;
    // Hardware GI and directional shadows share one acceleration structure.
    Q.Hardware=Q.Lumen=Q.Sun=Q.Fog=I==4 || I==5 || I==8;
    if (I==7) Q.Hardware=Q.Lumen=true;
    Q.Reflections=I==5 ? 1 : 0;
    Q.Samples=I==5 ? 2 : 1;
    if (I==3) { Q.Grid=3; Q.Indirect=3; }
    return Q;
}
int32 PresetIndex(const FQuality& Q,const Scalability::FQualityLevels& L)
{
    for (int32 I=0;I<9;++I)
    {
        auto Check=L;
        if (Preset(I,Check)==Q && Check==L) return I;
    }
    return 9;
}
FString Status()
{
    return FString::Printf(TEXT("Tracing %s   /   Lumen HW %d   /   shadow samples %d   /   fog injection %d"),
        Running() ? TEXT("enabled") : Capable() ? TEXT("off") : TEXT("unavailable"),
        Running() ? Value(TEXT("r.Lumen.HardwareRayTracing")) : 0,Value(TEXT("r.RayTracing.Shadows.SamplesPerPixel")),
        Running() ? Value(TEXT("r.VolumetricFog.InjectRaytracedLights")) : 0)+TEXT("\n")+SavedStatus();
}
}
