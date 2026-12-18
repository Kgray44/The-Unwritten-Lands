#include "WayfinderMenu.h"
#include "../Equipment/FieldCamera.h"
#if WAYFINDER_HAS_JOURNEY
#include "../Exploration/ExplorerJourney.h"
#endif
#if __has_include("../Equipment/FieldAtlas.h")
#include "../Equipment/FieldAtlas.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#endif
#include "Async/Async.h"
#include "GameFramework/Character.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Layout/Children.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace WayfinderPrints
{
static constexpr int MaxEntries=8192;

// The installed camera owns exposure units and close-focus precision.
// Manual captures have dedicated shutter and ISO labels. Newer cameras
// also include the exposure compensation in that same label.
template<typename Record>
static FString ExposureLabel(const Record& Shot)
{
    if constexpr (requires { Shot.ManualLight.IsSet(); })
    {
        if (Shot.ManualLight.IsSet())
        {
            if constexpr (requires { Record::LightLabel(*Shot.ManualLight,Shot.Lens.Bias); })
                return Record::LightLabel(*Shot.ManualLight,Shot.Lens.Bias);
            else
                return Record::LightLabel(*Shot.ManualLight);
        }
    }
    return FString::Printf(TEXT("%+.1f EV"),Shot.Lens.Bias);
}

template<typename Record>
static FString PrintDetails(const Record& Shot)
{
    const auto& Lens=Shot.Lens;
    FString Distance;
    if constexpr (requires { Record::DistanceLabel(Lens,Lens.FocusCm); })
        Distance=Record::DistanceLabel(Lens,Lens.FocusCm);
    else
        Distance=FString::Printf(TEXT("%.2f m"),Lens.FocusCm*.01);

    FString Lines=FString::Printf(TEXT("\n%.0f mm    f/%.1f    Focus %s\n%s"),
        Lens.Mm,Lens.FStop,*Distance,*ExposureLabel(Shot));
    if (Lens.Kelvin) Lines+=FString::Printf(TEXT("    %d K"),Lens.Kelvin);
    if (Shot.IntegratedSamples>1 && Shot.IntegratedSeconds>0.)
        Lines+=FString::Printf(TEXT("    ·    %.1f s blend"),Shot.IntegratedSeconds);
    Lines+=FString::Printf(TEXT("\n%.0f° field of view    ·    %03d° bearing"),
        Shot.HorizontalFov,int32(FMath::RoundToInt(FRotator::ClampAxis(Shot.Rotation.Yaw))%360));
    return Lines;
}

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

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWayfinderExposureTest, "UnwrittenLands.Wayfinder.PhotographDetails",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FWayfinderExposureTest::RunTest(const FString&)
{
    auto CheckLabels=[this]<typename Record>(Record& Shot){
        Shot.Lens.Bias=-1.5;
        TestEqual(TEXT("Ordinary print keeps signed bias"),WayfinderPrints::ExposureLabel(Shot),FString(TEXT("-1.5 EV")));
        if constexpr (requires { Shot.ManualLight.IsSet(); })
        {
            Shot.Lens.Bias=0.;
            auto& Dials=Shot.ManualLight.Emplace();
            Dials.Hz=125;
            Dials.ISO=800;
            const FString Label=WayfinderPrints::ExposureLabel(Shot);
            TestTrue(TEXT("Preview uses shutter and ISO"),Label.Contains(TEXT("1/125")) && Label.Contains(TEXT("800")));
            const FString Lines=WayfinderPrints::PrintDetails(Shot);
            TestTrue(TEXT("Full print and map use the same light"),Lines.Contains(Label));
            if constexpr (requires { Record::LightLabel(Dials,Shot.Lens.Bias); })
            {
                Shot.Lens.Bias=1.5;
                TestEqual(TEXT("Camera supplies compensation once"),WayfinderPrints::ExposureLabel(Shot),
                    Record::LightLabel(Dials,Shot.Lens.Bias));
            }
        }
    };
    FFieldPrint Print;
    CheckLabels(Print);
    return true;
}
#endif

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

void SWayfinderMenu::ReadPrintInfo(TConstArrayView<uint8> Bytes)
{
    auto& Book=*Archive;
    Book.Hash=FBlake3::HashBuffer(Bytes.GetData(),Bytes.Num());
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
}

#if WAYFINDER_HAS_JOURNEY && __has_include("../Equipment/FieldAtlas.h")
void SWayfinderMenu::ViewPlacePhoto(int32 Entry,FGuid Place)
{
    if (Page!=EFieldPage::Survey || !Session->Preferences.IsValid() || ReadCancel) return;
    auto* J=UExplorerJourney::Find(Session->PC.Get());
    if (!J || J->Book.Region!=SurveyRegion || J->Selected!=Place) return;
    const auto Found=J->Book.PhotoLink(Entry,Place);
    if (!Found || Found->Region!=SurveyRegion || !WayfinderPrints::Numeric(Found->Leaf))
    {
        Description->SetText(FText::FromString(TEXT("This photograph’s record could not be verified.")));
        return;
    }
    if (Session->ReadingFrame)
    {
        // A cancelled decode may still own the worker. Keep just the latest
        // choice and recheck its full identity before starting another read.
        const TWeakPtr<SWayfinderMenu> WeakMenu=SharedThis(this);
        ReadCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
        Session->NextPlacePhoto=[WeakMenu,Entry,Link=*Found,Stop=ReadCancel,Version=Generation,Row=Focus]{
            const auto Menu=WeakMenu.Pin();
            if (Stop->load() || !Menu || Menu->ReadCancel!=Stop || Menu->Generation!=Version ||
                Menu->Page!=EFieldPage::Survey || !Menu->Session->HUD.IsValid() ||
                !Menu->Session->HUD->IsFieldMenuOpen()) return;
            Menu->ReadCancel.Reset();
            if (Menu->Focus!=Row) return;
            auto* Live=UExplorerJourney::Find(Menu->Session->PC.Get());
            if (!Live || Live->Book.Region!=Link.Region || Live->Selected!=Link.Place)
            {
                Menu->Show(EFieldPage::Survey,Row);
                return;
            }
            const auto Current=Live->Book.PhotoLink(Entry,Link.Place);
            if (!Current || Current->PhotoId!=Link.PhotoId || Current->Hash!=Link.Hash ||
                !Current->Leaf.Equals(Link.Leaf,ESearchCase::CaseSensitive))
            {
                Menu->Description->SetText(FText::FromString(TEXT("This photograph’s record has changed.")));
                return;
            }
            Menu->ViewPlacePhoto(Entry,Link.Place);
        };
        Description->SetText(FText::FromString(TEXT("Checking this photograph…")));
        return;
    }
    // A numeric filename alone is not an identity. Check the private lens
    // record and the bytes of this exact photograph, never a nearby entry.
    const FString Metadata=WayfinderPrints::Folder(Session->Preferences.Get())/
        (Found->Leaf+TEXT(".")+LexToString(Found->Hash)+TEXT(".lens"));
    const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
    const TWeakPtr<FWayfinderSession> Owner=Session;
    Session->ReadingFrame=true;
    ReadCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    Description->SetText(FText::FromString(TEXT("Checking this photograph…")));
    Async(EAsyncExecution::ThreadPool,[Weak,Owner,Entry,Link=*Found,Metadata,Stop=ReadCancel,Version=Generation,Row=Focus]{
        TArray<uint8> Packed;
        TOptional<FieldAtlas::FFrame> Frame;
        FString Caption;
        if (!Stop->load() && WayfinderPrints::Read(Metadata,Packed,512))
        {
            auto Print=FFieldPrint::ReadDetails(Link.Leaf,Link.Hash,Packed);
            if (Print && Print->World==Link.Region.World && Print->PhotoId==Link.PhotoId)
            {
                Frame=FieldAtlas::LoadFrame(*Print,Link.Leaf,Link.Hash,Stop.Get());
                if (Frame) Caption=Link.Leaf+WayfinderPrints::PrintDetails(*Print);
            }
        }
        AsyncTask(ENamedThreads::GameThread,[Weak,Owner,Entry,Link,Stop,Version,Row,
            Caption=MoveTemp(Caption),Frame=MoveTemp(Frame)]() mutable {
            if (const auto State=Owner.Pin()) State->ReleaseFrame();
            const auto Menu=Weak.Pin();
            if (Stop->load() || !Menu || Menu->Generation!=Version || Menu->Page!=EFieldPage::Survey ||
                !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen()) return;
            Menu->ReadCancel.Reset();
            if (Menu->Focus!=Row) return;
            auto* Live=UExplorerJourney::Find(Menu->Session->PC.Get());
            if (!Live || Live->Book.Region!=Link.Region || Live->Selected!=Link.Place)
            {
                Menu->Show(EFieldPage::Survey,Row);
                return;
            }
            const auto Check=Live->Book.PhotoLink(Entry,Link.Place);
            if (!Check || Check->PhotoId!=Link.PhotoId || !Check->Leaf.Equals(Link.Leaf,ESearchCase::CaseSensitive) ||
                Check->Hash!=Link.Hash || !Frame || Frame->Size.X<1 || Frame->Size.Y<1 ||
                FMath::Max(Frame->Size.X,Frame->Size.Y)>FieldAtlas::MaxEdge ||
                Frame->BGRA.Num()!=int64(Frame->Size.X)*Frame->Size.Y*4)
            {
                Menu->Description->SetText(FText::FromString(TEXT("The original photograph or its lens record is missing or changed.")));
                return;
            }
            UTexture2D* Image=UTexture2D::CreateTransient(Frame->Size.X,Frame->Size.Y,PF_B8G8R8A8,NAME_None,Frame->BGRA);
            if (!Image)
            {
                Menu->Description->SetText(FText::FromString(TEXT("This photograph could not be displayed.")));
                return;
            }
            Image->UpdateResource();
            auto Brush=MakeShared<FSlateImageBrush>(Image,FVector2D(Frame->Size.X,Frame->Size.Y));
            const TStrongObjectPtr<UTexture2D> Keep(Image);
            Menu->PrintImage=SNew(SImage).Image_Lambda([Brush,Keep]() -> const FSlateBrush*{
                return Keep.IsValid() ? &Brush.Get() : nullptr;
            });
            Menu->MapRow=Row;
            Menu->ImageCaption=MoveTemp(Caption);
            Menu->Show(EFieldPage::PlacePhoto);
        });
    });
}
#endif

#if WITH_EDITOR
bool SWayfinderMenu::ShowingProof(int32 Row) const
{
    if (!ProofPage || !Archive || Row<0 || Row>=5 || PreviewLeaf.IsEmpty()) return false;
    const auto& Entries=Archive->Filter(AlbumFilter);
    const int32 Position=PrintOffset+Row;
    auto* PageChildren=ProofPage->GetChildren();
    return Entries.IsValidIndex(Position) && PageChildren && PageChildren->Num()==1 &&
        PageChildren->GetChildAt(0)!=SNullWidget::NullWidget &&
        PreviewLeaf.Equals(Archive->Photos[Entries[Position]].Name,ESearchCase::CaseSensitive);
}

#if WAYFINDER_HAS_JOURNEY
bool SWayfinderMenu::ReviewAtlasIdentity()
{
    if (Page!=EFieldPage::Journal || !Session->PC.IsValid()) return false;
    auto* J=UExplorerJourney::Find(Session->PC.Get());
    if (!J || SurveyRegion!=J->Book.Region) return false;
    // Change only the widget snapshot, never the book, pawn or landscape.
    const auto Saved=SurveyRegion;
    SurveyRegion.Terrain^=1u;
    OpenSurvey();
    SurveyRegion=Saved;
    return Page==EFieldPage::Journal;
}

bool SWayfinderMenu::ReviewAtlasPrint() const
{
    auto* J=UExplorerJourney::Find(Session->PC.Get());
    if (!J || Page!=EFieldPage::Print || !PrintImage || !Archive || !Archive->Print) return false;
    const auto& Print=Archive->Print.GetValue();
    const auto& Book=J->Book;
    const FGuid Place=Book.PlaceForPrint(Book.Region,Print.PhotoId,SelectedPrint,Archive->Hash);
    const int32* Index=Book.Prints.Find(Print.PhotoId);
    auto Wrong=Book.Region;
    Wrong.Terrain^=1u;
    if (!Index || !Place.IsValid() ||
        Book.PlaceForPrint(Wrong,Print.PhotoId,SelectedPrint,Archive->Hash).IsValid() ||
        Book.PlaceForPrint(Book.Region,Print.PhotoId,SelectedPrint,FBlake3Hash{}).IsValid() ||
        Book.PlaceForPrint(Book.Region,Print.PhotoId,SelectedPrint+TEXT(".old"),Archive->Hash).IsValid()) return false;
    const int32 Entry=*Index;
    const auto Recorded=Book.PhotoLink(Entry,Place);
    if (!Recorded || Recorded->Region!=Book.Region || Recorded->Hash!=Archive->Hash ||
        !Recorded->Leaf.Equals(SelectedPrint,ESearchCase::CaseSensitive) || Recorded->PhotoId!=Print.PhotoId ||
        Print.World!=Book.Region.World || Book.PhotoLink(Entry,FGuid())) return false;
    auto Visible=[J,&Print](const FVector& P){return J->Explored(Print.World,P);};
    const auto Pin=FieldAtlas::Pin(Print,SelectedPrint,Archive->Hash,Print.World,Visible);
    FGuid Other=Print.World;
    Other.A^=1u;
    if (!Other.IsValid()) Other.B=1;
    if (!Pin || Pin->PhotoId!=Recorded->PhotoId || Pin->Position!=Print.Position ||
        FieldAtlas::Pin(Print,SelectedPrint,FBlake3Hash{},Print.World,Visible) ||
        FieldAtlas::Pin(Print,SelectedPrint,Archive->Hash,Other,Visible) ||
        FieldAtlas::Pin(Print,SelectedPrint,Archive->Hash,Print.World,[](const FVector&){return false;}) ||
        FieldAtlas::Pin(Print,TEXT("ScreenShot99999999999.png"),Archive->Hash,Print.World,Visible)) return false;
    return true;
}
#endif
#endif

void SWayfinderMenu::OfferPhotoMap()
{
#if WAYFINDER_HAS_JOURNEY && __has_include("../Equipment/FieldAtlas.h")
    if (!Archive || !Archive->Print) return;
    auto* J=UExplorerJourney::Find(Session->PC.Get());
    if (!J) return;
    const auto World=J->Book.Region.World;
    const auto Pin=FieldAtlas::Pin(*Archive->Print,SelectedPrint,Archive->Hash,World,
        [J,World](const FVector& At){ return J->Explored(World,At); });
    if (!Pin) return;
    Add(TEXT("Show on map"),[this,World,Region=J->Book.Region,Position=Pin->Position,Id=Pin->PhotoId,
        Leaf=SelectedPrint,Hash=Archive->Hash]{
        auto* Live=UExplorerJourney::Find(Session->PC.Get());
        if (!Live || Live->Book.Region!=Region || !Archive || !Archive->Print ||
            Archive->Print->PhotoId!=Id || Archive->Hash!=Hash || !SelectedPrint.Equals(Leaf,ESearchCase::CaseSensitive) ||
            !Live->Explored(World,Position)) return;
        int32 Entry=INDEX_NONE;
        const auto Place=Live->Book.PlaceForPrint(Region,Id,Leaf,Hash);
        if (Place.IsValid())
        {
            const int32* Index=Live->Book.Prints.Find(Id);
            if (!Index) return;
            Entry=*Index;
            if (!Live->SelectPlace(Place) || Live->Book.Region!=Region) return;
        }
        SurveyRegion=Region;
        PhotoPoint=Live->RelativeMetres(Position);
        OpenSurvey(true,Entry);
    });
#endif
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
        AsyncTask(ENamedThreads::GameThread,[Weak,Name,Leaf,Saved]{
            const auto Menu=Weak.Pin();
            if (!Menu) return;
            Menu->Archive->Busy=false;
            if (Menu->Page!=EFieldPage::Print || Menu->SelectedPrint!=Name || !Menu->Session->HUD.IsValid()) return;
            Menu->PrintStatus=Saved ? TEXT("Saved in Screenshots / Exports\n")+Leaf
                : FString(TEXT("Could not verify or write a copy. The original is unchanged."));
            Menu->Description->SetText(FText::FromString(Menu->PrintStatus));
        });
    });
}

