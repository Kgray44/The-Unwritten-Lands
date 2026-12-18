#include "WayfinderMenu.h"
#include "../Equipment/FieldCamera.h"
#include "Async/Async.h"
#include "GameFramework/Character.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/Text/STextBlock.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace WayfinderPrints
{
static constexpr int MaxEntries=8192;
static FString Folder(const UWayfinderPreferences* Player)
{
    return Player->Directory()/TEXT("Photographs-v1");
}

static bool Numeric(const FString& File)
{
    if (!File.StartsWith(TEXT("ScreenShot")) || !File.EndsWith(TEXT(".png")) ||
        File.Len()<15 || File.Len()>26) return false;
    for (int32 I=10; I<File.Len()-4; ++I)
        if (File[I]<'0' || File[I]>'9') return false;
    return true;
}

static bool Read(const FString& Path,TArray<uint8>& Bytes,int64 Limit)
{
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path));
    if (!Reader || Reader->TotalSize()<1 || Reader->TotalSize()>Limit) return false;
    Bytes.SetNumUninitialized(int32(Reader->TotalSize()));
    Reader->Serialize(Bytes.GetData(),Bytes.Num());
    return !Reader->IsError();
}

static bool Write(const FString& Path,TConstArrayView64<uint8> Bytes,bool Replace=false)
{
    auto& Files=IFileManager::Get();
    if (Bytes.IsEmpty() || !Files.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    const FString Temp=Path+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".part");
    if (FFileHelper::SaveArrayToFile(Bytes,*Temp))
    {
#if PLATFORM_WINDOWS
        // Both paths are in the same private directory. Generic Move with
        // replacement first deletes the destination, even if rename fails.
        const FString From=Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
        const FString To=Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
        if (::MoveFileExW(*From,*To,Replace ? MOVEFILE_REPLACE_EXISTING : 0)) return true;
#else
        if (Files.Move(*Path,*Temp,Replace,false,false,true)) return true;
#endif
    }
    Files.Delete(*Temp);
    return false;
}

// No world, time or private caption in an exported image. A legacy screenshot
// must match the same bounded PNG that was decoded for this selection.
static TArray64<uint8> Copy(const FString& Base,const FString& File,const FBlake3Hash& Hash,
    const TOptional<FFieldPrint>& Print)
{
    if (Print) return Print->ImageOnlyCopy(Base);
    TArray<uint8> Data;
    if (!Read(Base/File,Data,32*1024*1024) || FBlake3::HashBuffer(Data.GetData(),Data.Num())!=Hash) return {};
    TArray64<uint8> Output;
    FImage Input, Check;
    if (!FImageUtils::DecompressImage(Data.GetData(),Data.Num(),Input) ||
        !FImageUtils::CompressImage(Output,TEXT("png"),Input) || Output.IsEmpty() || Output.Num()>32*1024*1024 ||
        !FImageUtils::DecompressImage(Output.GetData(),Output.Num(),Check) ||
        Check.SizeX!=Input.SizeX || Check.SizeY!=Input.SizeY || Check.Format!=Input.Format || Check.RawData!=Input.RawData)
        return {};
    return Output;
}

static FString Group(int32 Index)
{
    const TCHAR* Labels[]={TEXT("Unfiled"),TEXT("Landscapes"),TEXT("Wild weather"),TEXT("Portraits")};
    return Labels[Index];
}
}

void AWayfinderHUD::WatchPrints()
{
    if (!Session || !Session->PC.IsValid() || !Session->Preferences.IsValid() || !AHorizonController::FieldTrial()) return;
    auto* Walker=Session->PC->GetCharacter();
    if (!Walker || WatchedCamera.IsValid()) return;
    auto* Camera=Walker->FindComponentByClass<UFieldCamera>();
    if (!Camera) return;
    WatchedCamera=Camera;
    Camera->OnFieldPrint.AddUObject(this,&AWayfinderHUD::RememberPrint);
}

