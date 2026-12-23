#include "WayfinderMenu.h"
#include "WayfinderII/ContactSheet.h"
#include "../Equipment/FieldCamera.h"
#include "Async/Async.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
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

using FOrigin=WayfinderII::PrintOrigin<TWeakObjectPtr<AHorizonController>,TWeakObjectPtr<UWorld>,FGuid,FString>;
static TOptional<FOrigin> Origin(const FWayfinderSession& Player)
{
    if (!Player.PC.IsValid() || !Player.PC->IsLocalController() || !Player.HUD.IsValid() ||
        !Player.HUD->IsFieldMenuOpen() || !Player.Preferences.IsValid() ||
        Player.HUD->GetOwningPlayerController()!=Player.PC.Get()) return {};
    const auto* Island=Player.Island();
    if (!Island || !Island->WorldId.IsValid() || !Island->Ready) return {};
    return FOrigin{Player.PC,Player.PC->GetWorld(),Island->WorldId,
        Folder(Player.Preferences.Get()),FPaths::ScreenShotDir()};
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
    WayfinderPrints::FOrigin Owner;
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

void SWayfinderMenu::ReadPrintInfo(const FBlake3Hash& Hash,const TArray<uint8>& Packed)
{
    auto& Book=*Archive;
    Book.Hash=Hash;
    Book.Print.Reset();
    Book.Caption=SelectedPrint;
    if (auto* Walker=Session->PC->GetCharacter())
        if (const auto* Camera=Walker->FindComponentByClass<UFieldCamera>())
            Book.Print=Camera->MatchPrint(SelectedPrint,Book.Hash);
    if (!Book.Print && !Packed.IsEmpty())
        Book.Print=FFieldPrint::ReadDetails(SelectedPrint,Book.Hash,Packed);
    if (Book.Print) Book.Caption=Book.Print->JournalCaption(SelectedPrint,Book.Hash);
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderWalk")))
        UE_LOG(LogTemp,Display,TEXT("WAYFINDER LENS verified=%d"),int(Book.Print.IsSet() && !Book.Caption.IsEmpty()));
#endif
}

void SWayfinderMenu::LoadPrint(int32 Preferred)
{
    const auto Current=WayfinderPrints::Origin(*Session);
    if (!Archive || !Current || !Archive->Owner.Matches(*Current) || !WayfinderPrints::Numeric(SelectedPrint))
    {
        Show(EFieldPage::Journal,JournalRow);
        return;
    }
    PrintImage.Reset();
    PrintSize.Reset();
    Archive->Print.Reset();
    Archive->Caption.Reset();
    Archive->Hash={};
    OpeningPrint=true;
    Show(EFieldPage::Print);
    auto Stop=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    ReadCancel=Stop;
    const auto Busy=Session->Decoding;
    const auto Weak=SharedThis(this).ToWeakPtr();
    const auto Expiry=FPlatformTime::Seconds()+15.;
    // A cancelled previous page may still be finishing its current PNG.
    // Keep Back available, and never allow two decoded originals in flight.
    RegisterActiveTimer(.04f,FWidgetActiveTimerDelegate::CreateLambda(
        [Weak,Stop,Busy,Preferred,Version=Generation,Name=SelectedPrint,Date=PrintModified,
            Owner=*Current,Expiry,Started=false](double,float) mutable {
        auto Menu=Weak.Pin();
        if (!Menu || Stop->load() || Menu->Generation!=Version || Menu->ReadCancel!=Stop)
            return EActiveTimerReturnType::Stop;
        if (Started && FPlatformTime::Seconds()<Expiry) return EActiveTimerReturnType::Continue;
        const auto Active=WayfinderPrints::Origin(*Menu->Session);
        if (!Active || !Owner.Matches(*Active) || Menu->SelectedPrint!=Name)
        {
            Menu->Show(EFieldPage::Journal,Menu->JournalRow);
            return EActiveTimerReturnType::Stop;
        }
        if (FPlatformTime::Seconds()>=Expiry)
        {
            UE_LOG(LogTemp,Warning,TEXT("WAYFINDER photograph request timed out"));
            Menu->OpeningPrint=false;
            Menu->Show(EFieldPage::Print);
            return EActiveTimerReturnType::Stop;
        }
        if (Busy->exchange(true)) return EActiveTimerReturnType::Continue;
        Started=true;
        Async(EAsyncExecution::ThreadPool,[Weak,Stop,Busy,Preferred,Version,Name,Date,Owner,Expiry]{
            const auto File=Owner.Collection/Name;
            FBlake3Hash Hash{};
            TArray<uint8> Lens;
            TOptional<FieldAtlas::FFrame> Photo;
            if (!Stop->load() && IFileManager::Get().GetTimeStamp(*File)==Date)
                Photo=WayfinderII::DecodePhoto(File,*Stop,&Hash);
            if (Photo && !Stop->load())
            {
                const auto Details=Owner.Profile/(Name+TEXT(".")+LexToString(Hash)+TEXT(".lens"));
                if (!WayfinderPrints::Read(Details,Lens,512)) Lens.Reset();
            }
            if (Stop->load()) { Busy->store(false); return; }
            AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Busy,Preferred,Version,Name,Date,Owner,Expiry,
                File,Hash,Photo=MoveTemp(Photo),Lens=MoveTemp(Lens)]{
                auto Target=Weak.Pin();
#if WITH_EDITOR
                // Deliver a second real Slate input at the worker handoff.
                // The same checks below must reject this completed stale image.
                if (Target && Photo && !Stop->load() && Target->Generation==Version && Target->ReviewBeforeUpload)
                {
                    auto Interrupt=MoveTemp(Target->ReviewBeforeUpload);
                    Interrupt(*Target);
                }
#endif
                Busy->store(false);
                if (!Target || Stop->load() || Target->Generation!=Version || Target->ReadCancel!=Stop ||
                    Target->Page!=EFieldPage::Print || !Target->OpeningPrint) return;
                const auto ActiveNow=WayfinderPrints::Origin(*Target->Session);
                if (!ActiveNow || !Owner.Matches(*ActiveNow) || !Target->Archive ||
                    !Target->Archive->Owner.Matches(Owner) || Target->SelectedPrint!=Name)
                {
                    Target->Show(EFieldPage::Journal,Target->JournalRow);
                    return;
                }
                Target->OpeningPrint=false;
                if (Photo && FPlatformTime::Seconds()<Expiry &&
                    IFileManager::Get().GetTimeStamp(*File)==Date && Target->PrintModified==Date)
                {
                    Target->PrintImage=WayfinderII::ContactImage(*Photo);
                    if (Target->PrintImage)
                    {
#if WITH_EDITOR
                        Target->ReviewUploadedName=Name;
                        Target->ReviewUploadedSize=Photo->Size;
#endif
                        Target->ReadPrintInfo(Hash,Lens);
                        Target->PrintSize=FString::Printf(TEXT("%d \u00d7 %d"),Photo->Size.X,Photo->Size.Y);
                    }
                }
                Target->Show(EFieldPage::Print,Preferred);
            });
        });
        return EActiveTimerReturnType::Continue;
    }));
}

