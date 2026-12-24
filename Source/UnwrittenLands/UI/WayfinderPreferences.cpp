#include "WayfinderPreferences.h"
#include "../Camera/FreeGazeCamera.h"
#include "Engine/LocalPlayer.h"
#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "EngineUtils.h"
#include "Sound/SoundWave.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if PLATFORM_WINDOWS
// Do not leak Win32 legacy near macro into later unity sources.
#pragma push_macro("near")
#include "Windows/WindowsHWrapper.h"
#pragma pop_macro("near")
#else
#include <cstdio>
#endif

bool FWayfinderOptions::GazeTrial()
{
    return UFreeGazeLocal::TrialEnabled();
}

FString FWayfinderOptions::Encode() const
{
    FString Record=FString::Printf(TEXT("Wayfinder/5 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d"),
        int32(Mode), Scale, HighContrast, ReducedMotion, Grid, Master, FieldOfView, Blur,
        DaylightTenths, Wind, Surf, Rain, Steps, Mouse, Stick, DeadZone, InvertMouse, InvertStick, Distance);
    if (GazeTrial())
    {
        Record.ReplaceInline(TEXT("Wayfinder/5 "),TEXT("Wayfinder/8 "));
        Record+=FString::Printf(TEXT(" %d %d %d %d %d %d %d %d %d %d %d %d %d"),Gaze.Shoulder,Gaze.BlendMs,
            Gaze.Response,Gaze.BobPercent,Gaze.SprintFov,Gaze.AnticipationCm,Gaze.EyeDegrees,Gaze.BreathPercent,
            Gaze.LandingPercent,Gaze.PivotCm,Gaze.Vertical,Gaze.Recovery,Gaze.Recenter);
        Record+=FString::Printf(TEXT(" %d %d %d %d"),Gaze.RunPercent,Gaze.SwayPercent,
            Gaze.AccelPercent,Gaze.RotationPercent);
    }
    return Record;
}

bool FWayfinderOptions::Decode(const FString& Text, FWayfinderOptions& Out)
{
    TArray<FString> Fields;
    Text.ParseIntoArray(Fields, TEXT(" "), false);
    if (!(Fields.Num() == 6 && Fields[0] == TEXT("Wayfinder/1")) &&
        !(Fields.Num() == 9 && Fields[0] == TEXT("Wayfinder/2")) &&
        !(Fields.Num() == 10 && Fields[0] == TEXT("Wayfinder/3")) &&
        !(Fields.Num() == 19 && Fields[0] == TEXT("Wayfinder/4")) &&
        !(Fields.Num() == 20 && Fields[0] == TEXT("Wayfinder/5")) &&
        !(GazeTrial() && Fields.Num()==30 && Fields[0]==TEXT("Wayfinder/6")) &&
        !(GazeTrial() && Fields.Num()==33 && Fields[0]==TEXT("Wayfinder/7")) &&
        !(GazeTrial() && Fields.Num()==37 && Fields[0]==TEXT("Wayfinder/8"))) return false;
    // Profiles through v5 had no first-person sliders. Carry explicit
    // zero strengths from later versions through migration and restart.
    constexpr FreeGaze::FCameraOptions Eye;
    int32 Values[36] = {0,0,0,0,0,-1,0,-1,DefaultDaylight,100,100,100,100,100,100,0,0,0,100,
        22,400,1,Eye.BobPercent,0,0,0,Eye.BreathPercent,Eye.LandingPercent,38,1,1,1};
    for (int32 I = 0; I < Fields.Num()-1; ++I)
        if (!LexTryParseString(Values[I], *Fields[I+1]) || Fields[I+1] != LexToString(Values[I])) return false;
    if (Values[0] < 0 || Values[0] > 2 ||
        (Values[1] != 100 && Values[1] != 115 && Values[1] != 130)) return false;
    for (int32 I = 2; I < 5; ++I) if (Values[I] != 0 && Values[I] != 1) return false;
    if (Values[8] < -12 || Values[8] > 4 || Values[5] < -1 || Values[5] > 100 || Values[7] < -1 || Values[7] > 100 ||
        (Values[6] != 0 && (Values[6] < 65 || Values[6] > 110))) return false;
    for (int32 I=9; I<=12; ++I) if (Values[I]<0 || Values[I]>100) return false;
    for (int32 I=13; I<=14; ++I) if (Values[I]<25 || Values[I]>200) return false;
    if (Values[15]<0 || Values[15]>40 || (Values[16]&~1) || (Values[17]&~1)) return false;
    if (Values[18]<65 || Values[18]>100) return false;
    // The earlier trial used the same preset for all three positional responses.
    if (Fields.Num()==30) Values[29]=Values[30]=Values[21];
    if (Fields.Num()<37)
    {
        // In v6/v7 walking controlled all three. In particular, an old
        // zero must not gain motion when this profile is read or applied.
        Values[32]=Values[33]=Values[34]=Values[22];
        Values[35]=Eye.RotationPercent;
    }
    const FreeGaze::FCameraOptions CameraDraft{Values[19], Values[20], Values[21], Values[22], Values[23],
        Values[24], Values[25], Values[26], Values[27], Values[28], Values[29], Values[30], Values[31],
        Values[32],Values[33],Values[34],Values[35]};
    if (!CameraDraft.Valid()) return false;
    Out = {EWayfinderMode(Values[0]), Values[1], Values[2]!=0, Values[3]!=0, Values[4]!=0,
        Values[5], Values[6], Values[7], Values[8], Values[9], Values[10], Values[11],
        Values[12], Values[13], Values[14], Values[15], Values[16]!=0, Values[17]!=0, Values[18],CameraDraft};
    return true;
}

