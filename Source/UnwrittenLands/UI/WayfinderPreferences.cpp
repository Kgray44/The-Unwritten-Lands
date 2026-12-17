#include "WayfinderPreferences.h"
#include "Engine/LocalPlayer.h"
#include "AudioDevice.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FString FWayfinderOptions::Encode() const
{
    return FString::Printf(TEXT("Wayfinder/3 %d %d %d %d %d %d %d %d %d"), int32(Mode), Scale, HighContrast, ReducedMotion, Grid, Master, FieldOfView, Blur, DaylightTenths);
}

bool FWayfinderOptions::Decode(const FString& Text, FWayfinderOptions& Out)
{
    TArray<FString> Fields;
    Text.ParseIntoArray(Fields, TEXT(" "), false);
    if (!(Fields.Num() == 6 && Fields[0] == TEXT("Wayfinder/1")) &&
        !(Fields.Num() == 9 && Fields[0] == TEXT("Wayfinder/2")) &&
        !(Fields.Num() == 10 && Fields[0] == TEXT("Wayfinder/3"))) return false;
    int32 Values[9] = {0,0,0,0,0,-1,0,-1,DefaultDaylight};
    for (int32 I = 0; I < Fields.Num()-1; ++I)
        if (!LexTryParseString(Values[I], *Fields[I+1]) || Fields[I+1] != LexToString(Values[I])) return false;
    if (Values[0] < 0 || Values[0] > 2 ||
        (Values[1] != 100 && Values[1] != 115 && Values[1] != 130)) return false;
    for (int32 I = 2; I < 5; ++I) if (Values[I] != 0 && Values[I] != 1) return false;
    if (Values[8] < -12 || Values[8] > 4 || Values[5] < -1 || Values[5] > 100 || Values[7] < -1 || Values[7] > 100 ||
        (Values[6] != 0 && (Values[6] < 65 || Values[6] > 110))) return false;
    Out = {EWayfinderMode(Values[0]), Values[1], Values[2]!=0, Values[3]!=0, Values[4]!=0,
        Values[5], Values[6], Values[7], Values[8]};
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
    Path = Directory() / TEXT("Interface.txt");
    Options = {};
    auto& Files = IFileManager::Get();
    FString Content;
    CanWrite = !Files.FileExists(*Path) || (Files.FileSize(*Path) <= 256 &&
        FFileHelper::LoadFileToString(Content, *Path) && FWayfinderOptions::Decode(Content, Options));
    ApplyAudio();
}

void UWayfinderPreferences::ApplyAudio() const
{
    if (!GetWorld() || GetWorld()->WorldType != EWorldType::Game || Options.Master < 0) return;
    if (auto Device = GetWorld()->GetAudioDevice()) Device->SetTransientPrimaryVolume(Options.Master * .01f);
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
    const int32 OldMaster = Options.Master;
    Options = Checked;
    if (Options.Master != OldMaster) ApplyAudio();
    return true;
}