void SWayfinderMenu::ExportPrint()
{
    const auto Owner=WayfinderPrints::Origin(*Session);
    if (!Owner || !Archive || Archive->Busy || !PrintImage || !Archive->Owner.Matches(*Owner)) return;
    const auto DecodeSlot=Session->Decoding;
    if (DecodeSlot->exchange(true)) return;
    Archive->Busy=true;
    PrintStatus=TEXT("Preparing a clean copy…");
    Show(Page,Focus);
    const FString Base=FPaths::ScreenShotDir();
    const FString Name=SelectedPrint;
    const FString Leaf=FPaths::GetBaseFilename(Name)+TEXT("-")+FGuid::NewGuid().ToString().Left(8)+TEXT(".png");
    const FString Dest=Base/TEXT("Exports")/Leaf;
    TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
    Async(EAsyncExecution::ThreadPool,[Base,Name,Dest,Leaf,Weak,DecodeSlot,Hash=Archive->Hash,Print=Archive->Print,Version=Generation]{
        const auto Bytes=WayfinderPrints::Copy(Base,Name,Hash,Print);
        const bool Saved=WayfinderPrints::Write(Dest,Bytes);
        AsyncTask(ENamedThreads::GameThread,[Weak,Name,Leaf,Saved,Version,DecodeSlot]{
            DecodeSlot->store(false);
            const auto Menu=Weak.Pin();
            if (!Menu || !Menu->Archive) return;
            Menu->Archive->Busy=false;
            const auto Current=WayfinderPrints::Origin(*Menu->Session);
            if (!Current || !Menu->Archive->Owner.Matches(*Current) || Menu->Generation!=Version ||
                Menu->Page!=EFieldPage::Print || Menu->SelectedPrint!=Name) return;
            Menu->PrintStatus=Saved ? TEXT("Saved in Screenshots / Exports\n")+Leaf
                : FString(TEXT("Could not verify or write a copy. The original is unchanged."));
            Menu->Description->SetText(FText::FromString(Menu->PrintStatus));
        });
    });
}