FString UWayfinderPreferences::Directory() const
{
    FString Profile = FString::Printf(TEXT("Player%d"), GetLocalPlayer()->GetLocalPlayerIndex());
#if WITH_EDITOR
    if (GetWorld() && GetWorld()->WorldType == EWorldType::PIE)
        Profile += FString::Printf(TEXT("-PIE%d"), GetWorld()->GetPackage()->GetPIEInstanceID());
#endif
    return FPaths::ProjectSavedDir() / TEXT("Wayfinder") / Profile;
}

namespace
{
using MeasurementProfile=CompassNative::Measurement::Profile;
bool LoadMeasurement(const FString& File,MeasurementProfile& Out,FString& Original)
{
    auto& FS=IFileManager::Get();Out={};Original.Reset();
    if(FS.DirectoryExists(*File))return false;
    if(!FS.FileExists(*File))return true; // every existing player keeps legacy defaults until saving this preference
    const int64 Size=FS.FileSize(*File);TArray<uint8> Data;
    if(Size<=0||Size>64||!FFileHelper::LoadFileToArray(Data,*File)||Data.Num()!=Size)return false;
    const std::string Bytes(reinterpret_cast<const char*>(Data.GetData()),Data.Num());
    const auto Parsed=MeasurementProfile::Decode(Bytes);if(!Parsed)return false;
    Out=*Parsed;Original=UTF8_TO_TCHAR(Bytes.c_str());return true;
}
}