void AWayfinderHUD::RememberPrint(const FFieldPrint& Print)
{
    if (!Session || !Session->Preferences.IsValid() || !WayfinderPrints::Numeric(Print.Filename)) return;
    auto Data=Print.PackDetails();
    if (Data.IsEmpty()) return;
    const FString File=WayfinderPrints::Folder(Session->Preferences.Get())/(Print.Filename+TEXT(".")+LexToString(Print.ImageHash)+TEXT(".lens"));
    Async(EAsyncExecution::ThreadPool,[File,Data=MoveTemp(Data)]{
        if (!IFileManager::Get().FileExists(*File) && !WayfinderPrints::Write(File,Data))
            UE_LOG(LogTemp,Warning,TEXT("Wayfinder could not store private lens information."));
    });
}

struct FWayfinderArchive
{
    struct FTag
    {
        FString Hash;
        int64 Ticks=0;
        int32 Group=0;
        bool Star=false;
    };
    TMap<FString,FTag> Tags;
    struct FEntry
    {
        FString Name;
        FDateTime Modified;
    };
    TArray<FEntry> Photos;
    TArray<int32> Visible;
    int32 LastFilter=INDEX_NONE;
    FString File;
    TOptional<FFieldPrint> Print;
    FBlake3Hash Hash{};
    FString Caption;
    bool Writable=false;
    bool Busy=false;

    bool Limited=false;
    void Scan(const FString& Base,const std::atomic<bool>& Stop)
    {
        // Gather dates with the directory listing once per Journal visit.
        // Opening a print still rechecks its file and hash before use.
        Photos.Reset();
        const auto Sort=[this]{
            Photos.Sort([](const FEntry& A,const FEntry& B){
                if (A.Modified!=B.Modified) return A.Modified>B.Modified;
                return A.Name.Len()==B.Name.Len() ? A.Name>B.Name : A.Name.Len()>B.Name.Len();
            });
            if (Photos.Num()>32768)
            {
                Photos.SetNum(32768,EAllowShrinking::No);
                Limited=true;
            }
        };
        IFileManager::Get().IterateDirectoryStat(*Base,[&](const TCHAR* Path,const FFileStatData& Info){
            if (Stop.load()) return false;
            if (!Info.bIsDirectory && Info.bIsValid)
            {
                FString Name=FPaths::GetCleanFilename(Path);
                if (WayfinderPrints::Numeric(Name)) Photos.Add(FEntry{MoveTemp(Name),Info.ModificationTime});
                if (Photos.Num()>=65536) Sort();
            }
            return true;
        });
        if (!Stop.load()) Sort();
        LastFilter=INDEX_NONE;
    }

    const TArray<int32>& Filter(int32 Group)
    {
        if (Group==LastFilter) return Visible;
        Visible.Reset();
        for (int32 I=0;I<Photos.Num();++I)
        {
            const auto& Item=Photos[I];
            if (Group)
            {
                const auto* Tag=Tags.Find(Item.Name);
                if (!Tag || Tag->Ticks!=Item.Modified.GetTicks() || (Group==1 ? !Tag->Star : Tag->Group!=Group-1)) continue;
            }
            Visible.Add(I);
        }
        LastFilter=Group;
        return Visible;
    }

    bool Load(const FString& Path)
    {
        File=Path/TEXT("albums.txt");
        if (!IFileManager::Get().FileExists(*File)) return true;
        TArray<uint8> Bytes;
        if (!WayfinderPrints::Read(File,Bytes,1024*1024)) return false;
        FString Text;
        FFileHelper::BufferToString(Text,Bytes.GetData(),Bytes.Num());
        TArray<FString> Lines;
        Text.ParseIntoArrayLines(Lines);
        if (Lines.IsEmpty() || Lines[0]!=TEXT("Albums 1") || Lines.Num()>WayfinderPrints::MaxEntries+1) return false;
        for (int32 I=1;I<Lines.Num();++I)
        {
            TArray<FString> Parts;
            Lines[I].ParseIntoArray(Parts,TEXT("|"),false);
            if (Parts.Num()!=5 || !WayfinderPrints::Numeric(Parts[0]) || Tags.Contains(Parts[0]) ||
                Parts[1].Len()!=64 || Parts[3].Len()!=1 || Parts[3][0]<'0' || Parts[3][0]>'3' ||
                (Parts[4]!=TEXT("0") && Parts[4]!=TEXT("1"))) return false;
            for (TCHAR C : Parts[1]) if (!FChar::IsHexDigit(C)) return false;
            int64 Ticks=0;
            if (!LexTryParseString(Ticks,*Parts[2]) || Ticks<=0 || LexToString(Ticks)!=Parts[2]) return false;
            Tags.Add(Parts[0],FTag{Parts[1],Ticks,Parts[3][0]-'0',Parts[4]==TEXT("1")});
        }
        return true;
    }