void SWayfinderMenu::Album()
{
    using namespace WayfinderPrints;
    const auto Owner=WayfinderPrints::Origin(*Session);
    if (!Owner || (Archive && !ScanPhotographs && !Archive->Owner.Matches(*Owner)))
    {
        PrintImage.Reset();
        OpeningPrint=false;
        ScanPhotographs=true;
        Title=TEXT("Photographs");
        Detail=TEXT("The collection changed. Return to your journal to open it again.");
        Add(TEXT("Back"),[this]{ Show(EFieldPage::Journal,JournalRow); });
        return;
    }
    const FString Base=Owner->Collection;
    if (Page==EFieldPage::Album && (ScanPhotographs || !Archive))
    {
        Kicker=TEXT("JOURNAL     /     PHOTOGRAPHS");
        Title=TEXT("Photographs");
        Detail=TEXT("Opening your collection…");
        Add(TEXT("Back"),[this]{ Back(); });
        const FString Local=Owner->Profile;
        ReadCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
        const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
        Async(EAsyncExecution::ThreadPool,[Weak,Base,Local,OriginAtOpen=*Owner,Stop=ReadCancel,Version=Generation]{
            if (Stop->load()) return;
            auto Result=MakeShared<FWayfinderArchive>();
            Result->Owner=OriginAtOpen;
            Result->Writable=Result->Load(Local);
            if (!Result->Writable) Result->Tags.Reset();
            Result->Scan(Base,*Stop);
            if (Stop->load()) return;
            AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Version,Result]{
                auto Menu=Weak.Pin();
                if (!Menu || Stop->load() || Menu->Generation!=Version || Menu->Page!=EFieldPage::Album ||
                    !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen()) return;
                const auto Live=WayfinderPrints::Origin(*Menu->Session);
                if (!Live || !Result->Owner.Matches(*Live)) { Menu->Back(); return; }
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
        if (OpeningPrint)
        {
            Detail=TEXT("Opening photograph...");
            Add(TEXT("Back"),[this]{ Back(); });
            return;
        }
        Detail=TEXT("Preview unavailable. The original file is unchanged.");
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
                if (Shot.Sighting.IsSet() && Shot.Sighting->Valid())
                    Title+=TEXT("  /  ")+Shot.Sighting->Species();
                Detail+=FString::Printf(TEXT("\n%.0f mm    f/%.1f    %.2f m    %+.1f EV"),
                    Lens.Mm,Lens.FStop,Lens.FocusCm*.01,Lens.Bias);
                if (Lens.Kelvin) Detail+=FString::Printf(TEXT("    %d K"),Lens.Kelvin);
                Detail+=FString::Printf(TEXT("\n%.0f° field of view    ·    %03d° bearing"),
                    Shot.HorizontalFov,int32(FMath::RoundToInt(FRotator::ClampAxis(Shot.Rotation.Yaw))%360));
                if (Shot.IntegratedSamples>1 && Shot.IntegratedSeconds>0.)
                    Detail+=FString::Printf(TEXT("    ·    %.1f s blend"),Shot.IntegratedSeconds);
            }
            Add(TEXT("Write about this"),[this]{
                const auto Current=WayfinderPrints::Origin(*Session);
                if (!Current || !Archive->Owner.Matches(*Current)) { Show(EFieldPage::Journal,JournalRow); return; }
                DraftNote=Archive->Caption+TEXT("   ·   ");
                NoteError.Reset();
                Show(EFieldPage::Write);
                Choose(0);
            });
            if (Book.Writable)
            {
                auto Save=[this](FWayfinderArchive::FTag Next){
                    const auto Current=WayfinderPrints::Origin(*Session);
                    if (!Current || !Archive->Owner.Matches(*Current)) { Show(EFieldPage::Journal,JournalRow); return; }
                    PrintStatus=IFileManager::Get().GetTimeStamp(*(Current->Collection/SelectedPrint))==PrintModified &&
                        Archive->Save(SelectedPrint,Next) ? FString() : FString(TEXT("Could not save this change."));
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
    BrowseCount=Entries.Num();
    if (PrintOffset>=BrowseCount) PrintOffset=BrowseCount ? ((BrowseCount-1)/5)*5 : 0;
    Detail=Entries.IsEmpty() ? (AlbumFilter ? TEXT("No photographs here yet. Choose All photographs to file a print.")
        : TEXT("Take a photograph through the lens to begin your collection."))
        : FString::Printf(TEXT("%d local %s   ·   Newest first, in UTC."),Entries.Num(),Entries.Num()==1 ? TEXT("photograph") : TEXT("photographs"));
    if (Book.Limited) Detail=TEXT("Browsing the newest 32,768 photographs. Older files remain on disk.");
    if (!Book.Writable) Detail=TEXT("Album index unavailable. You can still view your photographs.");
    TArray<FString> Leaves;
    for (int32 I=PrintOffset;I<FMath::Min(Entries.Num(),PrintOffset+5);++I)
    {
        const auto& Entry=Book.Photos[Entries[I]];
        const FString Name=Entry.Name;
        Leaves.Add(Name);
        const auto Date=Entry.Modified;
        const auto Filing=Book.Find(Name,Date.GetTicks(),false);
        Add(Date.ToString(TEXT("%Y-%m-%d     %H:%M:%S")),[this,Name,Date]{
            const auto Current=WayfinderPrints::Origin(*Session);
            if (!Current || !Archive || !Archive->Owner.Matches(*Current)) { Back(); return; }
            SelectedPrint=Name;
            PrintModified=Date;
            PrintStatus.Reset();
            LoadPrint();
        },(Filing.Star ? FString(TEXT("★   ")) : FString())+(Filing.Group ? Group(Filing.Group) : FString()));
    }
    if (!Leaves.IsEmpty()) ContactSheet(MoveTemp(Leaves));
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

void SWayfinderMenu::ContactSheet(TArray<FString> Leaves)
{
    if (Leaves.IsEmpty() || Leaves.Num()>5 || FParse::Param(FCommandLine::Get(),TEXT("LegacyAlbum"))) return;
    const auto Ink=WayfinderII::FFieldInk(*Session);
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    const auto Version=Generation;
    TArray<TWeakPtr<SBox>> Targets;
    // The folio is 640 x 660. Give one or two prints a full landscape
    // row each. Keep later pages in reading order with a compact last row.
    const int Count=Leaves.Num();
    const int Columns=Count<=2 ? 1 : 2;
    const float SheetWidth=Count==2 ? 462.f : 640.f;
    const float SheetHeight=Count==1 ? 446.f : Count==2 || Count==5 ? 660.f : 492.f;
    auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(7));
    for (int I=0;I<Leaves.Num();++I)
    {
        TSharedPtr<SBox> Target;
        Grid->AddSlot(I%Columns,I/Columns)
        [ SNew(SButton).IsFocusable(false).ButtonStyle(Flat).ContentPadding(0)
            .OnHovered_Lambda([this,I,Version]{ if (Generation==Version) FocusRow(I); })
            .OnClicked_Lambda([this,I,Version]{ if (Generation==Version) Choose(I); return FReply::Handled(); })
            [ SNew(SBorder).BorderImage(White).Padding(3)
                .BorderBackgroundColor_Lambda([this,I,Ink]{ return Focus==I ? Ink.Brass : Ink.Deep; })
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot()
                    [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep).Padding(0)
                        [ SAssignNew(Target,SBox).WidthOverride(282).HeightOverride(149) ] ]
                    +SVerticalBox::Slot().AutoHeight()
                    [ SNew(SBorder).BorderImage(White).Padding(7)
                        .BorderBackgroundColor_Lambda([this,I,Ink]{ return Focus==I ? Ink.Brass : Ink.Deep; })
                        [ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(12.f*Ink.Scale)))
                            .ColorAndOpacity_Lambda([this,I,Ink]{ return FSlateColor(Focus==I ? Ink.Deep : Ink.Ivory); })
                            .Text(FText::FromString(Rows[I].Label)) ] ]
                ] ] ];
        Targets.Add(Target);
    }
    Folio=SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
        [ SNew(SBox).WidthOverride(SheetWidth).HeightOverride(SheetHeight)[ Grid ] ];
    auto Stop=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    ReadCancel=Stop;
    const auto Busy=Session->Decoding;
    const auto Weak=SharedThis(this).ToWeakPtr();
    const auto Folder=FPaths::ScreenShotDir();
    const auto Local=WayfinderPrints::Folder(Session->Preferences.Get());
    // Delay a page turn until the cancelled page finishes its current PNG.
    RegisterActiveTimer(.08f,FWidgetActiveTimerDelegate::CreateLambda(
        [Weak,Busy,Stop,Version,Local,Leaves=MoveTemp(Leaves),Targets=MoveTemp(Targets),Folder](double,float){
        if (Stop->load() || !Weak.IsValid()) return EActiveTimerReturnType::Stop;
        if (Busy->exchange(true)) return EActiveTimerReturnType::Continue;
        Async(EAsyncExecution::ThreadPool,[Weak,Busy,Stop,Version,Local,Leaves,Targets,Folder]{
            for (int I=0;I<Leaves.Num() && !Stop->load();++I)
            {
                const auto& Leaf=Leaves[I];
                if (!WayfinderPrints::Numeric(Leaf)) continue;
                auto Image=WayfinderII::DecodePhoto(Folder/Leaf,*Stop);
                if (Stop->load()) break;
                AsyncTask(ENamedThreads::GameThread,[Weak,Version,Stop,Local,Dest=Targets[I],Image=MoveTemp(Image)]{
                    auto Menu=Weak.Pin();
                    auto Box=Dest.Pin();
                    if (!Menu || !Box || Stop->load() || Menu->Generation!=Version || Menu->Page!=EFieldPage::Album ||
                        !Menu->Session->Preferences.IsValid() || WayfinderPrints::Folder(Menu->Session->Preferences.Get())!=Local ||
                        !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen()) return;
                    const auto Current=WayfinderPrints::Origin(*Menu->Session);
                    if (!Current || !Menu->Archive || !Menu->Archive->Owner.Matches(*Current)) return;
                    const auto Photo=Image ? WayfinderII::ContactImage(*Image) : TSharedPtr<SWidget>();
                    if (Photo) Box->SetContent(Photo.ToSharedRef());
                    else Box->SetContent(SNew(STextBlock).Text(FText::FromString(TEXT("Preview unavailable"))));
                });
            }
            Busy->store(false);
            AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Version]{
                auto Menu=Weak.Pin();
                if (Menu && Menu->Generation==Version && Menu->ReadCancel==Stop) Menu->ReadCancel.Reset();
            });
        });
        return EActiveTimerReturnType::Stop;
    }));
}