void UWayfinderPreferences::ReadProfile()
{
    // Never overwrite an earlier profile on Apply or downgrade on a bad record.
    const FString V5=Directory()/TEXT("Interface.v5.txt");
    const FString V6=Directory()/TEXT("Interface.v6.txt");
    const FString V7=Directory()/TEXT("Interface.v7.txt");
    Path = FWayfinderOptions::GazeTrial() ? Directory()/TEXT("Interface.v8.txt") : V5;
    Options = {};
    ++CameraRevision;
    auto& Files = IFileManager::Get();
    const FString Source = Files.FileExists(*Path) ? Path :
        FWayfinderOptions::GazeTrial() && Files.FileExists(*V7) ? V7 :
        FWayfinderOptions::GazeTrial() && Files.FileExists(*V6) ? V6 :
        Files.FileExists(*V5) ? V5 : Directory() / TEXT("Interface.txt");
    FString Content;
    CanWrite = !Files.FileExists(*Source) || (Files.FileSize(*Source) <= 256 &&
        FFileHelper::LoadFileToString(Content, *Source) && FWayfinderOptions::Decode(Content, Options));
    MeasurementPath=Directory()/TEXT("Measurements.v1.txt");
    CanWriteMeasurements=LoadMeasurement(MeasurementPath,MeasurementOptions,MeasurementOriginal);
    // Keep the Developer preference independent of the v5 settings draft.
    const FString Counter = Directory() / TEXT("EngineFPS.txt");
    FString Value;
    CanWriteFPS = !Files.FileExists(*Counter) || (Files.FileSize(*Counter)==1 &&
        FFileHelper::LoadFileToString(Value,*Counter) && (Value==TEXT("0") || Value==TEXT("1")));
    ShowFPS = CanWriteFPS && Value==TEXT("1");
    const FString Glider=Directory()/TEXT("GliderSteering.txt");
    Value.Reset();
    CanWriteGlider=!Files.FileExists(*Glider)||(Files.FileSize(*Glider)==1&&FFileHelper::LoadFileToString(Value,*Glider)&&(Value==TEXT("0")||Value==TEXT("1")));
    GliderMouseSteering=CanWriteGlider&&Value==TEXT("1");
    const FString VarioPath=Directory()/TEXT("GliderVario.txt");
    Value.Reset();
    CanWriteGliderVario=!Files.FileExists(*VarioPath)||(Files.FileSize(*VarioPath)==1&&FFileHelper::LoadFileToString(Value,*VarioPath)&&(Value==TEXT("0")||Value==TEXT("1")));
    ShowGliderVario=CanWriteGliderVario&&Value==TEXT("1");
    const FString VarioAudio=Directory()/TEXT("GliderVarioAudio.txt");
    Value.Reset();GliderVarioAudio=0;CanWriteGliderVarioAudio=!Files.FileExists(*VarioAudio);
    if(!CanWriteGliderVarioAudio&&Files.FileSize(*VarioAudio)==3&&FFileHelper::LoadFileToString(Value,*VarioAudio)&&Value.Len()==3&&FChar::IsDigit(Value[0])&&FChar::IsDigit(Value[1])&&FChar::IsDigit(Value[2])){
        const int32 strength=FCString::Atoi(*Value);if(strength<=100){CanWriteGliderVarioAudio=true;GliderVarioAudio=strength;}
    }
    const FString Handling=Directory()/TEXT("GliderHandling.txt");
    Value.Reset();GliderAutoCenter=false;GliderSmoothing=65;
    CanWriteGliderHandling=!Files.FileExists(*Handling);
    if(!CanWriteGliderHandling&&Files.FileSize(*Handling)==5&&FFileHelper::LoadFileToString(Value,*Handling)&&Value.Len()==5&&
       (Value[0]==TEXT('0')||Value[0]==TEXT('1'))&&Value[1]==TEXT(',')&&
       FChar::IsDigit(Value[2])&&FChar::IsDigit(Value[3])&&FChar::IsDigit(Value[4])){
        const int32 Strength=FCString::Atoi(*Value.Mid(2));
        if(Strength>=0&&Strength<=100){CanWriteGliderHandling=true;GliderAutoCenter=Value[0]==TEXT('1');GliderSmoothing=Strength;}
    }

#if WITH_EDITOR
    if (GetWorld() && GetWorld()->WorldType == EWorldType::PIE &&
        (FParse::Param(FCommandLine::Get(),TEXT("GazeTempo")) || FParse::Param(FCommandLine::Get(),TEXT("FrameAudit"))))
    {
        // Compare stock and trial defaults without recording any player preferences.
        const bool Defaults = CanWrite && !ShowFPS && Options.Encode()==FWayfinderOptions{}.Encode();
        UE_LOG(LogTemp,Display,TEXT("GAZE_PROFILE trial=%d defaults=%d"),int(FWayfinderOptions::GazeTrial()),int(Defaults));
    }
#endif
    ApplyAudio();
}

