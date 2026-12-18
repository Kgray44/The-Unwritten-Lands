// Editor-only persistence fixture. The only retained artifact is a tiny
// optional metadata record, outside the journal. Never create another PNG.
#if WITH_EDITOR
#include "../FieldCamera.h"
#include "Async/Async.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace FieldJournalTest
{
static bool Enabled(const UWorld* World)
{
    return World && World->WorldType==EWorldType::PIE && World->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence"));
}

static FString Folder()
{
    return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Automation/FieldCamera"));
}

void Save(const UWorld* World,const FFieldPrint& Print)
{
    if (!Enabled(World) || !FParse::Param(FCommandLine::Get(),TEXT("FieldJournalProbe"))) return;
    const FString Dir=Folder();
    auto Data=Print.PackDetails();
    const FString Id=Print.PhotoId.ToString(EGuidFormats::Digits);
    const FString File=Dir/(Id+TEXT(".bin"));
    auto& Files=IFileManager::Get();
    if (Data.IsEmpty() || !Files.MakeDirectory(*Dir,true)) return;
    TUniquePtr<FArchive> Writer(Files.CreateFileWriter(*File,FILEWRITE_NoReplaceExisting));
    if (!Writer) return;
    Writer->Serialize(Data.GetData(),Data.Num());
    if (Writer->Close() && !Writer->IsError())
        UE_LOG(LogTemp,Display,TEXT("FIELD_JOURNAL fixture=%s file=%s bytes=%d"),*Id,*Print.Filename,Data.Num());
}

void Reopen(const UWorld* World)
{
    FString Id,Leaf;
    if (!Enabled(World) || !FParse::Value(FCommandLine::Get(),TEXT("FieldReopen="),Id) ||
        !FParse::Value(FCommandLine::Get(),TEXT("FieldLeaf="),Leaf)) return;
    FGuid Target;
    if (!FGuid::ParseExact(Id,EGuidFormats::Digits,Target) || !Target.IsValid() ||
        Leaf.Len()!=19 || !Leaf.StartsWith(TEXT("ScreenShot")) || !Leaf.EndsWith(TEXT(".png"))) return;
    for (int I=10;I<15;++I) if (Leaf[I]<'0' || Leaf[I]>'9') return;
    const auto File=Folder()/(Target.ToString(EGuidFormats::Digits)+TEXT(".bin"));
    const auto Album=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
    Async(EAsyncExecution::ThreadPool,[File,Album,Leaf,Target]{
        auto Read=[](const FString& Path,int32 Limit,TArray<uint8>& Data)
        {
            TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path));
            if (!Reader || Reader->TotalSize()<1 || Reader->TotalSize()>Limit) return false;
            Data.SetNumUninitialized(int32(Reader->TotalSize()));
            Reader->Serialize(Data.GetData(),Data.Num());
            return !Reader->IsError();
        };
        TArray<uint8> Bytes,Photo;
        if (!Read(File,512,Bytes) || !Read(Album/Leaf,32*1024*1024,Photo)) return;
        auto Digest=FBlake3::HashBuffer(Photo.GetData(),Photo.Num());
        Photo.Empty();
        const auto Parsed=FFieldPrint::ReadDetails(Leaf,Digest,Bytes);
        if (!Parsed || Parsed->PhotoId!=Target || Parsed->PackDetails()!=Bytes ||
            Parsed->JournalCaption(Leaf,Digest).IsEmpty()) return;
        Digest.GetBytes()[0]^=1;
        if (FFieldPrint::ReadDetails(Leaf,Digest,Bytes)) return;
        auto Copy=Parsed->ImageOnlyCopy(Album);
        if (Copy.Num()>0)
            UE_LOG(LogTemp,Display,TEXT("FIELD_JOURNAL reopened=1 matched=1 staleRejected=1 exportPixelsVerified=1 bytes=%lld"),Copy.Num());
    });
}
}
#endif
