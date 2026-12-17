#include "WayfinderMenu.h"
#include "WayfinderLens.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"

void SWayfinderMenu::LensPage()
{
    Title = TEXT("Through the Lens");
    Kicker = TEXT("PHOTOGRAPHY     /     LOCAL");
    auto* Lens = Session->Lens.Get();
    if (!Lens)
    {
        Detail = TEXT("The view is unavailable.");
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    if (Page == EFieldPage::Frame) return;
    Detail = Feedback.IsEmpty() ? TEXT("Frame the scene to pan, tilt or toggle the grid. Photographs omit all controls.") : Feedback;
    Add(TEXT("Take photograph"), [this]{
        if (FScreenshotRequest::IsScreenshotRequested() || !ShotPath.IsEmpty() ||
            !Session->PC->PlayerCameraManager) return;
        Session->PC->Photograph();
        if (!FScreenshotRequest::IsScreenshotRequested()) { Reopen(TEXT("Capture unavailable.")); return; }
        ShotPath = FScreenshotRequest::GetFilename();
        ShotTime = FPlatformTime::Seconds();
        const auto* Camera = Session->PC->PlayerCameraManager.Get();
        const auto& View = Camera->GetCameraCacheView();
        PhotoRecord = FString::Printf(TEXT("%s   ·   %.0f°   ·   bearing %.0f°"),
            *FPaths::GetCleanFilename(ShotPath), View.FOV, FRotator::ClampAxis(View.Rotation.Yaw));
        if (const auto* Island = Session->Island())
        {
            const auto Sample = Island->SampleEnvironment(View.Location);
            if (Sample.bValid)
                PhotoRecord += FString::Printf(TEXT("   ·   wind %.1f m/s   ·   rain %.0f%%"), Sample.Wind.Size(),Sample.Rain*100.f);
        }
        PhotoTimer = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &SWayfinderMenu::CheckShot),.2f);
        Reopen(TEXT("Checking capture…"));
    });
    Add(TEXT("Frame the scene"), [this]{ Show(EFieldPage::Frame); }, TEXT("Full screen"));
    Choice(TEXT("Field of view"), [this](int32 D){
        auto& Angle = Session->Lens->Angle;
        Angle = Cycle<int32>({20,30,40,50,60,70,0,80,90,100,110},Angle,D);
        Reopen({});
    }, Lens->Angle ? FString::Printf(TEXT("%d°"), Lens->Angle) : TEXT("Current"));
    Choice(TEXT("Focus distance"), [this](int32 D){
        const TArray<int32> Distances = {1,2,0,3,5,10,20,50,100,200};
        auto& Distance = Session->Lens->FocusMetres;
        Distance = Cycle(Distances,Distance,D);
        Reopen({});
    }, Lens->FocusMetres ? FString::Printf(TEXT("%d m"), Lens->FocusMetres) : TEXT("Game default"));
    if (Lens->FocusMetres)
        Choice(TEXT("Aperture"), [this](int32 D){
            const TArray<float> Stops = {1.4f,2.f,2.8f,4.f,5.6f,8.f,11.f,16.f};
            auto& Iris = Session->Lens->Iris;
            Iris = Cycle(Stops,Iris,D);
            Reopen({});
        }, FString::Printf(TEXT("f/%.1f"), Lens->Iris));
    else Add(TEXT("Aperture"),nullptr,TEXT("Set focus first"));
    Choice(TEXT("Exposure bias"), [this](int32 D){
        auto& EV = Session->Lens->Compensation;
        EV = Cycle<float>({-2.f,-1.5f,-1.f,-.5f,0.f,.5f,1.f,1.5f,2.f},EV,D);
        Reopen({});
    }, FString::Printf(TEXT("%+.1f EV"), Lens->Compensation));
    Add(TEXT("Reset lens"), [this]{ Session->Lens->ResetOptics(); Reopen({}); });
    if (!PhotoRecord.IsEmpty() && ShotPath.IsEmpty())
        Add(TEXT("Add to field notes"), [this]{
            LeaveLens();
            DraftNote = PhotoRecord;
            NoteError.Reset();
            Show(EFieldPage::Write);
        });
    Add(TEXT("Back"), [this]{ Back(); });
}

bool SWayfinderMenu::CheckShot(float)
{
    if (ShotPath.IsEmpty() || Page != EFieldPage::Lens || !Session->HUD.IsValid()) return false;
    const bool Saved = IFileManager::Get().FileSize(*ShotPath) > 0;
    if (!Saved && FPlatformTime::Seconds() - ShotTime < 5.) return true;
    ShotPath.Reset();
    if (!Saved) PhotoRecord.Reset();
    Reopen(Saved ? TEXT("Photograph saved in Screenshots.") : TEXT("Could not verify the photograph."));
    const float Scale = GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale();
    if (Scale > 0.f) SlatePrepass(Scale);
    return false;
}

void SWayfinderMenu::FrameKey(FKey Key, bool Repeat)
{
    auto* Lens = Session->Lens.Get();
    if (!Lens) { Back(); return; }
    if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) Lens->Pan -= 2.f;
    else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) Lens->Pan += 2.f;
    else if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up) Lens->Tilt += 2.f;
    else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down) Lens->Tilt -= 2.f;
    else if (!Repeat)
    {
        if (Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Left)
        {
            Thirds = !Thirds;
            Show(Page);
        }
        else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::LeftMouseButton)
        {
            Show(EFieldPage::Lens);
            Choose(0);
        }
        else if (Key == EKeys::Escape || Key == EKeys::F10 || Key == EKeys::Gamepad_FaceButton_Right ||
                 Key == EKeys::Gamepad_Special_Right) Back();
    }
    Lens->Pan = FRotator::NormalizeAxis(Lens->Pan);
    Lens->Tilt = FMath::Clamp(Lens->Tilt,-85.f,85.f);
}