#if defined(FIELD_ATLAS_PREVIEW) && FIELD_ATLAS_PREVIEW
namespace WayfinderPrints
{
// Use one print on the facing page. Keep the original aspect ratio and the
// same paper, rules and type hierarchy as the observations in the journal.
static TSharedRef<SWidget> Mount(const TOptional<FFieldPrint>& Print,const FieldAtlas::FPreview& Sampled,
    const FDateTime& Modified,
    int32 Number,int32 Count,bool Contrast,const AWayfinderHUD& HUD)
{
    const auto& Frame=Sampled.Frame;
    const auto Size=Frame.Size;
    if (Size.X<1 || Size.Y<1 || FMath::Max(Size.X,Size.Y)>FieldAtlas::MaxEdge ||
        Frame.BGRA.Num()!=int64(Size.X)*Size.Y*4) return SNullWidget::NullWidget;
    UTexture2D* Image=UTexture2D::CreateTransient(Size.X,Size.Y,PF_B8G8R8A8,NAME_None,Frame.BGRA);
    if (!Image) return SNullWidget::NullWidget;
    Image->UpdateResource();
    const TStrongObjectPtr<UTexture2D> Keep(Image);
    const auto Brush=MakeShared<FSlateImageBrush>(Image,FVector2D(Size.X,Size.Y));
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Paper=Contrast ? FLinearColor::Black : FLinearColor::FromSRGBColor(FColor(242,232,205));
    const auto Ink=Contrast ? FLinearColor::White : FLinearColor::FromSRGBColor(FColor(27,56,59));
    const auto Rust=Contrast ? HUD.Brass : FLinearColor::FromSRGBColor(FColor(132,61,37));
    auto Words=[](const FString& Text,FName Face,int32 Height,FLinearColor Tint,int32 Tracking=0){
        auto Font=FCoreStyle::GetDefaultFontStyle(Face,Height);
        Font.LetterSpacing=Tracking;
        return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Tint).Font(Font);
    };
    const FString Optics=Print ?
        FString::Printf(TEXT("%.0f mm    f/%.1f    %s"),Print->Lens.Mm,Print->Lens.FStop,*ExposureLabel(*Print)) :
        FString::Printf(TEXT("%d × %d pixels"),Sampled.OriginalSize.X,Sampled.OriginalSize.Y);
    const FString Bearing=Print ?
        FString::Printf(TEXT("Bearing    %03d°"),FMath::RoundToInt(FRotator::ClampAxis(Print->Rotation.Yaw))%360) :
        FString(TEXT("Local PNG"));
    const FString Plate=FString::Printf(TEXT("PRINT   %d   /   %d"),Number,Count);
    const FString Date=Print ? Print->Utc.ToString(TEXT("%d   /   %m   /   %Y      %H:%M UTC")) :
        Modified.ToString(TEXT("Modified   %d/%m/%Y   %H:%M UTC"));
    return SNew(SBox).VAlign(VAlign_Center).Visibility(EVisibility::HitTestInvisible)
        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(HUD.SlateSea).Padding(FMargin(9,4,4,6))
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Paper).Padding(FMargin(34,28))
                [ SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,20)
                    [ SNew(SHorizontalBox)
                        + SHorizontalBox::Slot()[ Words(Plate,"Bold",12,Rust,120) ]
                        + SHorizontalBox::Slot().AutoWidth()[ Words(Date,"Regular",12,Ink,32) ] ]
                    + SVerticalBox::Slot().AutoHeight()
                    [ SNew(SBox).HeightOverride(FMath::Clamp(559.f*Size.Y/Size.X,120.f,456.f))
                        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                            [ SNew(SImage).Image_Lambda([Brush,Keep]() -> const FSlateBrush*{
                                return Keep.IsValid() ? &Brush.Get() : nullptr;
                            }) ] ] ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,21,0,11)
                    [ SNew(SBox).HeightOverride(1)
                        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.CopyWithNewOpacity(.36f)).Padding(0) ] ]
                    + SVerticalBox::Slot().AutoHeight()
                    [ SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().Padding(0,0,12,0)
                        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly)
                            .HAlign(HAlign_Left)[ Words(Optics,"Regular",15,Ink) ] ]
                        + SHorizontalBox::Slot().AutoWidth()[ Words(Bearing,"Bold",14,Rust) ] ]
                ] ] ];
}
}

