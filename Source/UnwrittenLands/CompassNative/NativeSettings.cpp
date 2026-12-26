#include "NativeSettings.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "Misc/App.h"
#include "BindingPlan.h"
#include "../Horizon.h"
#include "../UI/WayfinderPreferences.h"
#include "../UI/FieldVideo.h"
#include "../UI/HighwoodSky.h"
#include "../UI/WayfinderII/RenderScale.h"
#include "../Radiance/Raster.h"
#include "../Radiance/TracingPolicy.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"

namespace CompassNative
{
using namespace Compass;
namespace
{
enum class Group { Profile, Measurement, Steering, Handling, Vario, VarioAudio, Diagnostic, Quality, Scalability, DisplaySafe, DisplayRisk, Input };
const char* Owner(Group G)
{
    switch(G){
    case Group::Profile:return "Wayfinder.Profile";
    case Group::Measurement:return "Wayfinder.Measurements";
    case Group::Steering:return "Kestrel.Steering";
    case Group::Handling:return "Kestrel.Handling";
    case Group::Vario:return "Kestrel.Variometer";
    case Group::VarioAudio:return "Kestrel.VariometerAudio";
    case Group::Diagnostic:return "Wayfinder.Diagnostics";
    case Group::Quality:return "Radiance.FieldVideo";
    case Group::Scalability:return "Engine.Scalability";
    case Group::DisplaySafe:return "Engine.Display";
    case Group::DisplayRisk:return "Radiance.DisplayConfirmation";
    case Group::Input:return "Horizon.Bindings";
    }
    return "";
}
const char* Capability(Group G)
{
    switch(G){
    case Group::Profile:return "wayfinder.profile";
    case Group::Measurement:return "wayfinder.measurements";
    case Group::Steering:return "kestrel.steering";
    case Group::Handling:return "kestrel.handling";
    case Group::Vario:return "kestrel.vario";
    case Group::VarioAudio:return "kestrel.vario-audio";
    case Group::Diagnostic:return "wayfinder.diagnostics";
    case Group::Quality:return "radiance.settings";
    case Group::Scalability:return "engine.scalability";
    case Group::DisplaySafe:return "engine.display";
    case Group::DisplayRisk:return "display.confirmed-owner-route";
    case Group::Input:return "horizon.keyboard-bindings";
    }
    return "";
}
std::string Narrow(const FString& V){return TCHAR_TO_UTF8(*V);}
FString Wide(const std::string& V){return UTF8_TO_TCHAR(V.c_str());}
Value Int(int32 V){return std::int64_t(V);}
IConsoleVariable* Var(const TCHAR* Name){return IConsoleManager::Get().FindConsoleVariable(Name);}
int32 NativeInt(const TCHAR* Name){auto* V=Var(Name);return V ? V->GetInt() : -1;}
UGameUserSettings* UserSettings(){return GEngine ? GEngine->GetGameUserSettings() : nullptr;}
struct FScaleDriver
{
    IConsoleVariable* Screen=Var(TEXT("r.ScreenPercentage"));
    static bool Allowed(IConsoleVariable* V){return V&&!V->TestFlags(ECVF_ReadOnly)&&(V->GetFlags()&ECVF_SetByMask)<=ECVF_SetByScalability;}
    bool CanSaveGroups() const{return Allowed(Var(TEXT("sg.ResolutionQuality")))&&!Scalability::IsTemporaryQualityLevelActive();}
    bool Writable() const
    {
        if(!GEngine||!CanSaveGroups()||!Allowed(Screen))return false;
        FDynamicResolutionStateInfos Info{}; GEngine->GetDynamicResolutionCurrentStateInfos(Info);
        return Info.Status==EDynamicResolutionStatus::Disabled||Info.Status==EDynamicResolutionStatus::Unsupported;
    }
    float Percentage() const{return Screen->GetFloat();}
    void SetPercentage(float V) const{Screen->Set(V,ECVF_SetByScalability);}
    Scalability::FQualityLevels Read() const{return Scalability::GetQualityLevels();}
    void Write(const Scalability::FQualityLevels& V) const{Scalability::SetQualityLevels(V);}
};
struct FStage
{
    FWayfinderOptions Profile;
    Measurement::Profile Measurements;
    FieldVideo::FQuality Quality;
    FieldVideo::FOutput Output;
    std::optional<Scalability::FQualityLevels> Levels;
    FIntPoint Resolution{};
    EWindowMode::Type Mode=EWindowMode::Windowed;
    bool MouseSteering=false,Center=false,FPS=false,Sync=false;
    int32 Smoothing=65,VarioAudio=0;
    bool Vario=false;
    double FrameCap=0.;
};
struct FEntry
{
    Definition D;
    Group G=Group::Profile;
    std::function<Value(const FStage&)> Read;
    std::function<void(FStage&,const Value&)> Set;
    // Optional native console override to validate before writing.
    const TCHAR* Console=nullptr;
    FKey LogicalKey;
};
Definition Def(const char* Id,Group G,const char* Category,const char* Section,const char* Label,const char* Description,
               const char* Increase,const char* Decrease,const char* Recommendation,const char* Cost,Depth View=Depth::Advanced)
{
    Definition D;
    D.Id=Id; D.Owner=Owner(G);D.Category=Category;D.Subcategory=Section;D.Label=Label;D.Description=Description;
    D.Increase=Increase;D.Decrease=Decrease;D.Recommendation=Recommendation;D.Cost=Cost;
    D.Example=Description;D.Failure="The owner did not accept or confirm the change. The previous selection is retained.";
    D.LocalizationKey=std::string("Compass.")+Id;D.RequiredCapability=Capability(G);D.Visibility=View;
    D.Storage=(G==Group::Quality||G==Group::Scalability||G==Group::DisplaySafe)?Scope::Device:
        G==Group::DisplayRisk?Scope::Display:G==Group::Input?Scope::InputDevice:Scope::LocalPlayer;
    D.Portable=G==Group::Profile||G==Group::Measurement||G==Group::Steering||G==Group::Handling||G==Group::Vario||G==Group::VarioAudio;
    D.Classification=D.Portable?Privacy::Ordinary:Privacy::LocalOnly;
    D.ApplyEffect="Applied through "+D.Owner+"; no independent Compass copy of this value.";
    if(G==Group::DisplayRisk){D.Activation=Timing::ConfirmedPreview;D.Previewable=false;D.PresetEligible=false;D.LockEligible=false;
        D.Failure="Use the real Display/HDR owner page: confirm within 15 seconds; focus loss, device change or timeout restores the previous output.";}
    if(G==Group::Diagnostic){D.Storage=Scope::Developer;D.Permission=Authority::Developer;D.PresetEligible=false;D.LockEligible=false;D.QuickAccess=false;}
    return D;
}
// Typed field functions avoid stringly typed mutation of native owners.
FEntry Bool(Definition D,Group G,std::function<bool(const FStage&)> R,std::function<void(FStage&,bool)> W,bool Default)
{
    D.Type=Kind::Boolean;D.Default=Default;D.Recommended=Default;
    return {std::move(D),G,[R](const FStage& S){return Value(R(S));},[W](FStage& S,const Value& V){W(S,std::get<bool>(V));}};
}
FEntry Integer(Definition D,Group G,std::function<int32(const FStage&)> R,std::function<void(FStage&,int32)> W,
               int32 Default,int32 Min,int32 Max,int32 Step=1,const char* Unit="")
{
    D.Type=Kind::Integer;D.Default=Int(Default);D.Recommended=Int(Default);D.Limits=Range{double(Min),double(Max),double(Step),0};
    D.Unit=D.StorageUnit=Unit;
    return {std::move(D),G,[R](const FStage& S){return Int(R(S));},[W](FStage& S,const Value& V){W(S,int32(std::get<std::int64_t>(V)));}};
}
FEntry Choice(Definition D,Group G,std::function<int32(const FStage&)> R,std::function<void(FStage&,int32)> W,
              int32 Default,std::vector<std::string> Choices,std::vector<int32> Values={})
{
    if(Values.empty())for(int32 I=0;I<int32(Choices.size());++I)Values.push_back(I);
    const auto At=std::find(Values.begin(),Values.end(),Default);
    check(At!=Values.end()&&Values.size()==Choices.size());
    D.Type=Kind::Enumeration;D.Choices=Choices;D.Default=Choices[std::size_t(At-Values.begin())];D.Recommended=D.Default;
    return {std::move(D),G,[R,Choices,Values](const FStage& S)->Value{
        auto I=std::find(Values.begin(),Values.end(),R(S));return I==Values.end()?Value(std::string()):Value(Choices[std::size_t(I-Values.begin())]);
    },[W,Choices,Values](FStage& S,const Value& V){
        auto I=std::find(Choices.begin(),Choices.end(),std::get<std::string>(V));check(I!=Choices.end());W(S,Values[std::size_t(I-Choices.begin())]);
    }};
}
FEntry Number(Definition D,Group G,std::function<double(const FStage&)> R,std::function<void(FStage&,double)> W,
              double Default,double Min,double Max,double Step,unsigned Precision,const char* Units)
{
    D.Type=Kind::Number;D.Default=Default;D.Recommended=Default;D.Limits=Range{Min,Max,Step,Precision};D.Unit=D.StorageUnit=Units;
    return {std::move(D),G,[R](const FStage& S){return Value(R(S));},[W](FStage& S,const Value& V){W(S,std::get<double>(V));}};
}

std::vector<FEntry> Entries()
{
    std::vector<FEntry> E;
    const FWayfinderOptions P{};
    const Measurement::Profile M{};
    const FieldVideo::FQuality Q{};
    const FieldVideo::FOutput O{};
    const Scalability::FQualityLevels DefaultLevels;
    const auto profileBool=[&](Definition D,bool FWayfinderOptions::*M){E.push_back(Bool(std::move(D),Group::Profile,[M](const FStage& S){return S.Profile.*M;},[M](FStage& S,bool V){S.Profile.*M=V;},P.*M));};
    const auto profileInt=[&](Definition D,int32 FWayfinderOptions::*M,int32 A,int32 B,int32 Step,const char* Unit){E.push_back(Integer(std::move(D),Group::Profile,[M](const FStage& S){return S.Profile.*M;},[M](FStage& S,int32 V){S.Profile.*M=V;},P.*M,A,B,Step,Unit));};
    const auto unitChoice=[&]<typename Field>(Definition D,Field Measurement::Profile::*Member,std::vector<std::string> Names){
        E.push_back(Choice(std::move(D),Group::Measurement,[Member](const FStage& S){return int32(S.Measurements.*Member);},
            [Member](FStage& S,int32 V){S.Measurements.*Member=Field(V);},int32(M.*Member),std::move(Names)));};
    unitChoice(Def("Units.Altitude",Group::Measurement,"Units","Field instruments","Altitude display","Changes the standing and flying altitude label without moving the sea level datum, walker or camera.","Choose metres and feet together, metric, or feet for aviation.","Choose a single unit for less text.","Dual: retains the original metres and feet altitude display.","Presentation only; no physics or simulation change.",Depth::Simple),&Measurement::Profile::Alt,{"Dual (m + ft)","Metres (m)","Feet (ft)"});
    unitChoice(Def("Units.FieldDistance",Group::Measurement,"Units","Field instruments","Survey distance and depth","Changes field ground altitude, water level/depth and gust station distances.","Imperial uses feet and inches; US and UK length units match here.","Metric retains metres and centimetres.","Metric: original field survey labels.","Presentation only.",Depth::Simple),&Measurement::Profile::FieldLength,{"Metric (m / cm)","Imperial (ft / in)"});
    unitChoice(Def("Units.FieldSpeed",Group::Measurement,"Units","Field instruments","Wind and stream speed","Controls mean wind and creek particle speed labels in the field instruments.","Select kilometres per hour, miles per hour or maritime knots.","Select metres per second for SI.","Metres per second is the original field survey choice.","Presentation only; weather and water retain canonical SI.",Depth::Simple),&Measurement::Profile::FieldSpeed,{"m/s","km/h","mph","knots (kn)"});
    unitChoice(Def("Units.FlightSpeed",Group::Measurement,"Units","Flight instruments","Glider airspeed","Changes the real glider airspeed readout unit, not the stall speed or flight law.","Choose knots for aviation, or km/h / mph.","Choose the original metres per second.","For aviation choose knots, altitude in feet and vertical speed in feet per minute.","Presentation only; canonical flight data is unchanged.",Depth::Simple),&Measurement::Profile::FlightSpeed,{"m/s","km/h","mph","knots (kn)"});
    unitChoice(Def("Units.VerticalSpeed",Group::Measurement,"Units","Flight instruments","Glider vertical speed","Changes the signed real glider climb and sink readout.","Feet per minute is conventional aviation presentation.","Metres per second is SI.","Use a consistent climb and sink convention.","Presentation only.",Depth::Advanced),&Measurement::Profile::FlightVertical,{"m/s","ft/min"});
    unitChoice(Def("Units.LiftForce",Group::Measurement,"Units","Flight instruments","Glider lift force","Changes the glider measured lift display between newtons and pounds-force, never mass.","Pounds-force is the imperial force quantity, not pounds of mass.","Newtons retain SI.","Newtons by default.","Presentation only; no change to aerodynamic loads.",Depth::Advanced),&Measurement::Profile::FlightForce,{"Newtons (N)","Pounds-force (lbf)"});
    const auto gazeInt=[&](Definition D,int FreeGaze::FCameraOptions::*M,int A,int B,int Step,const char* Unit){
        D.RequiredCapability="camera.free-gaze";E.push_back(Integer(std::move(D),Group::Profile,[M](const FStage& S){return S.Profile.Gaze.*M;},[M](FStage& S,int32 V){S.Profile.Gaze.*M=V;},P.Gaze.*M,A,B,Step,Unit));};
    const auto gazeChoice=[&](Definition D,int FreeGaze::FCameraOptions::*M,std::vector<std::string> Names){
        D.RequiredCapability="camera.free-gaze";E.push_back(Choice(std::move(D),Group::Profile,[M](const FStage& S){return S.Profile.Gaze.*M;},[M](FStage& S,int32 V){S.Profile.Gaze.*M=V;},P.Gaze.*M,std::move(Names)));};
    const auto qualityBool=[&](Definition D,bool FieldVideo::FQuality::*M,const TCHAR* CVar=nullptr){
        E.push_back(Bool(std::move(D),Group::Quality,[M](const FStage& S){return S.Quality.*M;},[M](FStage& S,bool V){S.Quality.*M=V;},Q.*M)); E.back().Console=CVar;};
    const auto qualityChoice=[&](Definition D,int32 FieldVideo::FQuality::*M,std::vector<std::string> Names,const TCHAR* CVar=nullptr,std::vector<int32> Values={}){
        E.push_back(Choice(std::move(D),Group::Quality,[M](const FStage& S){return S.Quality.*M;},[M](FStage& S,int32 V){S.Quality.*M=V;},Q.*M,std::move(Names),std::move(Values)));E.back().Console=CVar;};
    const auto displayChoice=[&](Definition D,int32 FieldVideo::FOutput::*M,int32 Min,int32 Max,int32 Step,const char* Unit){
        E.push_back(Integer(std::move(D),Group::DisplayRisk,[M](const FStage& S){return S.Output.*M;},[M](FStage& S,int32 V){S.Output.*M=V;},O.*M,Min,Max,Step,Unit));};
    const auto scaleChoice=[&](Definition D,int32 Scalability::FQualityLevels::*M,const TCHAR* CVar){
        const std::vector<std::string> Names={"low","medium","high","epic","cinematic"};
        E.push_back(Choice(std::move(D),Group::Scalability,[M](const FStage& S){return (*S.Levels).*M;},[M](FStage& S,int32 V){(*S.Levels).*M=V;},FMath::Clamp(DefaultLevels.*M,0,4),Names));E.back().Console=CVar;};
    profileBool(Def("Accessibility.HighContrast",Group::Profile,"Accessibility","Field Manual","High contrast","Selects Wayfinder high-contrast presentation for readable ink and text.","On applies the accessible presentation.","Off restores ordinary presentation.","Enable when comfort or readability improves.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::HighContrast);
    profileBool(Def("Accessibility.ReducedMotion",Group::Profile,"Accessibility","Field Manual","Reduced motion","Skips menu fades and, with Free Gaze, steadies head motion and sprint effects.","On applies the accessible presentation.","Off restores ordinary presentation.","Enable when comfort or readability improves.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::ReducedMotion);
    profileBool(Def("Interface.Grid",Group::Profile,"Interface","Field equipment","Composition grid","Displays the field camera composition guide.","On shows the guide.","Off removes it.","Off for uncluttered view.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::Grid);
    E.push_back(Choice(Def("Accessibility.InterfaceScale",Group::Profile,"Accessibility","Field Manual","Interface size","Scales the menu and its text using the existing Wayfinder sizes.","Larger parchment controls and text.","More content per page.","100%; use 115% or 130% for comfortable reading.","May require more scrolling, negligible rendering cost.",Depth::Simple),Group::Profile,[](const FStage& S){return S.Profile.Scale;},[](FStage& S,int32 V){S.Profile.Scale=V;},100,{"100%","115%","130%"},{100,115,130}));
    E.push_back(Choice(Def("Interface.Presentation",Group::Profile,"Interface","Field Manual","Guide mode","Existing Wayfinder exploration interface mode. Does not alter shared world rules.","Expedition shows more guidance.","Immersive reduces on-screen guidance.","Immersive for undistracted exploration.","Local UI only.",Depth::Simple),Group::Profile,[](const FStage& S){return int32(S.Profile.Mode);},[](FStage& S,int32 V){S.Profile.Mode=EWayfinderMode(V);},int32(P.Mode),{"immersive","explorer","expedition"}));
    profileInt(Def("Audio.Master",Group::Profile,"Audio","Mix","Master volume","Sets the entire device mix. -1 preserves the game default (no explicit override).","Increase the existing sound channel volume.","Reduce channel volume, 0 mutes.","100% is the untrimmed mix.","Existing native audio-device mix; not networked.",Depth::Simple),&FWayfinderOptions::Master,-1,100,1,"%");
    E.back().D.RequiredCapability="audio.local-device"; E.back().D.Portable=false; E.back().D.Classification=Privacy::LocalOnly; E.back().D.Storage=Scope::Device;
    profileInt(Def("Audio.Wind",Group::Profile,"Audio","Mix","Wind and trees","Changes bough/wind sound wave trims, not the actual wind field.","Increase the existing sound channel volume.","Reduce channel volume, 0 mutes.","100% is the untrimmed mix.","Existing native audio-device mix; not networked.",Depth::Simple),&FWayfinderOptions::Wind,0,100,1,"%");
    E.back().D.RequiredCapability="audio.local-device"; E.back().D.Portable=false; E.back().D.Classification=Privacy::LocalOnly; E.back().D.Storage=Scope::Device;
    profileInt(Def("Audio.Water",Group::Profile,"Audio","Mix","Water and surf","Balances swash, streams and riffles; does not change water physics.","Increase the existing sound channel volume.","Reduce channel volume, 0 mutes.","100% is the untrimmed mix.","Existing native audio-device mix; not networked.",Depth::Simple),&FWayfinderOptions::Surf,0,100,1,"%");
    E.back().D.RequiredCapability="audio.local-device"; E.back().D.Portable=false; E.back().D.Classification=Privacy::LocalOnly; E.back().D.Storage=Scope::Device;
    profileInt(Def("Audio.Rain",Group::Profile,"Audio","Mix","Rain","Controls rainfall sound trim without changing weather.","Increase the existing sound channel volume.","Reduce channel volume, 0 mutes.","100% is the untrimmed mix.","Existing native audio-device mix; not networked.",Depth::Simple),&FWayfinderOptions::Rain,0,100,1,"%");
    E.back().D.RequiredCapability="audio.local-device"; E.back().D.Portable=false; E.back().D.Classification=Privacy::LocalOnly; E.back().D.Storage=Scope::Device;
    profileInt(Def("Audio.Footsteps",Group::Profile,"Audio","Mix","Footsteps and splashes","Controls treads, splash and woodland-step wave trims.","Increase the existing sound channel volume.","Reduce channel volume, 0 mutes.","100% is the untrimmed mix.","Existing native audio-device mix; not networked.",Depth::Simple),&FWayfinderOptions::Steps,0,100,1,"%");
    E.back().D.RequiredCapability="audio.local-device"; E.back().D.Portable=false; E.back().D.Classification=Privacy::LocalOnly; E.back().D.Storage=Scope::Device;
    profileInt(Def("Controls.Look.Mouse",Group::Profile,"Controls","Look","Mouse sensitivity","Changes the walking camera look rate, not mouse cursor speed.","Faster turn for the same mouse movement.","Slower precise aim.","100% default.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::Mouse,25,200,5,"%");
    profileInt(Def("Controls.Look.Stick",Group::Profile,"Controls","Look","Right stick sensitivity","Changes the existing walking camera right-stick look rate.","Faster controller turns.","Finer adjustments.","100% default.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::Stick,25,200,5,"%");
    profileInt(Def("Controls.Look.DeadZone",Group::Profile,"Controls","Look","Extra right-stick dead zone","Filters small right-stick motion after engine input mapping.","More stick travel before camera response.","More immediate response; may reveal drift.","0% unless the controller drifts.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::DeadZone,0,40,5,"%");
    profileBool(Def("Controls.Look.InvertMouse",Group::Profile,"Controls","Look","Invert mouse Y","Inverts vertical mouse look.","Pull down to look up.","Standard mouse direction.","Choose by preference.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::InvertMouse);
    profileBool(Def("Controls.Look.InvertStick",Group::Profile,"Controls","Look","Invert right stick Y","Inverts vertical controller look.","Pull down to look up.","Standard stick direction.","Choose by preference.","Negligible CPU/GPU cost.",Depth::Simple),&FWayfinderOptions::InvertStick);
    E.push_back(Choice(Def("Camera.FieldOfView",Group::Profile,"Camera","View","Field of view","Controls walking field of view; game default is separate from explicit degrees.","Wider peripheral view.","Narrower, more focused view.","Game default (90 degrees); lower if wide view is uncomfortable.","Wider view can expose more visible objects.",Depth::Simple),Group::Profile,[](const FStage& S){return S.Profile.FieldOfView;},[](FStage& S,int32 V){S.Profile.FieldOfView=V;},0,{"game-default","65 deg","66 deg","67 deg","68 deg","69 deg","70 deg","71 deg","72 deg","73 deg","74 deg","75 deg","76 deg","77 deg","78 deg","79 deg","80 deg","81 deg","82 deg","83 deg","84 deg","85 deg","86 deg","87 deg","88 deg","89 deg","90 deg","91 deg","92 deg","93 deg","94 deg","95 deg","96 deg","97 deg","98 deg","99 deg","100 deg","101 deg","102 deg","103 deg","104 deg","105 deg","106 deg","107 deg","108 deg","109 deg","110 deg"},{0,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110}));
    profileInt(Def("Camera.FollowDistance",Group::Profile,"Camera","View","Follow distance","Changes third-person camera follow distance relative to the existing rig.","Camera follows farther from the traveller.","Camera stays closer.","100%; shorten for cramped paths.","Negligible CPU/GPU cost.",Depth::Advanced),&FWayfinderOptions::Distance,65,100,5,"%");
    profileInt(Def("Camera.MotionBlur",Group::Profile,"Camera","Comfort","Walking motion blur","Camera post process amount; -1 keeps the game default.","More visible motion blur.","Crisper moving tree branches and camera motion.","Use 0% for crisp motion, or game default as preferred.","Can add post-process GPU work.",Depth::Advanced),&FWayfinderOptions::Blur,-1,100,5,"%");
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","motion blur","crisp motion"};
    E.push_back(Number(Def("Camera.DaylightExposure",Group::Profile,"Camera","Light","Daylight exposure","Adjusts ordinary walking exposure bias, without modifying sun or physical light.","Brightens the walking camera.","Darkens the walking camera.","Game default -0.5 EV; compare shade and sun before changing.","Local post process; no world change.",Depth::Advanced),Group::Profile,[](const FStage& S){return double(S.Profile.DaylightTenths)*.1;},[](FStage& S,double V){S.Profile.DaylightTenths=FMath::RoundToInt(V*10.);},double(P.DaylightTenths)*.1,-1.2,.4,.1,1,"")); E.back().D.Aliases={"forest too dark","sky too bright","exposure"};
    gazeInt(Def("Camera.FreeGaze.Shoulder",Group::Profile,"Camera","Movement","Shoulder offset","Moves the third-person camera to the chosen shoulder.","Shift toward right shoulder.","Shift toward left shoulder.","22 cm default; zero centers.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::Shoulder,-55,55,1,"cm");
    gazeInt(Def("Camera.FreeGaze.Blend",Group::Profile,"Camera","Movement","View transition","Duration of first/third-person camera transition.","Slower transition.","Faster transition; 0 is instant.","400 ms default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::BlendMs,0,1000,50,"ms");
    gazeInt(Def("Camera.FreeGaze.WalkBob",Group::Profile,"Camera","Movement","Walking head motion","Strength of existing first-person walking bob.","More visible walking motion.","Steadier head; 0 disables this response.","75%; use lower for comfort.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::BobPercent,0,100,5,"%");
    gazeInt(Def("Camera.FreeGaze.RunBob",Group::Profile,"Camera","Movement","Running head motion","Independent running and sprint positional response.","More visible running motion.","Steadier running.","75%; reduced motion overrides.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::RunPercent,0,100,5,"%");
    gazeInt(Def("Camera.FreeGaze.Sway",Group::Profile,"Camera","Movement","Camera sway","Strength of first-person sway.","More lateral motion.","Less lateral motion.","75% default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::SwayPercent,0,100,5,"%");
    gazeInt(Def("Camera.FreeGaze.Acceleration",Group::Profile,"Camera","Movement","Acceleration response","Strength of first-person acceleration response.","More response to velocity changes.","Steadier response.","75% default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::AccelPercent,0,100,5,"%");
    gazeInt(Def("Camera.FreeGaze.Rotation",Group::Profile,"Camera","Movement","Head rotation","Strength of first-person rotational movement.","More rotational movement.","Steadier rotational view.","100% default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::RotationPercent,0,100,5,"%");
    gazeInt(Def("Camera.FreeGaze.SprintFov",Group::Profile,"Camera","Movement","Sprint field of view","Extra viewing angle during sprint, not character speed.","Wider sprint view.","Less zoom effect.","0 degrees default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::SprintFov,0,4,1,"deg");
    gazeInt(Def("Camera.FreeGaze.LookAhead",Group::Profile,"Camera","Movement","Look ahead","Offsets view in direction of anticipated movement.","More anticipation before moving.","Stay closer to current position.","0 cm default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::AnticipationCm,0,60,5,"cm");
    gazeInt(Def("Camera.FreeGaze.Breath",Group::Profile,"Camera","Movement","Breathing motion","Strength of existing idle breathing motion.","More subtle periodic movement.","Steadier idle view.","50% default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::BreathPercent,0,100,5,"%");
    gazeInt(Def("Camera.FreeGaze.Landing",Group::Profile,"Camera","Movement","Landing response","Strength of first-person landing response.","More landing movement.","Steadier touchdown view.","75% default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::LandingPercent,0,100,5,"%");
    gazeInt(Def("Camera.FreeGaze.Pivot",Group::Profile,"Camera","Movement","Pivot height","Existing camera rig pivot offset.","Higher camera pivot.","Lower camera pivot.","38 cm default.","Small camera update; not a simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::PivotCm,0,65,1,"cm");
    gazeChoice(Def("Camera.FreeGaze.Horizontal",Group::Profile,"Camera","Response","Horizontal follow","Controls third-person horizontal response; collision remains immediate.","Soft: slower response, less abrupt motion.","Immediate: remove the selected response delay.","Natural; reduced motion takes precedence.","Small camera update, no physical simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::Response,{"immediate","natural","soft"});
    gazeChoice(Def("Camera.FreeGaze.Vertical",Group::Profile,"Camera","Response","Vertical follow","Controls vertical camera smoothing.","Soft: slower response, less abrupt motion.","Immediate: remove the selected response delay.","Natural; reduced motion takes precedence.","Small camera update, no physical simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::Vertical,{"immediate","natural","soft"});
    gazeChoice(Def("Camera.FreeGaze.Recovery",Group::Profile,"Camera","Response","Collision recovery","Controls recovery toward open space after camera collision.","Soft: slower response, less abrupt motion.","Immediate: remove the selected response delay.","Natural; reduced motion takes precedence.","Small camera update, no physical simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::Recovery,{"immediate","natural","soft"});
    gazeChoice(Def("Camera.FreeGaze.Recenter",Group::Profile,"Camera","Response","Free look return","Controls return from orbit/free look to walking heading.","Soft: slower response, less abrupt motion.","Immediate: remove the selected response delay.","Natural; reduced motion takes precedence.","Small camera update, no physical simulation change.",Depth::Expert),&FreeGaze::FCameraOptions::Recenter,{"immediate","natural","soft"});
    { auto D=Def("Camera.FreeGaze.EyeFov",Group::Profile,"Camera","First person","First-person field of view","Field of view for first-person camera; game-default follows the existing owner.","Wider first-person view.","Narrower first-person view.","Game default; choose comfortable FOV.","Wider view can draw more scene objects.",Depth::Expert); D.RequiredCapability="camera.free-gaze"; E.push_back(Choice(std::move(D),Group::Profile,[](const FStage& S){return S.Profile.Gaze.EyeDegrees;},[](FStage& S,int32 V){S.Profile.Gaze.EyeDegrees=V;},0,{"game-default","65 deg","66 deg","67 deg","68 deg","69 deg","70 deg","71 deg","72 deg","73 deg","74 deg","75 deg","76 deg","77 deg","78 deg","79 deg","80 deg","81 deg","82 deg","83 deg","84 deg","85 deg","86 deg","87 deg","88 deg","89 deg","90 deg","91 deg","92 deg","93 deg","94 deg","95 deg","96 deg","97 deg","98 deg","99 deg","100 deg","101 deg","102 deg","103 deg","104 deg","105 deg","106 deg","107 deg","108 deg","109 deg","110 deg"},{0,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110})); }
    E.push_back(Bool(Def("Flight.Steering.Mouse",Group::Steering,"Flight","Steering","Mouse steering","Choose exclusive mouse pitch/roll steering during flight; keyboard steering is the alternative.","Mouse controls wing rather than WASD.","Use keyboard steering.","Off by default; choose your preferred control.","No change to wing or air physics.",Depth::Simple),Group::Steering,[](const FStage& S){return S.MouseSteering;},[](FStage& S,bool V){S.MouseSteering=V;},false)); E.back().D.Aliases={"mouse glider","flight steering","keyboard steering"};
    E.push_back(Bool(Def("Flight.Steering.AutoCenter",Group::Handling,"Flight","Handling","Auto-center controls","When enabled, released steering returns toward center; off retains the released attitude.","Release returns to center.","Release holds the chosen angle.","Off: direct player control.","No automatic stall recovery changes.",Depth::Simple),Group::Handling,[](const FStage& S){return S.Center;},[](FStage& S,bool V){S.Center=V;},false));
    E.push_back(Integer(Def("Flight.Steering.Smoothing",Group::Handling,"Flight","Handling","Glider smoothing","Controls existing glider command filter strength.","More gradual response, smoother adjustments.","Faster, more immediate steering.","65% default.","Local control response, not changed aerodynamic laws.",Depth::Simple),Group::Handling,[](const FStage& S){return S.Smoothing;},[](FStage& S,int32 V){S.Smoothing=V;},65,0,100,1,"%")); E.back().D.Aliases={"turning feels slow","mouse glider","jitter","flight smoothing"};
    E.push_back(Bool(Def("Flight.Instruments.Variometer",Group::Vario,"Flight","Instruments","Variometer","Shows existing climb, energy and model-air readouts while flying.","On displays the variometer.","Off leaves the flight HUD uncluttered.","Off by default; enable for climb awareness.","Presentation only; no aerodynamic effect.",Depth::Simple),Group::Vario,[](const FStage& S){return S.Vario;},[](FStage& S,bool V){S.Vario=V;},false));
    E.push_back(Integer(Def("Flight.Instruments.VariometerAudio",Group::VarioAudio,"Flight","Instruments","Variometer audio","Controls the existing flight variometer tone volume.","Higher values make the tone more audible.","Lower values are quieter; zero silences the tone.","Off by default; adjust for comfort.","Audio presentation only; no aerodynamic effect.",Depth::Simple),Group::VarioAudio,[](const FStage& S){return S.VarioAudio;},[](FStage& S,int32 V){S.VarioAudio=V;},0,0,100,1,"%"));
    E.push_back(Bool(Def("Developer.Performance.FPS",Group::Diagnostic,"Developer","Performance","Engine FPS counter","Shows the existing live engine frame-rate counter.","On displays the counter.","Off keeps the view clean.","Off for ordinary play.","Small HUD cost; no benchmark.",Depth::Expert),Group::Diagnostic,[](const FStage& S){return S.FPS;},[](FStage& S,bool V){S.FPS=V;},false));
    qualityBool(Def("Graphics.Hardware.RayTracing",Group::Quality,"Graphics","Hardware lighting","Hardware rays","Selects the saved hardware ray-tracing master preference. Actual active engine tracing is read separately.","On requests hardware ray tracing after full restart.","Off requests conventional tracing after restart.","Off unless hardware tracing is desired.","Extra acceleration structures and GPU memory.",Depth::Simple),&FieldVideo::FQuality::Hardware); E.back().D.Activation=Timing::Restart; E.back().D.RequiredCapability="radiance.hardware-rays";
    qualityBool(Def("Graphics.Hardware.Lumen",Group::Quality,"Graphics","Hardware lighting","Hardware Lumen","Selects shared hardware Lumen acceleration. Both groups need High or better for combined coverage, but actual GI and reflections are independently active.","Hardware world lighting and reflections when supported.","Software Lumen or existing renderer path.","Use Hardware GI only when actual renderer supports it.","Can increase GPU and VRAM cost.",Depth::Advanced),&FieldVideo::FQuality::Lumen,TEXT("r.Lumen.HardwareRayTracing")); E.back().D.Activation=Timing::Restart; E.back().D.RequiredCapability="radiance.hardware-rays";
    E.back().D.Dependencies.push_back({"Graphics.Hardware.RayTracing",Value(true)});
    qualityBool(Def("Graphics.Hardware.Sun",Group::Quality,"Graphics","Hardware lighting","Ray-traced sunlight","Requests ray-traced directional shadows for the actual atmospheric movable sun.","Ray traced sun shadows when master active.","Virtual shadow maps or project shadow path.","Off retains conventional shadows; independent from hardware GI.","Extra GPU shadow cost.",Depth::Advanced),&FieldVideo::FQuality::Sun); E.back().D.Activation=Timing::Restart; E.back().D.RequiredCapability="radiance.hardware-rays";
    E.back().D.Dependencies.push_back({"Graphics.Hardware.RayTracing",Value(true)});
    qualityBool(Def("Graphics.Hardware.Mist",Group::Quality,"Graphics","Hardware lighting","Ray-traced mist shadows","Requests ray-traced sunlight injection into volumetric fog.","Fog receives the traced sun shadows.","Conventional fog lighting.","On when traced sun is used and bright fog leaks into shade.","Extra volumetric shadow GPU work.",Depth::Advanced),&FieldVideo::FQuality::Fog,TEXT("r.VolumetricFog.InjectRaytracedLights")); E.back().D.Activation=Timing::Restart; E.back().D.RequiredCapability="radiance.hardware-rays";
    E.back().D.Dependencies.push_back({"Graphics.Hardware.RayTracing",Value(true)});
    E.back().D.Dependencies.push_back({"Graphics.Hardware.Sun",Value(true)});
    qualityChoice(Def("Graphics.Hardware.ReflectionHitLighting",Group::Quality,"Graphics","Hardware lighting","Reflection hit lighting","Changes actual Lumen reflection lighting mode between surface cache and individual reflection hits.","Individual hit lighting gives more precise reflection shading.","Surface cache minimizes ray cost.","Surface cache by default; leave GI cached.","Extra reflection GPU work.",Depth::Expert),&FieldVideo::FQuality::Reflections,{"surface-cache","reflection-hits"},TEXT("r.Lumen.HardwareRayTracing.LightingMode")); E.back().D.RequiredCapability="radiance.hardware-rays"; E.back().D.Activation=Timing::Restart; E.back().D.Dependencies={{"Graphics.Hardware.RayTracing",Value(true)},{"Graphics.Hardware.Lumen",Value(true)}};
    qualityChoice(Def("Graphics.Hardware.SunSamples",Group::Quality,"Graphics","Hardware lighting","Sun shadow samples","Requested native ray-traced shadow samples per pixel.","Two samples reduce noise.","One sample uses fewer rays.","One ray by default.","Two rays cost additional GPU time.",Depth::Expert),&FieldVideo::FQuality::Samples,{"one","two"},TEXT("r.RayTracing.Shadows.SamplesPerPixel"),{1,2}); E.back().D.RequiredCapability="radiance.hardware-rays"; E.back().D.Activation=Timing::Restart; E.back().D.Dependencies={{"Graphics.Hardware.RayTracing",Value(true)},{"Graphics.Hardware.Sun",Value(true)}};
    { std::vector<std::string> Shade; for(int32 I=0;I<=FieldVideo::ForestAuto;++I){if(I==FieldVideo::ForestAuto)Shade.push_back("forest-eye-auto");else if(I>=FieldVideo::FirstEye)Shade.push_back("eye-plus-"+std::to_string(I-FieldVideo::FirstEye+1));else if(I>=FieldVideo::AdaptiveSky)Shade.push_back("adaptive-fill-"+std::to_string(FieldVideo::LastAdaptive-I+1));else Shade.push_back(I==0?"original":"sky-fill-"+std::to_string(I));} qualityChoice(Def("Graphics.Hardware.ForestShade",Group::Quality,"Graphics","Hardware lighting","Forest exposure response","Chooses original lighting, supported study skylight fill, fixed eye response, or forest-eye auto. Eye exposure does not add light.","Higher exposure/fill can reveal shadow detail; mode meanings are distinct.","Original retains unmodified light and contrast.","Forest eye auto for exposure-only adaptation; preserve the original sun edges.","Auto exposure is a local presentation response; field verification required.",Depth::Expert),&FieldVideo::FQuality::Shelter,std::move(Shade)); E.back().D.RequiredCapability="radiance.hardware-rays"; E.back().D.Activation=Timing::Restart; E.back().D.Dependencies={{"Graphics.Hardware.RayTracing",Value(true)},{"Graphics.Hardware.Lumen",Value(true)}}; E.back().D.Aliases={"forest too dark","sky too bright","forest eye","hardware GI"}; }
    qualityChoice(Def("Graphics.Image.FogDetail",Group::Quality,"Graphics","Atmosphere","Fog detail","Controls native volumetric fog grid pixel size: 16, 8 or 4.","Smaller cells resolve shafts more finely.","Larger cells reduce detail.","Auto follows quality group.","Finer fog cells can be costly.",Depth::Expert),&FieldVideo::FQuality::Grid,{"auto","low","high","very-high"},TEXT("r.VolumetricFog.GridPixelSize"));
    qualityChoice(Def("Graphics.Image.CloudRays",Group::Quality,"Graphics","Atmosphere","Cloud ray budget","Caps volumetric cloud ray samples; the material may use fewer.","More cloud ray samples.","Fewer samples for performance.","Auto follows quality group.","Additional cloud sampling cost.",Depth::Expert),&FieldVideo::FQuality::Clouds,{"auto","64","128","256"},TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"));
    qualityChoice(Def("Graphics.Image.ContactShadows",Group::Quality,"Graphics","Atmosphere","Contact shadows","Controls native contact shadow path for authored light contact lengths.","On uses contact shadows where authored.","Off removes the additional contact pass.","Default follows renderer quality.","Additional GPU cost.",Depth::Expert),&FieldVideo::FQuality::Contact,{"default","off","on"},TEXT("r.ContactShadows"));
    qualityChoice(Def("Graphics.Image.ShadowDistance",Group::Quality,"Graphics","Atmosphere","Shadow distance","Controls native distance-scaled shadow paths; virtual clipmaps have independent reach.","Extend applicable shadow distance.","Reduce applicable shadow reach.","Auto follows quality group.","Longer range may cost draw and GPU work.",Depth::Expert),&FieldVideo::FQuality::Distance,{"auto","65%","100%","140%"},TEXT("r.Shadow.DistanceScale"));
    qualityChoice(Def("Graphics.Image.IndirectAO",Group::Quality,"Graphics","Atmosphere","Lumen contact AO","Short-range Lumen ambient occlusion.","Increase contact grounding where supported.","Remove this optional contact pass.","Default follows renderer quality.","Additional screen-probe work.",Depth::Expert),&FieldVideo::FQuality::AO,{"default","off","on"},TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO"));
    qualityChoice(Def("Graphics.Image.IndirectDetail",Group::Quality,"Graphics","Atmosphere","Indirect light detail","Changes native screen probe spacing: 32, 16 or 8 pixels.","Tighter spacing resolves finer indirect detail.","Coarser spacing reduces GPU work.","Auto follows renderer quality.","Tighter spacing can be expensive.",Depth::Expert),&FieldVideo::FQuality::Indirect,{"auto","low","high","very-high"},TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"));
    qualityChoice(Def("Graphics.Image.AA",Group::Quality,"Graphics","Image","Anti-aliasing method","Selects the actual engine anti-aliasing method independently of its quality group.","Temporal methods reconstruct detail over frames; choose based on motion.","Off removes edge smoothing.","TSR or default; compare moving foliage.","Temporal reconstruction costs vary by method.",Depth::Advanced),&FieldVideo::FQuality::AA,{"default","FXAA","TAA","TSR","off"},TEXT("r.AntiAliasingMethod"));
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","crisp motion","image quality"};
    qualityChoice(Def("Graphics.Image.Sharpen",Group::Quality,"Graphics","Image","Sharpening","Native tonemapper sharpening override.","More perceived fine edges; may halo grass.","Softer edges.","Default or low; compare canopy motion.","Small GPU post-process work.",Depth::Advanced),&FieldVideo::FQuality::Sharp,{"default","0","0.25","0.50","0.75"},TEXT("r.Tonemapper.Sharpen"));
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","crisp motion","image quality"};
    qualityChoice(Def("Graphics.Image.DynamicResolution",Group::Quality,"Graphics","Image","Dynamic resolution","Chooses engine dynamic-resolution operation on supported devices.","On lets engine frame budget set internal scale.","Off permits fixed internal resolution.","Off for reproducible fixed scale.","Can trade image detail for GPU frame time.",Depth::Advanced),&FieldVideo::FQuality::Dynamic,{"default","off","on"},TEXT("r.DynamicRes.OperationMode"));
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","crisp motion","image quality"}; E.back().D.RequiredCapability="radiance.dynamic-resolution";
    qualityChoice(Def("Graphics.Image.DepthOfField",Group::Quality,"Graphics","Image","Walking depth of field","Controls walking camera depth-of-field override, not photography focus.","On allows blur around focus distance.","Off avoids depth blur.","Default or off for sharper scene motion.","Additional post-process cost.",Depth::Advanced),&FieldVideo::FQuality::Focus,{"default","off","on"});
    E.back().D.Previewable=true;
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","crisp motion","image quality"};
    qualityChoice(Def("Graphics.Image.Bloom",Group::Quality,"Graphics","Image","Bloom","Controls existing subtle walking-lens bloom.","On adds a small glow around bright light.","Off removes the override bloom effect.","Default follows daylight.","Small post-process work.",Depth::Advanced),&FieldVideo::FQuality::Bloom,{"default","off","on"});
    E.back().D.Previewable=true;
    qualityChoice(Def("Graphics.Image.LensFlare",Group::Quality,"Graphics","Image","Lens flare","Controls existing walking-lens flare override.","On allows flare dependent on view.","Off removes flare.","Default; off for clarity.","Post-process cost varies.",Depth::Advanced),&FieldVideo::FQuality::Flare,{"default","off","on"});
    E.back().D.Previewable=true;
    qualityChoice(Def("Graphics.Image.FilmGrain",Group::Quality,"Graphics","Image","Film grain","Controls walking-lens film grain override.","On adds subtle grain.","Off removes grain.","Off for sharp clean views.","Small post-process work.",Depth::Advanced),&FieldVideo::FQuality::Grain,{"default","off","on"});
    E.back().D.Previewable=true;
    qualityChoice(Def("Graphics.Image.ColorFringe",Group::Quality,"Graphics","Image","Chromatic fringe","Controls existing lens chromatic fringe override.","On adds edge color separation.","Off maintains clean edges.","Default or off for clarity.","Small post-process work.",Depth::Advanced),&FieldVideo::FQuality::Fringe,{"default","off","on"});
    E.back().D.Previewable=true;
    scaleChoice(Def("Graphics.Detail.ViewDistance",Group::Scalability,"Graphics","Scene detail","View distance","Controls view-distance scalability, not shared obstacle existence.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Advanced),&Scalability::FQualityLevels::ViewDistanceQuality,TEXT("sg.ViewDistanceQuality"));
    scaleChoice(Def("Graphics.Detail.AntiAliasing",Group::Scalability,"Graphics","Scene detail","Anti-aliasing quality","Controls anti-aliasing quality for the selected method.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Advanced),&Scalability::FQualityLevels::AntiAliasingQuality,TEXT("sg.AntiAliasingQuality"));
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","performance"};
    scaleChoice(Def("Graphics.Detail.Shadows",Group::Scalability,"Graphics","Scene detail","Shadow quality","Controls native shadow scalability, not independent ray master selection.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Simple),&Scalability::FQualityLevels::ShadowQuality,TEXT("sg.ShadowQuality"));
    scaleChoice(Def("Graphics.Detail.GI",Group::Scalability,"Graphics","Scene detail","Global illumination quality","Controls native GI quality. Hardware Lumen needs High or better.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Simple),&Scalability::FQualityLevels::GlobalIlluminationQuality,TEXT("sg.GlobalIlluminationQuality"));
    scaleChoice(Def("Graphics.Detail.Reflections",Group::Scalability,"Graphics","Scene detail","Reflection quality","Controls native reflection quality. Hardware Lumen needs High or better.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Advanced),&Scalability::FQualityLevels::ReflectionQuality,TEXT("sg.ReflectionQuality"));
    scaleChoice(Def("Graphics.Detail.PostProcessing",Group::Scalability,"Graphics","Scene detail","Post processing","Controls post process group quality.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Advanced),&Scalability::FQualityLevels::PostProcessQuality,TEXT("sg.PostProcessQuality"));
    scaleChoice(Def("Graphics.Detail.Textures",Group::Scalability,"Graphics","Scene detail","Texture quality","Controls engine texture streaming and texture quality group.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Simple),&Scalability::FQualityLevels::TextureQuality,TEXT("sg.TextureQuality"));
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","performance"};
    scaleChoice(Def("Graphics.Detail.Effects",Group::Scalability,"Graphics","Scene detail","Effects","Controls engine effects scalability.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Advanced),&Scalability::FQualityLevels::EffectsQuality,TEXT("sg.EffectsQuality"));
    scaleChoice(Def("Graphics.Detail.Foliage",Group::Scalability,"Graphics","Scene detail","Foliage detail","Controls native foliage scalability, not world obstacle or ecology logic.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Simple),&Scalability::FQualityLevels::FoliageQuality,TEXT("sg.FoliageQuality"));
    E.back().D.Aliases={"grass looks blurry","trees smear when moving","performance"};
    scaleChoice(Def("Graphics.Detail.Shading",Group::Scalability,"Graphics","Scene detail","Material shading","Controls material shading scalability.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Advanced),&Scalability::FQualityLevels::ShadingQuality,TEXT("sg.ShadingQuality"));
    scaleChoice(Def("Graphics.Detail.Landscape",Group::Scalability,"Graphics","Scene detail","Landscape","Controls landscape presentation scalability.","Higher native group quality.","Lower native group quality.","Engine default; choose High or Epic as supported.","Potential CPU/GPU/VRAM tradeoff; measure on a repeatable route.",Depth::Advanced),&Scalability::FQualityLevels::LandscapeQuality,TEXT("sg.LandscapeQuality"));
    E.push_back(Number(Def("Graphics.Detail.RenderScale",Group::Scalability,"Graphics","Scene detail","Internal resolution","Native engine resolution quality. 0 is Auto; fixed requests use an independently writable screen percentage.","Higher render resolution produces finer detail.","Lower resolution trades detail for frame time.","100% for native detail; 75/85% as supported.","One of the largest GPU tradeoffs; actual render dimensions must be read back.",Depth::Simple),Group::Scalability,[](const FStage& S){return double(S.Levels->ResolutionQuality);},[](FStage& S,double V){S.Levels->ResolutionQuality=float(V);},double(FMath::Clamp(DefaultLevels.ResolutionQuality,0.f,100.f)),0.,100.,1.,0,"%")); E.back().D.Aliases={"grass looks blurry","trees smear when moving","performance","upscaling"};
    E.push_back(Bool(Def("Display.VSync",Group::DisplaySafe,"Display","Timing","Vertical sync","Existing engine VSync preference for frame presentation.","Synchronize frame presentation to the display.","Disable VSync; can reduce sync latency, may tear.","Off unless tearing bothers you.","Can affect frame pacing and latency.",Depth::Simple),Group::DisplaySafe,[](const FStage& S){return S.Sync;},[](FStage& S,bool V){S.Sync=V;},false));
    E.push_back(Number(Def("Display.FrameLimit",Group::DisplaySafe,"Display","Timing","Frame-rate limit","Existing engine maximum frame-rate preference; 0 is uncapped.","Allow a higher target frame rate.","Limit frame rate to reduce load and steady presentation.","Match your stable target; 0 uncapped.","Can reduce GPU power and load, not a measured guarantee.",Depth::Simple),Group::DisplaySafe,[](const FStage& S){return S.FrameCap;},[](FStage& S,double V){S.FrameCap=V;},0.,0.,1000.,1.,0,"fps"));
    E.push_back(Choice(Def("Display.Mode",Group::DisplayRisk,"Display","Monitor","Window mode","Native window mode. Risky changes must enter the real owner preview/confirmation page.","Fullscreen mode changes presentation behavior.","Windowed/borderless use desktop composition.","Use the preferred supported mode.","May affect presentation, latency and display compatibility.",Depth::Simple),Group::DisplayRisk,[](const FStage& S){return int32(S.Mode);},[](FStage& S,int32 V){S.Mode=EWindowMode::Type(V);},int32(EWindowMode::Windowed),{"windowed","borderless","fullscreen"},{int32(EWindowMode::Windowed),int32(EWindowMode::WindowedFullscreen),int32(EWindowMode::Fullscreen)}));
    E.push_back(Integer(Def("Display.Resolution.Width",Group::DisplayRisk,"Display","Monitor","Resolution width","Actual viewport dimension; supported paired resolution choices are owned by the timed display preview.","Higher physical output resolution.","Lower output resolution.","Use your supported native display size.","Higher output resolution may increase GPU cost.",Depth::Advanced),Group::DisplayRisk,[](const FStage& S){return S.Resolution.X;},[](FStage& S,int32 V){S.Resolution.X=V;},1600,1,16384,1,"px"));
    E.push_back(Integer(Def("Display.Resolution.Height",Group::DisplayRisk,"Display","Monitor","Resolution height","Actual viewport dimension; supported paired resolution choices are owned by the timed display preview.","Higher physical output resolution.","Lower output resolution.","Use your supported native display size.","Higher output resolution may increase GPU cost.",Depth::Advanced),Group::DisplayRisk,[](const FStage& S){return S.Resolution.Y;},[](FStage& S,int32 V){S.Resolution.Y=V;},900,1,16384,1,"px"));
    E.push_back(Bool(Def("Display.HDR.Enabled",Group::DisplayRisk,"Display","Calibration","Native HDR","Native HDR output negotiated by actual display and engine. Existing per-display timed preview owns changes.","On requests HDR output where supported.","Off selects SDR.","Use HDR for a capable calibrated display.","Changes display signal and color transfer; verify physical display.",Depth::Simple),Group::DisplayRisk,[](const FStage& S){return S.Output.HDR;},[](FStage& S,bool V){S.Output.HDR=V;},false));
    displayChoice(Def("Display.HDR.Peak",Group::DisplayRisk,"Display","Calibration","Peak highlight nits","Existing per-display HDR peak luminance in nits.","Larger highlight headroom.","Lower peak target.","Use actual display suggested/measurement.","Display calibration, no world lighting change.",Depth::Advanced),&FieldVideo::FOutput::Peak,300,2000,50,"");
    displayChoice(Def("Display.HDR.White",Group::DisplayRisk,"Display","Calibration","Paper white nits","Existing HDR diffuse paper-white luminance in nits.","Brighter ordinary surfaces.","Dimmer diffuse surfaces.","Comfortable diffuse white under room lighting.","Display calibration, no world lighting change.",Depth::Advanced),&FieldVideo::FOutput::White,80,300,10,"");
    displayChoice(Def("Display.HDR.Ink",Group::DisplayRisk,"Display","Calibration","Interface white nits","Existing per-display separate HDR UI luminance in nits.","Brighter text and parchment.","Dimmer UI.","Choose comfortable readable UI level.","Display calibration, no world lighting change.",Depth::Advanced),&FieldVideo::FOutput::Ink,60,300,10,"");
    displayChoice(Def("Display.HDR.Black",Group::DisplayRisk,"Display","Calibration","Near black","Existing HDR walking shadow gamma adjustment.","Lift near-black detail.","Deepen blacks.","Zero reference; compare bark and true black.","Display calibration, no world lighting change.",Depth::Advanced),&FieldVideo::FOutput::Black,-4,4,1,"");
    displayChoice(Def("Display.HDR.ExposureTenths",Group::DisplayRisk,"Display","Calibration","HDR exposure (tenths EV)","Existing walking HDR exposure adjustment in tenths of EV.","Brightens HDR walking scene.","Darkens HDR walking scene.","Zero reference; preserve bright details.","Display calibration, no world lighting change.",Depth::Advanced),&FieldVideo::FOutput::EV,-10,10,1,"");
    displayChoice(Def("Display.HDR.SDRBrightness",Group::DisplayRisk,"Display","Calibration","SDR brightness","Existing SDR walking midtone adjustment, independent of HDR.","Lifts SDR midtone response.","Darkens SDR midtones.","Zero reference.","Display calibration, no world lighting change.",Depth::Advanced),&FieldVideo::FOutput::SDR,-10,10,1,"");
    return E;
}

// FieldVideo is the owner of these mappings. The observed native cvar must
// agree with an explicitly requested override before calling it effective.
// Default inherits from scalability rather than prescribing a cvar number.
bool ExplicitQualityAgrees(const Id& Key,const FieldVideo::FQuality& Q)
{
    auto Same=[](const TCHAR* Name,double Value){auto* V=Var(Name);return V&&FMath::IsNearlyEqual(double(V->GetFloat()),Value,.001);};
    if(Key=="Graphics.Image.FogDetail")return !Q.Grid||Same(TEXT("r.VolumetricFog.GridPixelSize"),Q.Grid==1?16:Q.Grid==2?8:4);
    if(Key=="Graphics.Image.CloudRays")return !Q.Clouds||Same(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),Q.Clouds==1?64:Q.Clouds==2?128:256);
    if(Key=="Graphics.Image.ContactShadows")return !Q.Contact||Same(TEXT("r.ContactShadows"),Q.Contact==2);
    if(Key=="Graphics.Image.ShadowDistance")return !Q.Distance||Same(TEXT("r.Shadow.DistanceScale"),Q.Distance==1?.65:Q.Distance==2?1.:1.4);
    if(Key=="Graphics.Image.IndirectAO")return !Q.AO||Same(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO"),Q.AO==2);
    if(Key=="Graphics.Image.IndirectDetail")return !Q.Indirect||Same(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),Q.Indirect==1?32:Q.Indirect==2?16:8);
    if(Key=="Graphics.Image.AA")return !Q.AA||Same(TEXT("r.AntiAliasingMethod"),Q.AA==4?0:Q.AA==3?4:Q.AA);
    if(Key=="Graphics.Image.Sharpen")return !Q.Sharp||Same(TEXT("r.Tonemapper.Sharpen"),.25*(Q.Sharp-1));
    if(Key=="Graphics.Image.DynamicResolution")return !Q.Dynamic||Same(TEXT("r.DynamicRes.OperationMode"),Q.Dynamic==2?2:0);
    // The remaining lens selectors are consumed directly by FieldVideo::Camera
    // and are owner readbacks, not an image comparison measurement.
    return true;
}
bool AllowedRadianceOverride(const TCHAR* Name)
{
    auto* V=Var(Name);if(!V||V->TestFlags(ECVF_ReadOnly))return false;
    const auto Priority=V->GetFlags()&ECVF_SetByMask;
    return Priority<=ECVF_SetByProjectSetting||Priority==ECVF_SetByGameOverride;
}
}

struct FNativeSettings::FImpl
{
    TWeakObjectPtr<AHorizonController> PC;
    TWeakObjectPtr<UWayfinderPreferences> Pref;
    std::vector<FEntry> Fields;
    std::map<Id,std::size_t> Index;
    uint64 CompareToken=0;
    FImpl(AHorizonController* C,UWayfinderPreferences* P):PC(C),Pref(P),Fields(Entries())
    {
        // one ID per actual supported owner binding, not one per widget route.
        for(const auto& R:AHorizonController::Bindings())
        {
            auto D=Def((std::string("Input.Binding.")+Narrow(R.Original.ToString())).c_str(),Group::Input,"Controls","Keybindings",
                Narrow(R.Label).c_str(),"The existing local logical-action keyboard/mouse binding. Uses the native keymap, reserve and swap rules.",
                "Choose a supported unoccupied physical key, or explicitly confirm a swap in the owner keybinding route.",
                "Restore the original key; protected menu and recovery keys remain independent.","Use the original mapping or your preferred safe key.","No render or world-simulation effect.");
            D.Type=Kind::Binding; D.Subcategory=Narrow(R.Group); D.Default=Binding{"keyboard-mouse",Narrow(R.Group),Narrow(R.Original.ToString()),""};
            D.Recommended=D.Default;D.PresetEligible=false;
            D.Failure="Current owner supports a primary keyboard/mouse key only. Reserved bindings and implicit conflicts are rejected; use the native confirmed swap route.";
            FEntry E;E.D=std::move(D);E.G=Group::Input;E.LogicalKey=R.Original;Fields.push_back(std::move(E));
        }
        for(std::size_t I=0;I<Fields.size();++I){const auto Added=Index.emplace(Fields[I].D.Id,I);if(!Added.second)UE_LOG(LogTemp,Error,TEXT("Duplicate Compass native ID: %s"),*Wide(Fields[I].D.Id));}
    }
    const FEntry* Find(const Id& Key)const
    {
        const auto I=Index.find(Key);return I==Index.end()?nullptr:&Fields[I->second];
    }
    bool LocalOwner() const{return IsInGameThread()&&PC.IsValid()&&PC->IsLocalController()&&PC->GetLocalPlayer()!=nullptr;}
    bool PrimaryDeviceOwner() const{return LocalOwner()&&PC->GetLocalPlayer()->GetLocalPlayerIndex()==0;}
    bool RendererOwner()const{return PrimaryDeviceOwner()&&GEngine&&GEngine->GameViewport&&GEngine->GameViewport->GetWorld()==PC->GetWorld();}
    bool ProfileOwner()const{return LocalOwner()&&Pref.IsValid()&&Pref->GetLocalPlayer()==PC->GetLocalPlayer();}
    std::set<std::string> Capabilities()const
    {
        std::set<std::string> C;
        if(!LocalOwner())return C;
        C.insert("horizon.keyboard-bindings");
        if(ProfileOwner())
        {
            if(Pref->CanStoreMeasurements())C.insert("wayfinder.measurements");
            if(Pref->CanStoreGliderSteering())C.insert("kestrel.steering");
            if(Pref->CanStoreGliderHandling())C.insert("kestrel.handling");
            if(Pref->CanStoreGliderVario())C.insert("kestrel.vario");
            if(Pref->CanStoreGliderVarioAudio())C.insert("kestrel.vario-audio");
            if(Pref->CanWrite)
            {
                C.insert("wayfinder.profile");
                if(FWayfinderOptions::GazeTrial())C.insert("camera.free-gaze");
                if(PrimaryDeviceOwner()&&Pref->GetWorld()&&Pref->GetWorld()->WorldType==EWorldType::Game&&Pref->GetWorld()->GetAudioDevice())C.insert("audio.local-device");
            }
#if !UE_BUILD_SHIPPING
            if(Pref->CanStoreFPS())C.insert("wayfinder.diagnostics");
#endif
        }
        if(RendererOwner()&&UserSettings()&&GConfig&&!FieldVideo::Previewing())
        {
            C.insert("radiance.settings");C.insert("engine.display");
            if(FieldVideo::Capable())C.insert("radiance.hardware-rays");
            FDynamicResolutionStateInfos ResolutionInfo{};GEngine->GetDynamicResolutionCurrentStateInfos(ResolutionInfo);
            if(ResolutionInfo.Status!=EDynamicResolutionStatus::Unsupported)C.insert("radiance.dynamic-resolution");
            if(FScaleDriver{}.CanSaveGroups())C.insert("engine.scalability");
        }
        // Deliberately absent: display.confirmed-owner-route. Risky output
        // writes belong to the established 15-second native confirmation page.
        // Likewise no unsupported device, world physics or shared-law claims.
        return C;
    }
    bool Capture(Group G,FStage& S,bool Requested=true)const
    {
        if(!LocalOwner())return false;
        switch(G)
        {
        case Group::Profile:case Group::Steering:case Group::Handling:case Group::Vario:case Group::VarioAudio:case Group::Diagnostic:
            if(!ProfileOwner())return false;
            S.Profile=Pref->Options;S.MouseSteering=Pref->GliderMouseSteering;S.Center=Pref->GliderAutoCenter;
            S.Smoothing=Pref->GliderSmoothing;S.FPS=Pref->ShowFPS;
            S.Vario=Pref->ShowGliderVario;S.VarioAudio=Pref->GliderVarioAudio;return true;
        case Group::Measurement:
            if(!ProfileOwner())return false;S.Measurements=Pref->Measurements();return true;
        case Group::Quality:
            if(!UserSettings()||!GConfig)return false;S.Quality=FieldVideo::Quality();return true;
        case Group::Scalability:
            if(!UserSettings())return false;S.Levels=Scalability::GetQualityLevels();return true;
        case Group::DisplaySafe:case Group::DisplayRisk:
        {
            const auto* U=UserSettings();if(!U)return false;
            S.Mode=U->GetFullscreenMode();S.Resolution=U->GetScreenResolution();S.Sync=U->IsVSyncEnabled();S.FrameCap=U->GetFrameRateLimit();
            if(!Requested&&G==Group::DisplaySafe)
            {
                if(auto* V=Var(TEXT("r.VSync")))S.Sync=V->GetInt()!=0;
                if(auto* V=Var(TEXT("t.MaxFPS")))S.FrameCap=V->GetFloat();
            }
            if(G==Group::DisplayRisk)
            {
                S.Output=FieldVideo::Output();
                if(!Requested)
                {
                    if(auto* World=PC->GetWorld())if(auto* View=World->GetGameViewport();View&&View->Viewport)
                    {const auto Size=View->Viewport->GetSizeXY();if(Size.X>0&&Size.Y>0)S.Resolution=Size;S.Mode=View->Viewport->GetWindowMode();}
                }
            }
            return true;
        }
        case Group::Input:return true;
        }
        return false;
    }
    std::optional<Value> Read(const Id& Key,bool Requested)const
    {
        const auto* Entry=Find(Key);if(!Entry||!LocalOwner())return std::nullopt;
        if(Entry->G==Group::Input)
        {
            auto B=std::get<Binding>(Entry->D.Default); B.Primary=Narrow(PC->BoundKey(Entry->LogicalKey).ToString());return Value(std::move(B));
        }
        FStage S;if(!Capture(Entry->G,S,Requested)||!Entry->Read)return std::nullopt;
        if(!Requested&&Key=="Display.HDR.Enabled")S.Output.HDR=FieldVideo::Panel().Active;
        if(!Requested&&Entry->G==Group::Quality)
        {
            if(Key=="Graphics.Hardware.RayTracing"){if(!RendererOwner())return std::nullopt;return Value(FieldVideo::TracingState().Master); }
            if(Key=="Graphics.Hardware.Lumen"||Key=="Graphics.Hardware.Sun"||Key=="Graphics.Hardware.Mist"||Key=="Graphics.Hardware.ReflectionHitLighting"||Key=="Graphics.Hardware.SunSamples")
            {
                if(!RendererOwner())return std::nullopt;
                const auto Trace=FieldVideo::TracingState();
                // One requested Lumen switch covers two independent render paths.
                // Partial coverage is active, never falsely reported as all off.
                if(Key=="Graphics.Hardware.Lumen")return Value(Radiance::Tracing::AnyLumen(Trace.GI,Trace.Reflections));
                if(Key=="Graphics.Hardware.Sun")return Value(Trace.Sun);
                if(Key=="Graphics.Hardware.Mist")return Value(Trace.Mist);
                if(Key=="Graphics.Hardware.ReflectionHitLighting")
                { const auto V=NativeInt(TEXT("r.Lumen.HardwareRayTracing.LightingMode"));if(V<0)return std::nullopt;S.Quality.Reflections=(V==2); }
                if(Key=="Graphics.Hardware.SunSamples")
                { const auto V=NativeInt(TEXT("r.RayTracing.Shadows.SamplesPerPixel"));if(V!=1&&V!=2)return std::nullopt;S.Quality.Samples=V; }
            }
            if(!ExplicitQualityAgrees(Key,S.Quality))return std::nullopt;
        }
        auto V=Entry->Read(S);return CheckValue(Entry->D,V)?std::optional<Value>(std::move(V)):std::nullopt;
    }
    Result CheckContext(const FEntry& E)const
    {
        if(!Capabilities().count(E.D.RequiredCapability))return Result::Reject(E.D.Failure.empty()?"Owner unavailable":E.D.Failure);
        if(E.G==Group::Quality&&E.D.Activation==Timing::Immediate&&E.Console&&!AllowedRadianceOverride(E.Console))
            return Result::Reject("Graphics console variable is externally overridden or read-only; preserve the owner's setting.");
        if(E.G==Group::Scalability&&E.Console&&!FScaleDriver::Allowed(Var(E.Console)))
            return Result::Reject("Scalability group is externally overridden or read-only.");
        if(E.G==Group::DisplaySafe)
        {
            const TCHAR* Name=E.D.Id=="Display.VSync"?TEXT("r.VSync"):TEXT("t.MaxFPS");const auto* V=Var(Name);
            if(!V||V->TestFlags(ECVF_ReadOnly)||(V->GetFlags()&ECVF_SetByMask)>ECVF_SetByGameSetting)
                return Result::Reject("Engine frame presentation setting is externally overridden or read-only.");
        }
        return Result::Success();
    }
    // Existing input owner supports one primary key per logical action and
    // one atomic swap. Never accept an implicit change to an omitted action.
    // Several independent rebinds must be applied separately by the player.
    Result BindingPlan(const Values& Changes,const FEntry*& First,FKey& Target)const
    {
        First=nullptr;Target=FKey();
        if(!LocalOwner()||Changes.empty()||Changes.size()>2)return Result::Reject("Apply one binding or one explicit two-key swap at a time.");
        std::vector<PrimaryBinding::Mapping> Current,Desired;
        for(const auto& R:AHorizonController::Bindings())
            Current.push_back({Narrow(R.Original.ToString()),Narrow(PC->BoundKey(R.Original).ToString())});
        for(const auto& Pair:Changes)
        {
            const auto* E=Find(Pair.first);if(!E||E->G!=Group::Input||!CheckValue(E->D,Pair.second))return Result::Reject("Unknown binding action or value.");
            const auto B=std::get<Binding>(Pair.second),Default=std::get<Binding>(E->D.Default);
            if(B.Device!=Default.Device||B.Context!=Default.Context||B.Primary.empty()||!B.Secondary.empty())
                return Result::Reject("The native keymap supports only one primary keyboard/mouse key in this context.");
            const FKey K(FName(*Wide(B.Primary)));if(!K.IsValid()||K.IsGamepadKey())return Result::Reject("Unsupported physical key.");
            Desired.push_back({Narrow(E->LogicalKey.ToString()),Narrow(K.ToString())});
        }
        const auto Plan=PrimaryBinding::Make(Current,Desired);
        if(!Plan.Valid)return Result::Reject(Plan.Reason);
        if(!Plan.Write)return Result::Success();
        const auto I=std::find_if(Fields.begin(),Fields.end(),[&](const FEntry& E){return E.G==Group::Input&&Narrow(E.LogicalKey.ToString())==Plan.Write->Action;});
        if(I==Fields.end())return Result::Reject("Binding owner changed.");First=&*I;Target=FKey(FName(*Wide(Plan.Write->Physical)));return Result::Success();
    }
    Result Draft(Group G,const Values& Changes,FStage& Prior,FStage& Next,bool Rollback)const
    {
        if(!Capture(G,Prior))return Result::Reject("Native owner no longer available.");Next=Prior;
        if(G==Group::DisplayRisk)return Result::Reject("Use the existing timed display confirmation page. Direct mode / HDR transactions are intentionally unavailable.");
        for(const auto& Pair:Changes)
        {
            const auto* E=Find(Pair.first);if(!E||E->G!=G||!E->Set)return Result::Reject("Foreign settings owner.");
            if(auto Valid=CheckValue(E->D,Pair.second);!Valid)return Valid;
            if(!Rollback){if(auto Allowed=CheckContext(*E);!Allowed)return Allowed;}
            E->Set(Next,Pair.second);
        }
        if(G==Group::Profile)
        {
            FWayfinderOptions Checked;
            if(!Pref->CanWrite||!FWayfinderOptions::Decode(Next.Profile.Encode(),Checked)||Checked.Encode()!=Next.Profile.Encode())
                return Result::Reject("Invalid Wayfinder profile or protected existing configuration.");
        }
        if(G==Group::Measurement&&(!Pref->CanStoreMeasurements()||!Next.Measurements.Valid()))
            return Result::Reject("Measurements record is invalid or protected; original is retained.");
        if(G==Group::Vario&&!Pref->CanStoreGliderVario())
            return Result::Reject("Variometer record is protected; original retained.");
        if(G==Group::VarioAudio&&!Pref->CanStoreGliderVarioAudio())
            return Result::Reject("Variometer audio record is protected; original retained.");
        if(G==Group::Scalability)
        {
            FScaleDriver Driver;if(!Driver.CanSaveGroups())return Result::Reject("Scalability is temporarily overridden.");
            if(Prior.Levels->ResolutionQuality!=Next.Levels->ResolutionQuality&&!Driver.Writable())return Result::Reject("Internal resolution is controlled elsewhere; disable dynamic resolution first.");
            const float R=Next.Levels->ResolutionQuality;if(R!=0.f&&R<25.f)return Result::Reject("Use Auto or a practical fixed internal render scale (25-100%).");
        }
        if(G==Group::Quality&&Next.Quality.Hardware&&!FieldVideo::Capable()&&!Prior.Quality.Hardware)
            return Result::Reject("This renderer cannot enable hardware rays. Existing lighting remains available.");
        if(G==Group::Quality&&!Rollback&&Next.Quality.Lumen&&Changes.count("Graphics.Hardware.Lumen"))
        {
            const auto ActualLevels=Scalability::GetQualityLevels();
            if(ActualLevels.GlobalIlluminationQuality<2||ActualLevels.ReflectionQuality<2)
                return Result::Reject("Set both GI and reflection quality to High or better first. Hardware Lumen cannot be active with the lower groups.");
        }
        if(G==Group::DisplaySafe&&!Rollback&&FieldVideo::Previewing())return Result::Reject("Finish the existing HDR preview first.");
        return Result::Success();
    }
    Result Prepare(Group G,const Values& Changes)const
    {
        if(!LocalOwner())return Result::Reject("No local game controller.");
        if(G==Group::Input){const FEntry* First=nullptr;FKey Target;return BindingPlan(Changes,First,Target);}
        FStage Prior,Next;return Draft(G,Changes,Prior,Next,false);
    }
    Result Write(Group G,const Values& Changes,bool Rollback)
    {
        if(!LocalOwner())return Result::Reject("No local game controller.");
        if(G==Group::Input)
        {
            const FEntry* First=nullptr;FKey Target;
            if(auto Plan=BindingPlan(Changes,First,Target);!Plan)return Plan;
            if(!First)return Result::Success();
            FString Reason;if(!PC->BindLocalKey(First->LogicalKey,Target,Reason))return Result::Reject(Narrow(Reason));
        }
        else
        {
            // Rollback is deliberately idempotent if a failing owner did not
            // mutate its requested value; avoid a second unnecessary disk write.
            bool Same=true;for(const auto& P:Changes){const auto Current=Read(P.first,true);if(!Current||!SameValue(*Current,P.second)){Same=false;break;}}
            if(Same)return Result::Success();
            FStage Prior,Next;
            if(auto R=Draft(G,Changes,Prior,Next,Rollback);!R)return R;
            auto* U=UserSettings();
            switch(G)
            {
            case Group::Profile:
                if(!Pref->Apply(Next.Profile))return Result::Reject("Owner could not save Wayfinder profile; previous file protected.");break;
            case Group::Measurement:
                if(!Pref->SetMeasurements(Next.Measurements))return Result::Reject("Measurement preference could not be saved; original protected.");break;
            case Group::Steering:
                if(!Pref->SetGliderMouseSteering(Next.MouseSteering))return Result::Reject("Glider steering file is protected or write failed.");break;
            case Group::Handling:
                if(!Pref->SetGliderHandling(Next.Center,Next.Smoothing))return Result::Reject("Glider handling file is protected or write failed.");break;
            case Group::Vario:
                if(Pref->ShowGliderVario!=Next.Vario&&!Pref->ToggleGliderVario())return Result::Reject("Variometer preference protected or write failed.");break;
            case Group::VarioAudio:
                if(!Pref->SetGliderVarioAudio(Next.VarioAudio))return Result::Reject("Variometer audio preference protected or write failed.");break;
            case Group::Diagnostic:
                if(Pref->ShowFPS!=Next.FPS&&!Pref->ToggleFPS())return Result::Reject("Counter preference write failed.");break;
            case Group::Quality:
                FieldVideo::Save(Next.Quality);break;
            case Group::Scalability:
            {
                if(!U)return Result::Reject("Settings owner unavailable.");
                FScaleDriver Driver;
                if(WayfinderII::RenderScale::Apply(Prior.Levels->ResolutionQuality,*Next.Levels,Driver)!=WayfinderII::RenderScale::EResult::Applied)
                    return Result::Reject("Native scalability owner rejected the change or render-scale readback.");
                U->ScalabilityQuality=Driver.Read();U->SaveSettings();break;
            }
            case Group::DisplaySafe:
            {
                if(!U)return Result::Reject("Settings owner unavailable.");
                U->SetVSyncEnabled(Next.Sync);U->SetFrameRateLimit(float(Next.FrameCap));
                U->ScalabilityQuality=Scalability::GetQualityLevels();U->ApplyNonResolutionSettings();
                if(FScaleDriver{}.CanSaveGroups())U->SaveSettings();else U->SaveConfig(CPF_Config,*GGameUserSettingsIni);break;
            }
            default:return Result::Reject("Not an admitted native transaction.");
            }
        }
        for(const auto& P:Changes)
        {
            const auto Current=Read(P.first,true);
            if(!Current||!SameValue(*Current,P.second))return Result::Reject("Native owner requested readback disagrees: "+P.first);
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Only actual attended Hanami transactions, after native owner requested readback.
        if(!FApp::IsUnattended()&&WildwoodStudio::HanamiAttendedPreviewEnabled(PC->GetWorld())&&(G==Group::Vario||G==Group::VarioAudio)){
            UE_LOG(LogTemp,Display,TEXT("COMPASS_HANAMI_PREF_WRITE group=%s actual_enabled=%d actual_audio=%d requested_readback=1 rollback=%d flight_claim=0"),G==Group::Vario?TEXT("variometer"):TEXT("audio"),int32(Pref->ShowGliderVario),Pref->GliderVarioAudio,int32(Rollback));
        }
#endif
        return Result::Success();
    }
};

FNativeSettings::FNativeSettings(AHorizonController* C,UWayfinderPreferences* P):Impl(std::make_unique<FImpl>(C,P)){}
FNativeSettings::~FNativeSettings(){EndCompare();}
Result FNativeSettings::BeginCompare(const Id& Setting,const Value& Pending)
{
    if(!Impl->LocalOwner())return Result::Reject("No local game controller.");
    const auto* E=Impl->Find(Setting);
    if(!E||!E->D.Previewable)return Result::Reject("This setting has no safe live comparison path.");
    if(auto R=CheckValue(E->D,Pending);!R)return R;
    if(auto R=Impl->CheckContext(*E);!R)return R;
    if(const auto Current=Impl->Read(Setting,false);!Current||SameValue(*Current,Pending))
        return Result::Reject("Change the setting first to compare its pending value with the actual scene.");
    FieldVideo::ELensEffect Effect;
    if(Setting=="Graphics.Image.DepthOfField")Effect=FieldVideo::ELensEffect::Focus;
    else if(Setting=="Graphics.Image.Bloom")Effect=FieldVideo::ELensEffect::Bloom;
    else if(Setting=="Graphics.Image.LensFlare")Effect=FieldVideo::ELensEffect::Flare;
    else if(Setting=="Graphics.Image.FilmGrain")Effect=FieldVideo::ELensEffect::Grain;
    else if(Setting=="Graphics.Image.ColorFringe")Effect=FieldVideo::ELensEffect::Fringe;
    else return Result::Reject("This setting has no safe live comparison path.");
    const auto* Choice=std::get_if<std::string>(&Pending);
    if(!Choice)return Result::Reject("Invalid comparison choice.");
    const int32 Selected=*Choice=="default"?0:*Choice=="off"?1:*Choice=="on"?2:-1;
    if(Selected<0)return Result::Reject("Invalid comparison choice.");
    EndCompare();
    Impl->CompareToken=FieldVideo::BeginLensComparison(Impl->PC.Get(),Effect,Selected);
    return Impl->CompareToken?Result::Success():Result::Reject("Comparison needs a foreground standalone walking view, one local viewer, known display and no competing preview. Return to the field and try again.");
}
Result FNativeSettings::EndCompare()
{
    if(!IsInGameThread())return Result::Reject("Comparison must end on the game thread.");
    FieldVideo::EndLensComparison(Impl->CompareToken);Impl->CompareToken=0;return Result::Success();
}
bool FNativeSettings::IsComparing()const{return FieldVideo::LensComparisonActive(Impl->CompareToken);}
Result FNativeSettings::Register(Registry& Registry)const
{
    for(const auto& E:Impl->Fields)if(auto R=Registry.Add(E.D);!R)return R;
    return Result::Success();
}
Adapters FNativeSettings::MakeAdapters()
{
    Adapters A;
    for(Group G:{Group::Profile,Group::Measurement,Group::Steering,Group::Handling,Group::Vario,Group::VarioAudio,Group::Diagnostic,Group::Quality,Group::Scalability,Group::DisplaySafe,Group::DisplayRisk,Group::Input})
    {
        Adapter V;
        V.Read=[this,G](const Id& Key)->std::optional<Value>{const auto* E=Impl->Find(Key);return E&&E->G==G?Impl->Read(Key,false):std::nullopt;};
        V.Requested=[this,G](const Id& Key)->std::optional<Value>{const auto* E=Impl->Find(Key);return E&&E->G==G?Impl->Read(Key,true):std::nullopt;};
        V.Prepare=[this,G](const Values& Changes){return Impl->Prepare(G,Changes);};
        V.Commit=[this,G](const Values& Changes){EndCompare();return Impl->Write(G,Changes,false);};
        V.Rollback=[this,G](const Values& Changes){EndCompare();return Impl->Write(G,Changes,true);};
        V.RestartPending=[this,G](const Id& Key)->std::optional<bool>{
            if(G!=Group::Quality||!Key.starts_with("Graphics.Hardware."))return std::nullopt;
            if(!Impl->RendererOwner())return false;
            const auto Saved=FieldVideo::Quality();const auto Actual=FieldVideo::TracingState();
            return Radiance::Tracing::MasterRestartPending(Actual.Capable,Saved.Hardware,Actual.Master,Actual.MasterControlBlocked);
        };
        A.emplace(Owner(G),std::move(V));
    }
    return A;
}
std::set<std::string> FNativeSettings::Capabilities()const{return Impl->Capabilities();}
bool FNativeSettings::NeedsConfirmedDisplayRoute(const Id& Setting)const{const auto* E=Impl->Find(Setting);return E&&E->G==Group::DisplayRisk;}
FString FNativeSettings::ActualTracingStatus()const
{
    if(!Impl->RendererOwner())return TEXT("No actual local renderer owner readback available.");
    const auto Q=FieldVideo::Quality();const auto S=FieldVideo::TracingState();
    using namespace Radiance::Tracing;
    const TCHAR* ActiveCoverage=TEXT("Neither GI nor reflections");
    switch(Coverage(S.GI,S.Reflections)){
    case ECoverage::Both:ActiveCoverage=TEXT("GI and reflections");break;
    case ECoverage::GIOnly:ActiveCoverage=TEXT("GI only");break;
    case ECoverage::ReflectionsOnly:ActiveCoverage=TEXT("Reflections only");break;
    default:break;}
    const TCHAR* Restart=TEXT("Current master matches the saved preference; Lumen coverage also depends on independent quality, methods and allow flags.");
    if(!S.Capable)Restart=TEXT("Hardware tracing unavailable; no restart promise.");
    else if(Q.Hardware!=S.Master&&S.MasterControlBlocked)Restart=TEXT("Master is held by an unavailable or external control; saved request differs and restart alone is not guaranteed.");
    else if(MasterRestartPending(S.Capable,Q.Hardware,S.Master,S.MasterControlBlocked))Restart=TEXT("Full restart required for the saved hardware master preference.");
    FString Status=FString::Printf(TEXT("Hardware rays: saved %s / active %s / supported %s. Hardware Lumen: saved %s / renderer gate %s. Active coverage: %s. Hardware GI %s (group %d), reflections %s (group %d), traced sun %s, mist %s. %s"),
        Q.Hardware?TEXT("On"):TEXT("Off"),S.Master?TEXT("On"):TEXT("Off"),S.Capable?TEXT("Yes"):TEXT("No"),
        Q.Lumen?TEXT("On"):TEXT("Off"),S.LumenCVar<0?TEXT("Unknown"):S.LumenCVar==1?TEXT("On"):TEXT("Off"),ActiveCoverage,
        S.GI?TEXT("On"):TEXT("Off"),S.GIQuality,S.Reflections?TEXT("On"):TEXT("Off"),S.ReflectionQuality,
        S.Sun?TEXT("On"):TEXT("Off"),S.Mist?TEXT("On"):TEXT("Off"),Restart);
    FIntPoint Input,Output;
    if(Radiance::LastRaster(Input,Output))Status+=FString::Printf(TEXT(" Last rendered view %d x %d, output %d x %d."),Input.X,Input.Y,Output.X,Output.Y);
    return Status;
}
}