bool UWayfinderPreferences::SetMeasurements(const MeasurementProfile& Draft)
{
    if(!CanWriteMeasurements||MeasurementPath.IsEmpty()||!Draft.Valid())return false;
    if(Draft==MeasurementOptions)return true;
    auto& FS=IFileManager::Get();MeasurementProfile Check;FString Prior;
    if(!LoadMeasurement(MeasurementPath,Check,Prior)||Prior!=MeasurementOriginal)
    { CanWriteMeasurements=false;return false; }
    if(!FS.MakeDirectory(*Directory(),true))return false;
    const auto Encoded=Draft.Encode();const FString Next=UTF8_TO_TCHAR(Encoded.c_str());
    const FString Temp=MeasurementPath+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".tmp");
    if(!FFileHelper::SaveStringToFile(Next,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&FS,FILEWRITE_NoReplaceExisting))return false;
    auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
    TUniquePtr<IFileHandle> Stage(Platform.OpenWrite(*Temp,true,false));
    const bool Flushed=Stage&&Stage->Flush(true);Stage.Reset();
    if(!Flushed){FS.Delete(*Temp);return false;}
    FString Readback;
    if(!LoadMeasurement(Temp,Check,Readback)||Check!=Draft||Readback!=Next||
        !LoadMeasurement(MeasurementPath,Check,Prior)||Prior!=MeasurementOriginal)
    { FS.Delete(*Temp);return false; }
    // Same-directory atomic replacement, keeping the prior record on failure.
    // Generic IFileManager replacement deletes its target before attempting a move.
    const FString Source=FS.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
    const FString Target=FS.ConvertToAbsolutePathForExternalAppForWrite(*MeasurementPath);
#if PLATFORM_WINDOWS
    const bool Published=::MoveFileExW(*Source,*Target,MOVEFILE_WRITE_THROUGH |
        (MeasurementOriginal.IsEmpty()?0:MOVEFILE_REPLACE_EXISTING))!=0;
#else
    const bool Published=MeasurementOriginal.IsEmpty()?FS.Move(*MeasurementPath,*Temp,false,false,false,true):
        std::rename(TCHAR_TO_UTF8(*Source),TCHAR_TO_UTF8(*Target))==0;
#endif
    if(!Published){FS.Delete(*Temp);return false;}
    if(!LoadMeasurement(MeasurementPath,Check,Readback)||Check!=Draft||Readback!=Next)
    { CanWriteMeasurements=false;return false; }
    MeasurementOptions=Draft;MeasurementOriginal=Next;return true;
}