#endif

// The list owns no image data. Wait for focus to settle, then check exactly
// one local file against its lens record. Opening it still rechecks the PNG.
void SWayfinderMenu::FocusPhotograph()
{
#if defined(FIELD_ATLAS_PREVIEW) && FIELD_ATLAS_PREVIEW
    if (ProofStop) ProofStop->store(true);
    ProofStop.Reset();
    if (!ProofPage) return;
    ProofPage->SetContent(SNullWidget::NullWidget);
    if (Description) Description->SetText(FText::FromString(Detail));
#if WITH_EDITOR
    PreviewLeaf.Reset();
#endif
    if (!Archive || ScanPhotographs || !Session->Preferences.IsValid() || Focus<0 || Focus>=5) return;
    const auto& Entries=Archive->Filter(AlbumFilter);
    const int32 Position=PrintOffset+Focus;
    if (!Entries.IsValidIndex(Position)) return;
    const auto File=Archive->Photos[Entries[Position]];
    if (!WayfinderPrints::Numeric(File.Name)) return;
    const FString Local=WayfinderPrints::Folder(Session->Preferences.Get());
    const FString Base=FPaths::ScreenShotDir();
    const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
    ProofStop=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    RegisterActiveTimer(.18f,FWidgetActiveTimerDelegate::CreateLambda(
        [Weak,File,Local,Base,Position,Count=Entries.Num(),Row=Focus,Version=Generation,Stop=ProofStop](double,float){
            const auto Panel=Weak.Pin();
            if (Stop->load() || !Panel || Panel->ProofStop!=Stop || Panel->Generation!=Version ||
                Panel->Focus!=Row || Panel->Page!=EFieldPage::Album || !Panel->Session->HUD.IsValid() ||
                !Panel->Session->HUD->IsFieldMenuOpen()) return EActiveTimerReturnType::Stop;
            if (Panel->Session->ReadingFrame) return EActiveTimerReturnType::Continue;
            Panel->Session->ReadingFrame=true;
            const TWeakPtr<FWayfinderSession> Owner=Panel->Session;
#if WITH_EDITOR
            if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderProofs")))
                UE_LOG(LogTemp,Display,TEXT("WAYFINDER PROOF begin=%d total=%d"),Position,Count);
#endif
            Async(EAsyncExecution::ThreadPool,[Weak,Owner,File,Local,Base,Position,Count,Row,Version,Stop]{
                TOptional<FFieldPrint> Print;
                TOptional<FieldAtlas::FPreview> Sampled;
                const FString Path=Base/File.Name;
                if (!Stop->load() && IFileManager::Get().GetTimeStamp(*Path)==File.Modified)
                {
                    Sampled=FieldAtlas::LoadPreview(File.Name,Stop.Get());
                    if (Sampled && !Stop->load())
                    {
                        TArray<uint8> Data;
                        const FString Metadata=Local/(File.Name+TEXT(".")+LexToString(Sampled->Hash)+TEXT(".lens"));
                        if (WayfinderPrints::Read(Metadata,Data,512))
                            Print=FFieldPrint::ReadDetails(File.Name,Sampled->Hash,Data);
                        if (Print && Print->Pixels!=Sampled->OriginalSize) Print.Reset();
                        if (IFileManager::Get().GetTimeStamp(*Path)!=File.Modified) Sampled.Reset();
                    }
                }
                AsyncTask(ENamedThreads::GameThread,[Weak,Owner,File,Position,Count,Row,Version,Stop,
                    Print=MoveTemp(Print),Sampled=MoveTemp(Sampled)]{
                    if (const auto State=Owner.Pin()) State->ReleaseFrame();
                    const auto Menu=Weak.Pin();
                    if (Stop->load() || !Menu || Menu->ProofStop!=Stop || Menu->Generation!=Version ||
                        Menu->Page!=EFieldPage::Album || Menu->Focus!=Row || !Menu->ProofPage ||
                        !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen() ||
                        !Menu->Session->Preferences.IsValid()) return;
                    Menu->ProofStop.Reset();
                    if (!Sampled)
                    {
                        if (Menu->Description) Menu->Description->SetText(FText::FromString(
                            TEXT("Preview unavailable. Select the photograph to open the original.")));
                        return;
                    }
                    const auto PageView=WayfinderPrints::Mount(Print,*Sampled,File.Modified,Position+1,Count,
                        Menu->Session->Preferences->Options.HighContrast,*Menu->Session->HUD.Get());
                    if (PageView==SNullWidget::NullWidget) return;
                    Menu->ProofPage->SetContent(PageView);
#if WITH_EDITOR
                    Menu->PreviewLeaf=File.Name;
                    if (FParse::Param(FCommandLine::Get(),TEXT("WayfinderProofs")))
                        UE_LOG(LogTemp,Display,TEXT("WAYFINDER PROOF shown=%d width=%d height=%d lens=%d"),
                            Position,Sampled->Frame.Size.X,Sampled->Frame.Size.Y,int(Print.IsSet()));
#endif
                });
            });
            return EActiveTimerReturnType::Stop;
        }));
#endif
}

