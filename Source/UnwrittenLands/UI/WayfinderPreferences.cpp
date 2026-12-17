#include "WayfinderPreferences.h"
#include "Engine/LocalPlayer.h"
#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "EngineUtils.h"
#include "Sound/SoundWave.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FString FWayfinderOptions::Encode() const
{
    return FString::Printf(TEXT("Wayfinder/5 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d"),
        int32(Mode), Scale, HighContrast, ReducedMotion, Grid, Master, FieldOfView, Blur,
        DaylightTenths, Wind, Surf, Rain, Steps, Mouse, Stick, DeadZone, InvertMouse, InvertStick, Distance);
}

bool FWayfinderOptions::Decode(const FString& Text, FWayfinderOptions& Out)
{
    TArray<FString> Fields;
    Text.ParseIntoArray(Fields, TEXT(" "), false);
    if (!(Fields.Num() == 6 && Fields[0] == TEXT("Wayfinder/1")) &&
        !(Fields.Num() == 9 && Fields[0] == TEXT("Wayfinder/2")) &&
        !(Fields.Num() == 10 && Fields[0] == TEXT("Wayfinder/3")) &&
        !(Fields.Num() == 19 && Fields[0] == TEXT("Wayfinder/4")) &&
        !(Fields.Num() == 20 && Fields[0] == TEXT("Wayfinder/5"))) return false;
    int32 Values[19] = {0,0,0,0,0,-1,0,-1,DefaultDaylight,100,100,100,100,100,100,0,0,0,100};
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
    Out = {EWayfinderMode(Values[0]), Values[1], Values[2]!=0, Values[3]!=0, Values[4]!=0,
        Values[5], Values[6], Values[7], Values[8], Values[9], Values[10], Values[11],
        Values[12], Values[13], Values[14], Values[15], Values[16]!=0, Values[17]!=0, Values[18]};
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

void UWayfinderPreferences::ReadProfile()
{
    // 036 and earlier reject v5. Keep the last compatible profile intact
    // for a rollback, even after the first settings change on a new build.
    Path = Directory() / TEXT("Interface.v5.txt");
    Options = {};
    auto& Files = IFileManager::Get();
    const FString Source = Files.FileExists(*Path) ? Path : Directory() / TEXT("Interface.txt");
    FString Content;
    CanWrite = !Files.FileExists(*Source) || (Files.FileSize(*Source) <= 256 &&
        FFileHelper::LoadFileToString(Content, *Source) && FWayfinderOptions::Decode(Content, Options));
    // Keep the Developer preference independent of the v5 settings draft.
    const FString Counter = Directory() / TEXT("EngineFPS.txt");
    FString Value;
    CanWriteFPS = !Files.FileExists(*Counter) || (Files.FileSize(*Counter)==1 &&
        FFileHelper::LoadFileToString(Value,*Counter) && (Value==TEXT("0") || Value==TEXT("1")));
    ShowFPS = CanWriteFPS && Value==TEXT("1");
    ApplyAudio();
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
    if (Options.Master >= 0) World->GetAudioDevice()->SetTransientPrimaryVolume(Options.Master * .01f);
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
    Trim(Island->Showers, Options.Rain);
    Trim(Island->Splash, Options.Steps);
    for (const auto& Sound : Island->Treads) Trim(Sound, Options.Steps);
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
    if (Changed) ApplyAudio();
    return true;
}