    FTag Find(const FString& Name,int64 Ticks,bool Selected) const
    {
        const FTag* Tag=Tags.Find(Name);
        if (Tag && (Selected ? Tag->Hash==LexToString(Hash) : Tag->Ticks==Ticks)) return *Tag;
        return {};
    }

    bool Save(const FString& Name,FTag Tag)
    {
        if (!Writable) return false;
        const auto Old=Tags.FindRef(Name);
        Tag.Ticks=IFileManager::Get().GetTimeStamp(*(FPaths::ScreenShotDir()/Name)).GetTicks();
        Tag.Hash=LexToString(Hash);
        if (Tag.Ticks<=0 || (!Tags.Contains(Name) && Tags.Num()>=WayfinderPrints::MaxEntries)) return false;
        if (Tag.Star || Tag.Group) Tags.Add(Name,Tag);
        else Tags.Remove(Name);
        FString Body=TEXT("Albums 1\n");
        for (const auto& Pair : Tags)
        {
            const auto& Entry=Pair.Value;
            Body+=FString::Printf(TEXT("%s|%s|%lld|%d|%d\n"),*Pair.Key,*Entry.Hash,Entry.Ticks,Entry.Group,int(Entry.Star));
        }
        const FTCHARToUTF8 Utf8(*Body);
        if (WayfinderPrints::Write(File,MakeArrayView(reinterpret_cast<const uint8*>(Utf8.Get()),Utf8.Length()),true))
        {
            LastFilter=INDEX_NONE;
            return true;
        }
        if (Old.Hash.IsEmpty()) Tags.Remove(Name);
        else Tags.Add(Name,Old);
        return false;
    }
};

bool SWayfinderMenu::ReadPrintInfo(TConstArrayView<uint8> Bytes, bool RequireMatch)
{
    auto& Book=*Archive;
#if WITH_EDITOR
    const double HashBegin=FPlatformTime::Seconds();
#endif
    const auto Digest=FBlake3::HashBuffer(Bytes.GetData(),Bytes.Num());
    if (RequireMatch && Digest!=Book.Hash) return false;
    Book.Hash=Digest;
#if WITH_EDITOR
    const double HashSeconds=FPlatformTime::Seconds()-HashBegin;
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderPhotoTiming")))
        UE_LOG(LogTemp,Display,TEXT("WAYFINDER PHOTO hashMs=%.3f"),HashSeconds*1000.);
#endif
    Book.Print.Reset();
    Book.Caption=SelectedPrint;
    if (auto* Walker=Session->PC->GetCharacter())
        if (const auto* Camera=Walker->FindComponentByClass<UFieldCamera>())
            Book.Print=Camera->MatchPrint(SelectedPrint,Book.Hash);
    if (!Book.Print)
    {
        TArray<uint8> Packed;
        const FString File=WayfinderPrints::Folder(Session->Preferences.Get())/(SelectedPrint+TEXT(".")+LexToString(Book.Hash)+TEXT(".lens"));
        if (WayfinderPrints::Read(File,Packed,512))
            Book.Print=FFieldPrint::ReadDetails(SelectedPrint,Book.Hash,Packed);
    }
    if (Book.Print) Book.Caption=Book.Print->JournalCaption(SelectedPrint,Book.Hash);
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderWalk")))
        UE_LOG(LogTemp,Display,TEXT("WAYFINDER LENS verified=%d"),int(Book.Print.IsSet() && !Book.Caption.IsEmpty()));
#endif
    return true;
}