namespace WayfinderPrints
{
// Removing a favourite or changing its album can erase the last visible
// row or the entire page. Keep focus on the nearest remaining photograph.
static constexpr int32 ReturnPosition(int32 First,int32 Row,int32 Count)
{
    return First+Row<Count ? First+Row : Count-1;
}
static_assert(ReturnPosition(0,0,0)==INDEX_NONE);
static_assert(ReturnPosition(0,3,3)==2);
static_assert(ReturnPosition(5,0,5)==4);
static_assert(ReturnPosition(10,2,16)==12);
}

void SWayfinderMenu::ReturnToAlbum()
{
    const int32 Count=Archive ? Archive->Filter(AlbumFilter).Num() : 0;
    const int32 Position=WayfinderPrints::ReturnPosition(PrintOffset,AlbumRow,Count);
    PrintOffset=Position<0 ? 0 : (Position/5)*5;
    // An empty collection starts at its filter, or Back in a read-only album.
    Show(EFieldPage::Album,Position<0 ? 0 : Position-PrintOffset);
}

FText SWayfinderMenu::BrowseLabel(int32 Number) const
{
    FString Label=FString::Printf(TEXT("Page %d / %d"),Number+1,Browsing.Last()+1);
    const int32 First=Number*Browsing.Capacity;
    if (Page==EFieldPage::Album && Archive)
    {
        // Sorting and filtering have already populated this in-memory list.
        const auto& List=Archive->Filter(AlbumFilter);
        if (List.IsValidIndex(First))
            Label+=TEXT("\n")+Archive->Photos[List[First]].Modified.ToString(TEXT("%Y-%m-%d"));
    }
    else Label+=FString::Printf(TEXT("\n%d–%d of %d"),First+1,First+Browsing.Visible(Number),Browsing.Count);
    return FText::FromString(Label);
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
        Detail=TEXT("Preview unavailable. The original file is unchanged.");
        if (PrintImage)
        {
            const auto Filing=Book.Find(SelectedPrint,0,true);
            Title=Filing.Star ? TEXT("Favorite") : TEXT("Photograph");
            // The note caption stays compact and portable. Keep the file,
            // lens settings and framing on distinct lines in the viewer.
            Detail=SelectedPrint+TEXT("    ·    ")+PrintSize;
            if (Book.Print && !Book.Caption.IsEmpty()) Detail+=PrintDetails(*Book.Print);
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
            OfferPhotoMap();
            if (!PrintStatus.IsEmpty()) Detail=PrintStatus;
        }
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    const auto& Entries=Book.Filter(AlbumFilter);
    if (PrintOffset>=Entries.Num()) PrintOffset=0;
#if defined(FIELD_ATLAS_PREVIEW) && FIELD_ATLAS_PREVIEW
    if (!Entries.IsEmpty())
    {
        const auto Pane=SNew(SBox).Visibility(EVisibility::HitTestInvisible);
        ProofPage=Pane;
        Folio=Pane;
    }
#endif
    Detail=Entries.IsEmpty() ? (AlbumFilter ? TEXT("No photographs here yet. Choose All photographs to file a print.")
        : TEXT("Take a photograph through the lens to begin your collection."))
        : FString::Printf(TEXT("%d local %s   ·   Newest first, in UTC."),Entries.Num(),Entries.Num()==1 ? TEXT("photograph") : TEXT("photographs"));
    if (Book.Limited) Detail=TEXT("Browsing the newest 32,768 photographs. Older files remain on disk.");
    if (!Book.Writable) Detail=TEXT("Album index unavailable. You can still view your photographs.");
    Browsing={Entries.Num(),5,PrintOffset,0};
    for (int32 I=PrintOffset;I<FMath::Min(Entries.Num(),PrintOffset+Browsing.Capacity);++I)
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
    if (PrintOffset) Add(TEXT("Newer photographs"),[this]{ TurnPage(Browsing.Current()-1,0); });
    if (Browsing.Current()<Browsing.Last()) Add(TEXT("Older photographs"),[this]{ TurnPage(Browsing.Current()+1,0); });
    Add(TEXT("Back"),[this]{ Back(); });
}