void SWayfinderMenu::LeaveLens()
{
    FTSTicker::RemoveTicker(PhotoTimer);
    PhotoTimer.Reset();
    if (!ShotPath.IsEmpty()) PhotoRecord.Reset();
    ShotPath.Reset();
    if (Session->HUD.IsValid()) Session->HUD->Viewfinder(false);
    Feedback.Reset();
}

// Load a single selected game capture. No directory recursion, external paths,
// generated thumbnails on disk or eager decoding while paging the journal.
void SWayfinderMenu::Album()
{
    Kicker = TEXT("PERSONAL     /     PHOTOGRAPHY");
    Title = TEXT("Photographs");
    const FString Folder = FPaths::ScreenShotDir();
    auto& Files = IFileManager::Get();
    if (Page == EFieldPage::Print)
    {
        Detail = SelectedPrint + TEXT("    /    Preview unavailable. The original file is unchanged.");
        if (PrintImage)
        {
            Detail = SelectedPrint + TEXT("    /    ") + PrintSize;
            Add(TEXT("Write about this"), [this]{
                DraftNote = SelectedPrint + TEXT("   ·   ");
                NoteError.Reset();
                Show(EFieldPage::Write);
                Choose(0);
            });
        }
        Add(TEXT("Back"), [this]{ Back(); });
        return;
    }
    TArray<FString> Entries;
    Files.FindFiles(Entries, *(Folder / TEXT("ScreenShot*.png")), true, false);
    Entries.RemoveAll([](const FString& File){
        const FString Digits = FPaths::GetBaseFilename(File).RightChop(10);
        if (Digits.IsEmpty() || Digits.Len()>12 || File != FPaths::GetCleanFilename(File)) return true;
        for (const TCHAR Ch : Digits) if (!FChar::IsDigit(Ch)) return true;
        return false;
    });
    Entries.Sort([](const FString& A,const FString& B){ return A.Len()==B.Len() ? A>B : A.Len()>B.Len(); });
    if (PrintOffset >= Entries.Num()) PrintOffset = 0;
    Detail = Entries.IsEmpty() ? TEXT("Take a photograph through the lens to begin your collection.")
        : TEXT("Local PNG captures, in UTC. Select one to view it or start a field note.");
    for (int32 I=PrintOffset; I<FMath::Min(Entries.Num(),PrintOffset+5); ++I)
    {
        const FString Name = Entries[I];
        const auto Date = Files.GetTimeStamp(*(Folder / Name));
        Add(Name, [this,Name]{
            SelectedPrint = Name;
            LoadPrint();
            Show(EFieldPage::Print);
        }, Date.ToString(TEXT("%Y-%m-%d   %H:%M")));
    }
    if (PrintOffset) Add(TEXT("Newer photographs"), [this]{ PrintOffset-=5; Show(Page); });
    if (PrintOffset+5 < Entries.Num()) Add(TEXT("Older photographs"), [this]{ PrintOffset+=5; Show(Page); });
    Add(TEXT("Back"), [this]{ Back(); });
}

void SWayfinderMenu::LoadPrint()
{
    PrintImage.Reset();
    const FString File = FPaths::ScreenShotDir() / SelectedPrint;
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*File));
    if (!Reader || Reader->TotalSize()<33 || Reader->TotalSize()>32*1024*1024) return;
    TArray<uint8> Data;
    Data.SetNumUninitialized(int32(Reader->TotalSize()));
    Reader->Serialize(Data.GetData(),Data.Num());
    const uint8 PngHeader[] = {137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82};
    if (Reader->IsError() || FMemory::Memcmp(Data.GetData(),PngHeader,sizeof(PngHeader)) ||
        Data[24]!=8 || (Data[25]!=2 && Data[25]!=6)) return;
    auto Dimension = [&Data](int32 I){
        return uint32(Data[I])<<24 | uint32(Data[I+1])<<16 | uint32(Data[I+2])<<8 | Data[I+3];
    };
    const uint32 Width = Dimension(16), Height = Dimension(20);
    if (!Width || !Height || Width>8192 || Height>8192 || Width*Height>9*1024*1024) return;
    const double Start = FPlatformTime::Seconds();
    UTexture2D* Photo = FImageUtils::ImportBufferAsTexture2D(Data);
    if (!Photo) return;
    PrintSize = FString::Printf(TEXT("%u × %u"),Width,Height);
    // Keep both brush and texture alive exactly as long as the Slate image.
    auto Brush = MakeShared<FSlateImageBrush>(Photo,FVector2D(Width,Height));
    auto Keep = TStrongObjectPtr<UTexture2D>(Photo);
    PrintImage = SNew(SBox).HeightOverride(FMath::Clamp(456.f*Height/Width,120.f,344.f))
        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [ SNew(SImage).Image_Lambda([Brush,Keep]() -> const FSlateBrush*{
                return Keep.IsValid() ? &Brush.Get() : nullptr;
            }) ] ];
    UE_LOG(LogTemp,Verbose,TEXT("WAYFINDER local print %u x %u %.2f ms"),Width,Height,(FPlatformTime::Seconds()-Start)*1000.);
}