void SWayfinderMenu::ExportPrint()
{
    if (Archive->Busy || !PrintImage) return;
    Archive->Busy=true;
    PrintStatus=TEXT("Preparing a clean copy…");
    Show(Page,Focus);
    const FString Base=FPaths::ScreenShotDir();
    const FString Name=SelectedPrint;
    const FString Leaf=FPaths::GetBaseFilename(Name)+TEXT("-")+FGuid::NewGuid().ToString().Left(8)+TEXT(".png");
    const FString Dest=Base/TEXT("Exports")/Leaf;
    TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
    Async(EAsyncExecution::ThreadPool,[Base,Name,Dest,Leaf,Weak,Hash=Archive->Hash,Print=Archive->Print]{
        const auto Bytes=WayfinderPrints::Copy(Base,Name,Hash,Print);
        const bool Saved=WayfinderPrints::Write(Dest,Bytes);
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderPhotoTiming")))
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER PHOTO exportSaved=%d"),int(Saved));
#endif
        AsyncTask(ENamedThreads::GameThread,[Weak,Name,Leaf,Saved]{
            const auto Menu=Weak.Pin();
            if (!Menu) return;
            Menu->Archive->Busy=false;
            if (Menu->Page!=EFieldPage::Print || !Menu->PrintImage || Menu->SelectedPrint!=Name || !Menu->Session->HUD.IsValid()) return;
            Menu->PrintStatus=Saved ? TEXT("Saved in Screenshots / Exports\n")+Leaf
                : FString(TEXT("Could not verify or write a copy. The original is unchanged."));
            Menu->Description->SetText(FText::FromString(Menu->PrintStatus));
        });
    });
}