bool UWayfinderPreferences::SetGliderMouseSteering(bool Enabled)
{
    if(!CanWriteGlider)return false;
    const FString File=Directory()/TEXT("GliderSteering.txt"),Temp=File+TEXT(".tmp");
    auto& Files=IFileManager::Get();
    if(!Files.MakeDirectory(*Directory(),true)||!FFileHelper::SaveStringToFile(Enabled?TEXT("1"):TEXT("0"),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||!Files.Move(*File,*Temp,true,false,false,true))return false;
    GliderMouseSteering=Enabled;return true;
}

bool UWayfinderPreferences::SetGliderHandling(bool AutoCenter,int32 Smoothing)
{
    if(!CanWriteGliderHandling||Smoothing<0||Smoothing>100)return false;
    const FString File=Directory()/TEXT("GliderHandling.txt"),Temp=File+TEXT(".tmp");
    auto& Files=IFileManager::Get();
    const FString Value=FString::Printf(TEXT("%d,%03d"),int(AutoCenter),Smoothing);
    if(!Files.MakeDirectory(*Directory(),true)||!FFileHelper::SaveStringToFile(Value,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||!Files.Move(*File,*Temp,true,false,false,true))return false;
    GliderAutoCenter=AutoCenter;GliderSmoothing=Smoothing;return true;
}

bool UWayfinderPreferences::ToggleGliderVario()
{
    if(!CanWriteGliderVario)return false;
    const FString File=Directory()/TEXT("GliderVario.txt"),Temp=File+TEXT(".tmp");
    auto& Files=IFileManager::Get();
    if(!Files.MakeDirectory(*Directory(),true)||!FFileHelper::SaveStringToFile(ShowGliderVario?TEXT("0"):TEXT("1"),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||!Files.Move(*File,*Temp,true,false,false,true))return false;
    ShowGliderVario=!ShowGliderVario;return true;
}

bool UWayfinderPreferences::SetGliderVarioAudio(int32 Strength)
{
    if(!CanWriteGliderVarioAudio||Strength<0||Strength>100)return false;
    const FString File=Directory()/TEXT("GliderVarioAudio.txt"),Temp=File+TEXT(".tmp");auto& Files=IFileManager::Get();
    if(!Files.MakeDirectory(*Directory(),true)||!FFileHelper::SaveStringToFile(FString::Printf(TEXT("%03d"),Strength),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||!Files.Move(*File,*Temp,true,false,false,true))return false;
    GliderVarioAudio=Strength;return true;
}

bool UWayfinderPreferences::ToggleFPS()
{
    if (!CanWriteFPS) return false;
    const FString File = Directory() / TEXT("EngineFPS.txt");
    const FString Temp = File + TEXT(".tmp");
    auto& Files = IFileManager::Get();
    if (!Files.MakeDirectory(*Directory(),true) ||
        !FFileHelper::SaveStringToFile(ShowFPS ? TEXT("0") : TEXT("1"),*Temp,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
        !Files.Move(*File,*Temp,true,false,false,true)) return false;
    ShowFPS = !ShowFPS;
    return true;
}

void UWayfinderPreferences::ReleaseAudio()
{
    if (auto* Manager = FAudioDeviceManager::Get())
        for (const FName Wave : Trimmed) Manager->ResetDynamicSoundVolume(ESoundType::Wave, Wave);
    Trimmed.Reset();
}

void UWayfinderPreferences::ApplyAudio()
{
    // UE's wave trims multiply the live mix. They are process-local, so
    // exclude editor worlds and never write into a shared sound asset.
    auto* World = GetWorld();
    if (!World || World->WorldType != EWorldType::Game || !World->GetAudioDevice()) return;
    // -1 means the engine's neutral transient gain, not the last value from
    // a cancelled or previous local preference. Restore 1 on reset/rollback.
    World->GetAudioDevice()->SetTransientPrimaryVolume(Options.Master>=0 ? Options.Master*.01f : 1.f);
    auto* Manager = FAudioDeviceManager::Get();
    TActorIterator<AIsland> Island(World);
    if (!Manager || !Island) return;
    ReleaseAudio();
    auto Trim = [this,Manager](USoundBase* Sound, int32 Volume){
        if (Volume == 100 || !Cast<USoundWave>(Sound)) return;
        Trimmed.Add(Sound->GetFName());
        Manager->SetDynamicSoundVolume(ESoundType::Wave,Sound->GetFName(),Volume*.01f);
    };
    Trim(Island->Boughs, Options.Wind);
    Trim(Island->Swash, Options.Surf);
    Trim(Island->Runnel, Options.Surf);
    Trim(Island->Riffle, Options.Surf);
    Trim(Island->Showers, Options.Rain);
    Trim(Island->Splash, Options.Steps);
    for (const auto& Sound : Island->Treads) Trim(Sound, Options.Steps);
    for (const auto& Sound : Island->WoodlandSteps) Trim(Sound, Options.Steps);
}

bool UWayfinderPreferences::Apply(const FWayfinderOptions& Draft)
{
    FWayfinderOptions Checked;
    if (!CanWrite || Path.IsEmpty() || !FWayfinderOptions::Decode(Draft.Encode(), Checked)) return false;
    auto& Files = IFileManager::Get();
    const FString Temp = Path + TEXT(".tmp");
    if (!Files.MakeDirectory(*Directory(), true) ||
        !FFileHelper::SaveStringToFile(Draft.Encode(), *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
        !Files.Move(*Path, *Temp, true, false, false, true)) return false;
    const bool Changed = Options.Master != Checked.Master || Options.Wind != Checked.Wind ||
        Options.Surf != Checked.Surf || Options.Rain != Checked.Rain || Options.Steps != Checked.Steps;
    Options = Checked;
    ++CameraRevision;
    if (Changed) ApplyAudio();
    return true;
}