#if __has_include("../Exploration/JourneyMap.h")
#include "WayfinderII/SurveyPrint.h"

WayfinderII::FSurveyPrint WayfinderII::ReadSurveyPrint(const FString& Folder,const FString& Collection,
    const FString& Leaf,const FGuid& Id,const std::atomic<bool>& Cancel)
{
    FSurveyPrint Out;
    if (IsInGameThread() || Cancel.load() || !WayfinderPrints::Numeric(Leaf) ||
        !Id.IsValid() || Collection!=FPaths::ScreenShotDir()) return Out;
    const FString File=Collection/Leaf;
    Out.Modified=IFileManager::Get().GetTimeStamp(*File);
    TArray<uint8> Bytes;
    if (!WayfinderPrints::Read(File,Bytes,PrintSize::MaxBytes) || Cancel.load() ||
        !PrintSize::Inspect(Bytes.GetData(),Bytes.Num()).X) return Out;
    Out.Hash=FBlake3::HashBuffer(Bytes.GetData(),Bytes.Num());
    Bytes.Empty();
    const FString Details=Folder/TEXT("Photographs-v1")/(Leaf+TEXT(".")+LexToString(*Out.Hash)+TEXT(".lens"));
    if (Cancel.load() || !WayfinderPrints::Read(Details,Bytes,512)) return Out;
    Out.Lens=FFieldPrint::ReadDetails(Leaf,*Out.Hash,Bytes);
    if (!Out.Lens || Out.Lens->PhotoId!=Id || Cancel.load()) return Out;
    Out.Preview=FieldAtlas::LoadFrame(*Out.Lens,Leaf,*Out.Hash,&Cancel);
    return Out;
}
#endif