void SWayfinderMenu::Album()
{
    using namespace WayfinderPrints;
    const FString Base=FPaths::ScreenShotDir();
    if (Page==EFieldPage::Album && (ScanPhotographs || !Archive))
    {
        Kicker=TEXT("JOURNAL     /     PHOTOGRAPHS");
        Title=TEXT("Photographs");
        Detail=TEXT("Opening your collection…");
        Add(TEXT("Back"),[this]{ Back(); });
        const FString Local=Folder(Session->Preferences.Get());
        ReadCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
        const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
        Async(EAsyncExecution::ThreadPool,[Weak,Base,Local,Stop=ReadCancel,Version=Generation]{
            if (Stop->load()) return;
            auto Result=MakeShared<FWayfinderArchive>();
            Result->Writable=Result->Load(Local);
            if (!Result->Writable) Result->Tags.Reset();
            Result->Scan(Base,*Stop);
            if (Stop->load()) return;
            AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Version,Result]{
                auto Menu=Weak.Pin();
                if (!Menu || Stop->load() || Menu->Generation!=Version || Menu->Page!=EFieldPage::Album ||
                    !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen()) return;
                Menu->ReadCancel.Reset();
                Menu->ScanPhotographs=false;
                Result->Busy=Menu->Archive && Menu->Archive->Busy;
                Menu->Archive=Result;
#if WITH_EDITOR
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER collection ready count=%d limited=%d"),Result->Photos.Num(),int(Result->Limited));
#endif
                Menu->Show(EFieldPage::Album);
            });
        });
        return;
    }
    auto& Book=*Archive;
    Kicker=TEXT("JOURNAL     /     PHOTOGRAPHS");
    Title=TEXT("Photographs");
    if (Page==EFieldPage::Print)
    {
        Detail=TEXT("This photograph is unavailable or has changed. Return to the album to open it again.");
        if (PrintImage)
        {
            const auto Filing=Book.Find(SelectedPrint,0,true);
            Title=Filing.Star ? TEXT("Favorite") : TEXT("Photograph");
            // The note caption stays compact and portable. Keep the file,
            // lens settings and framing on distinct lines in the viewer.
            Detail=SelectedPrint+TEXT("    ·    ")+PrintSize;
            if (Book.Print && !Book.Caption.IsEmpty())
            {
                const auto& Shot=Book.Print.GetValue();
                const auto& Lens=Shot.Lens;
                Detail+=FString::Printf(TEXT("\n%.0f mm    f/%.1f    %.2f m    %+.1f EV"),
                    Lens.Mm,Lens.FStop,Lens.FocusCm*.01,Lens.Bias);
                if (Lens.Kelvin) Detail+=FString::Printf(TEXT("    %d K"),Lens.Kelvin);
                Detail+=FString::Printf(TEXT("\n%.0f° field of view    ·    %03d° bearing"),
                    Shot.HorizontalFov,int32(FMath::RoundToInt(FRotator::ClampAxis(Shot.Rotation.Yaw))%360));
                if (Shot.IntegratedSamples>1 && Shot.IntegratedSeconds>0.)
                    Detail+=FString::Printf(TEXT("    ·    %.1f s blend"),Shot.IntegratedSeconds);
            }
            Add(TEXT("Write about this"),[this]{
                DraftNote=Archive->Caption+TEXT("   ·   ");
                NoteError.Reset();
                Show(EFieldPage::Write);
                Choose(0);
            });
            if (Book.Writable)
            {
                auto Save=[this](FWayfinderArchive::FTag Next){
                    PrintStatus=Archive->Save(SelectedPrint,Next) ? FString() : FString(TEXT("Could not save this change."));
                    Show(Page,Focus);
                };
                Add(Filing.Star ? TEXT("Remove from favorites") : TEXT("Add to favorites"),[Save,Filing]{
                    auto Next=Filing; Next.Star=!Next.Star; Save(Next);
                });
                Choice(TEXT("Album"),[Save,Filing](int32 D){
                    auto Next=Filing; Next.Group=(Next.Group+D+4)%4; Save(Next);
                },Group(Filing.Group));
            }
            else Detail=TEXT("Album index unavailable. The original file has been preserved.");
            Add(TEXT("Export image only"),[this]{ ExportPrint(); },TEXT("PNG"));
            if (!PrintStatus.IsEmpty()) Detail=PrintStatus;
        }
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    const auto& Entries=Book.Filter(AlbumFilter);
    if (PrintOffset>=Entries.Num()) PrintOffset=0;
    Detail=Entries.IsEmpty() ? (AlbumFilter ? TEXT("No photographs here yet. Choose All photographs to file a print.")
        : TEXT("Take a photograph through the lens to begin your collection."))
        : FString::Printf(TEXT("%d local %s   ·   Newest first, in UTC."),Entries.Num(),Entries.Num()==1 ? TEXT("photograph") : TEXT("photographs"));
    if (Book.Limited) Detail=TEXT("Browsing the newest 32,768 photographs. Older files remain on disk.");
    if (!Book.Writable) Detail=TEXT("Album index unavailable. You can still view your photographs.");
    for (int32 I=PrintOffset;I<FMath::Min(Entries.Num(),PrintOffset+5);++I)
    {
        const auto& Entry=Book.Photos[Entries[I]];
        const FString Name=Entry.Name;
        const auto Date=Entry.Modified;
        const auto Filing=Book.Find(Name,Date.GetTicks(),false);
        Add(Date.ToString(TEXT("%Y-%m-%d     %H:%M:%S")),[this,Name]{
            SelectedPrint=Name;
            PrintStatus.Reset();
            LoadPrint();
            Show(EFieldPage::Print);
        },(Filing.Star ? FString(TEXT("★   ")) : FString())+(Filing.Group ? Group(Filing.Group) : FString()));
    }
    if (Book.Writable)
        Choice(TEXT("Collection"),[this](int32 D){
            AlbumFilter=(AlbumFilter+D+5)%5;
            PrintOffset=0;
            Show(Page);
            FocusRow(Rows.IndexOfByPredicate([](const FFieldRow& Row){return !!Row.Change;}));
        },AlbumFilter==0 ? FString(TEXT("All photographs")) : AlbumFilter==1 ? FString(TEXT("Favorites")) : Group(AlbumFilter-1));
    if (PrintOffset) Add(TEXT("Newer photographs"),[this]{ PrintOffset-=5; Show(Page); });
    if (PrintOffset+5<Entries.Num()) Add(TEXT("Older photographs"),[this]{ PrintOffset+=5; Show(Page); });
    Add(TEXT("Back"),[this]{ Back(); });
}
