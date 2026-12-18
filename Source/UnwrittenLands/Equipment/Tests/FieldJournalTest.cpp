// Editor-only persistence fixture. The only retained artifact is a tiny
// optional metadata record, outside the journal. Never create another PNG.
#if WITH_EDITOR
#include "../FieldCamera.h"
#include "../FieldAtlas.h"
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
        if (FParse::Param(FCommandLine::Get(),TEXT("FieldAtlasProbe")))
        {
            int32 Visits=0;
            auto Seen=[&](const FVector& P){ ++Visits; return P==Parsed->Position; };
            if (!Parsed->World.IsValid() ||
                FieldAtlas::Pin(*Parsed,Leaf,Digest,FGuid(),Seen) ||
                FieldAtlas::Pin(*Parsed,Leaf,Digest,FGuid::NewGuid(),Seen) ||
                FieldAtlas::Pin(*Parsed,Leaf,Digest,Parsed->World,[](const FVector&){return false;}) ||
                FieldAtlas::Pin(*Parsed,TEXT("../other.png"),Digest,Parsed->World,Seen) || Visits!=0) return;
            auto Wrong=Digest;
            Wrong.GetBytes()[0]^=1;
            if (FieldAtlas::Pin(*Parsed,Leaf,Wrong,Parsed->World,Seen) || Visits!=0) return;
            const auto Location=FieldAtlas::Pin(*Parsed,Leaf,Digest,Parsed->World,Seen);
            if (!Location || Location->PhotoId!=Target || Visits!=1 || Location->Utc!=Parsed->Utc ||
                Location->Position!=Parsed->Position) return;
            std::atomic<bool> Stop{true};
            if (FieldAtlas::LoadFrame(*Parsed,Leaf,Digest,&Stop) ||
                FieldAtlas::LoadFrame(*Parsed,Leaf,Wrong) ||
                FieldAtlas::LoadFrame(*Parsed,TEXT("../other.png"),Digest)) return;
            auto Changed=*Parsed;
            Changed.ImageHash=Wrong;
            if (FieldAtlas::LoadFrame(Changed,Leaf,Wrong)) return;
            const auto Image=FieldAtlas::LoadFrame(*Parsed,Leaf,Digest);
            if (!Image || Image->Size.X<1 || Image->Size.Y<1 || FMath::Max(Image->Size.X,Image->Size.Y)>FieldAtlas::MaxEdge ||
                Image->BGRA.Num()!=int64(Image->Size.X)*Image->Size.Y*4) return;
            for (int64 I=3; I<Image->BGRA.Num(); I+=4) if (Image->BGRA[I]!=255) return;
            const auto Preview=FieldAtlas::LoadPreview(Leaf);
            if (!Preview || Preview->Hash!=Digest || Preview->OriginalSize!=Parsed->Pixels ||
                Preview->Frame.Size!=Image->Size || Preview->Frame.BGRA!=Image->BGRA ||
                FieldAtlas::LoadPreview(Leaf,&Stop) || FieldAtlas::LoadPreview(TEXT("../")+Leaf) ||
                FieldAtlas::LoadPreview(TEXT("ScreenShot.png")) || FieldAtlas::LoadPreview(TEXT("ScreenShot-1.png"))) return;
            UE_LOG(LogTemp,Display,TEXT("FIELD_PREVIEW samePixels=1 sameHash=1 size=%dx%d"),
                Preview->OriginalSize.X,Preview->OriginalSize.Y);
            UE_LOG(LogTemp,Display,TEXT("FIELD_ATLAS verified=1 world=1 surveyed=1 staleRejected=1 cancelled=1 size=%dx%d"),
                Image->Size.X,Image->Size.Y);
        }
        Digest.GetBytes()[0]^=1;
        if (FFieldPrint::ReadDetails(Leaf,Digest,Bytes)) return;
        auto Copy=Parsed->ImageOnlyCopy(Album);
        if (Copy.Num()>0)
            UE_LOG(LogTemp,Display,TEXT("FIELD_JOURNAL reopened=1 matched=1 staleRejected=1 exportPixelsVerified=1 bytes=%lld"),Copy.Num());
    });
}
}
#endif
