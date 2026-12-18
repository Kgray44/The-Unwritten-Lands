#include "WayfinderMenu.h"
#include "Async/Async.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Rendering/DrawElements.h"

namespace FieldJournal
{
static FLinearColor Colour(uint8 R,uint8 G,uint8 B)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B));
}

// A compass card with the actual view bearing. No world texture or capture.
class SBearing final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBearing) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,float InBearing,FLinearColor InInk,FLinearColor InNeedle)
    { Bearing=InBearing; Ink=InInk; Needle=InNeedle; }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(168,168); }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const auto C=FVector2f(G.GetLocalSize())*.5f;
        auto At=[C](float D,float Radius){
            const float A=FMath::DegreesToRadians(D);
            return C+FVector2f(FMath::Sin(A),-FMath::Cos(A))*Radius;
        };
        auto Line=[&](TArray<FVector2f> Points,FLinearColor Colour,float Width){
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Colour*Style.GetColorAndOpacityTint(),true,Width);
        };
        TArray<FVector2f> Circle;
        for (int32 I=0;I<=72;++I)
        {
            Circle.Add(At(5.f*I,70));
            if (I<72) Line({At(5.f*I,70),At(5.f*I,I%9 ? (I%3 ? 67.f : 62.f) : 55.f)},Ink,I%9 ? .8f : 1.8f);
        }
        Line(MoveTemp(Circle),Ink,1.f);
        Line({At(Bearing+180,48),C},Ink,2.f);
        Line({At(Bearing-90,6),At(Bearing,61),At(Bearing+90,6),At(Bearing-90,6)},Needle,2.4f);
        Line({C,At(Bearing,56)},Needle,3.f);
        Line({At(-9,78),At(0,82),At(9,78)},Needle,2.f);
        return Layer;
    }
private:
    float Bearing=0;
    FLinearColor Ink,Needle;
};

static FString ReadLatest(const FString& Folder,const FString& Leaf)
{
    if (Leaf.IsEmpty()) return {};
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*(Folder/Leaf)));
    if (!Reader || Reader->TotalSize()<=0 || Reader->TotalSize()>1024) return {};
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(Reader->TotalSize());
    Reader->Serialize(Bytes.GetData(),Bytes.Num());
    if (Reader->IsError()) return {};
    FString Text;
    FFileHelper::BufferToString(Text,Bytes.GetData(),Bytes.Num());
    if (Text.Len()>180 || Text.Contains(TEXT("\n")) || Text.Contains(TEXT("\r"))) return {};
    return Text;
}
}

void SWayfinderMenu::CancelRead()
{
    if (ProofStop) ProofStop->store(true);
    ProofStop.Reset();
    ProofPage.Reset();
#if WITH_EDITOR
    PreviewLeaf.Reset();
#endif
    if (ReadCancel) ReadCancel->store(true);
    ReadCancel.Reset();
}

void SWayfinderMenu::TurnPage(int32 Number,int32 TargetRow)
{
    if (Building || !Session->HUD.IsValid() || !Session->HUD->IsFieldMenuOpen() ||
        Browsing.Last()==0 || Number<0 || Number>Browsing.Last()) return;
    if (Number==Browsing.Current())
    {
        FocusRow(TargetRow);
        return;
    }
    if (Page==EFieldPage::Album) PrintOffset=Number*Browsing.Capacity;
    else if (Page==EFieldPage::Notes) NotesOffset=Number*Browsing.Capacity;
    else return;
    Show(Page,TargetRow);
}

bool SWayfinderMenu::BrowseKey(FKey Key,bool Repeat)
{
    const bool Older=Key==EKeys::PageDown || Key==EKeys::Gamepad_RightShoulder;
    const bool Newer=Key==EKeys::PageUp || Key==EKeys::Gamepad_LeftShoulder;
    if (Older || Newer)
    {
        const int32 Number=Browsing.Current()+(Older ? 1 : -1);
        if (!Repeat && Number>=0 && Number<=Browsing.Last())
            TurnPage(Number,Browsing.MatchRow(Number,Focus));
    }
    else if (Key==EKeys::Home) TurnPage(0,Browsing.FirstRow);
    else if (Key==EKeys::End)
        TurnPage(Browsing.Last(),Browsing.FirstRow+Browsing.Visible(Browsing.Last())-1);
    else return false;
    return true;
}

void SWayfinderMenu::ReadNotes()
{
    if (NotesReady || ReadCancel) return;
    const FString Folder=Session->Preferences->Directory()/TEXT("Notes-v1");
    ReadCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
    Async(EAsyncExecution::ThreadPool,[Folder,Weak,Stop=ReadCancel,Version=Generation]{
        TArray<FString> Names;
        constexpr int32 Limit=32768;
        auto Sort=[&]{
            Names.Sort([](const FString& A,const FString& B){ return A>B; });
            if (Names.Num()>Limit) Names.SetNum(Limit,EAllowShrinking::No);
        };
        bool Limited=false;
        IFileManager::Get().IterateDirectory(*Folder,[&](const TCHAR* Path,bool Directory){
            if (Stop->load()) return false;
            if (Directory) return true;
            FString Leaf=FPaths::GetCleanFilename(Path);
            if (Leaf.StartsWith(TEXT("Note_")) && Leaf.EndsWith(TEXT(".txt")))
            {
                Names.Add(MoveTemp(Leaf));
                if (Names.Num()>Limit) Limited=true;
                if (Names.Num()>=Limit*2) Sort();
            }
            return true;
        });
        if (Stop->load()) return;
        Sort();
        FString Last=Names.IsEmpty() ? FString() : FieldJournal::ReadLatest(Folder,Names[0]);
        TArray<int32> Wildlife,Weather;
        for (int32 I=0;I<Names.Num();++I)
        {
            if (Stop->load()) return;
            if (Names[I].EndsWith(TEXT(".wildlife.txt"))) Wildlife.Add(I);
            else if (Names[I].EndsWith(TEXT(".conditions.txt"))) Weather.Add(I);
        }
        AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Version,Limited,Last=MoveTemp(Last),Names=MoveTemp(Names),
            Wildlife=MoveTemp(Wildlife),Weather=MoveTemp(Weather)]() mutable {
            auto Menu=Weak.Pin();
            if (!Menu || Stop->load() || Menu->Generation!=Version || !Menu->Session->HUD.IsValid() ||
                !Menu->Session->HUD->IsFieldMenuOpen()) return;
            Menu->ReadCancel.Reset();
            Menu->NoteFiles=MoveTemp(Names);
            Menu->Sightings=MoveTemp(Wildlife);
            Menu->Conditions=MoveTemp(Weather);
            Menu->Latest=MoveTemp(Last);
            Menu->NotesReady=true;
            Menu->LimitedNotes=Limited;
            Menu->Show(Menu->Page,Menu->Page==EFieldPage::Notes ? 0 : Menu->Focus);
        });
    });
}

namespace FieldJournal
{
static TSharedRef<STextBlock> Words(const FString& S,FName Face,int32 Size,FLinearColor Tint,int32 Tracking=0)
{
    auto Type=FCoreStyle::GetDefaultFontStyle(Face,Size);
    Type.LetterSpacing=Tracking;
    return SNew(STextBlock).Text(FText::FromString(S)).ColorAndOpacity(Tint).Font(Type)
        .WrapTextAt(516).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
        .LineHeightPercentage(1.12f);
}

static TSharedRef<SWidget> Fit(const TSharedRef<SWidget>& Content)
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        .HAlign(HAlign_Left).VAlign(VAlign_Top)[ Content ];
}
}

void SWayfinderMenu::NotePage(const FString& Section,const FString& Heading,const FString& Body,FDateTime When,bool IsPlace)
{
    using namespace FieldJournal;
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const bool Contrast=Session->Preferences->Options.HighContrast;
    const auto Paper=Contrast ? FLinearColor::Black : Colour(242,232,205);
    const auto Ink=Contrast ? FLinearColor::White : Colour(27,56,59);
    const auto Rust=Contrast ? Session->HUD->Brass : Colour(132,61,37);
    const FString Date=When.GetTicks()>0 ? When.ToString(TEXT("%d   /   %m   /   %Y      %H:%M UTC")) : FString(TEXT("Undated"));
    // Fit only the handwriting area. Even a full entry without spaces must
    // leave the date and book controls at their normal reading size.
    const auto Writing=Words(Body,"Regular",Body.Len()>110 ? 19 : 22,Ink);
#if WITH_EDITOR
    ReviewBody=Writing;
#endif
    Folio=SNew(SBorder).BorderImage(White).BorderBackgroundColor(Session->HUD->SlateSea).Padding(FMargin(9,4,4,6))
        .Visibility(EVisibility::HitTestInvisible)
        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Paper).Padding(FMargin(46,40))
            [ SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [ Words(Section,"Bold",12,Rust,185) ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,17,0,18)
                [ SNew(SBox).MaxDesiredHeight(104)[ Fit(Words(Heading,"Light",29,Ink)) ] ]
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(SBox).HeightOverride(1)
                    [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.CopyWithNewOpacity(.4f)).Padding(0) ] ]
                + SVerticalBox::Slot().Padding(0,30,0,22)
                [ Fit(Writing) ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                [ SNew(SBox).HeightOverride(1)
                    [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.CopyWithNewOpacity(.4f)).Padding(0) ] ]
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot()[ Words(IsPlace ? TEXT("RECORDED") : TEXT("MODIFIED"),"Bold",11,Rust,145) ]
                    + SHorizontalBox::Slot().AutoWidth()[ Words(Date,"Regular",12,Ink,40) ] ] ] ];
}

#if WITH_EDITOR
bool SWayfinderMenu::ReviewNotePage(const FString& Expected) const
{
    const auto Writing=ReviewBody.Pin();
    return (Page==EFieldPage::Read || Page==EFieldPage::SurveyNote) && Folio && Writing &&
        !Expected.IsEmpty() && Writing->GetText().ToString().Equals(Expected,ESearchCase::CaseSensitive);
}
#endif

void SWayfinderMenu::Journal()
{
    using namespace FieldJournal;
    auto* PC=Session->PC.Get();
    auto* Island=Session->Island();
    if (!Session->Preferences.IsValid() || !Island || !Session->IsReady() || !PC->PlayerCameraManager) return;
    const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
    const auto Sample=Island->SampleEnvironment(View.Location);
    if (!Sample.bValid) return;
    const int32 Bearing=FMath::RoundToInt(FRotator::ClampAxis(View.Rotation.Yaw))%360;
    const TCHAR* Points[]={TEXT("North"),TEXT("Northeast"),TEXT("East"),TEXT("Southeast"),
        TEXT("South"),TEXT("Southwest"),TEXT("West"),TEXT("Northwest")};
    const FString Wind=FString::Printf(TEXT("Wind   %.1f m/s"),Sample.Wind.Size());
    const FString Rain=FString::Printf(TEXT("Rain intensity   %.0f%%"),Sample.Rain*100.f);
    const FString Angle=FString::Printf(TEXT("%03d°    %s"),Bearing,Points[((Bearing+22)/45)%8]);
    const FString Observation=FString::Printf(TEXT("Windward   ·   %03d°   ·   Wind %.1f m/s   ·   Rain %.0f%%"),Bearing,Sample.Wind.Size(),Sample.Rain*100.f);
    Add(TEXT("Record conditions"),[this,Observation]{
        DraftNote=Observation;
        NoteError.Reset();
        Show(EFieldPage::Write);
        Choose(0);
    });
    Rows.Last().Hint=TEXT("Start a private field note with the bearing, wind and rain shown here.");
    ReadNotes();
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const bool Contrast=Session->Preferences->Options.HighContrast;
    const auto Paper=Contrast ? FLinearColor::Black : Colour(242,232,205);
    const auto Ink=Contrast ? FLinearColor::White : Colour(27,56,59);
    const auto Rust=Contrast ? Session->HUD->Brass : Colour(132,61,37);
    auto Rule=[&](){
        return SNew(SBox).HeightOverride(1)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.CopyWithNewOpacity(.36f)).Padding(0) ];
    };
    const FString Date=FDateTime::UtcNow().ToString(TEXT("%d   /   %m   /   %Y      %H:%M UTC"));
    Folio=SNew(SBorder).BorderImage(White).BorderBackgroundColor(Session->HUD->SlateSea).Padding(FMargin(9,4,4,6))
        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Paper).Padding(FMargin(46,40))
            [ SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot()[ Words(TEXT("WINDWARD"),"Bold",12,Rust,185) ]
                    + SHorizontalBox::Slot().AutoWidth()[ Words(Date,"Regular",12,Ink,40) ] ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,13)[ Rule() ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,15)
                [ Words(TEXT("Field observations"),"Light",30,Ink) ]
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,32,0)[ SNew(SBearing,float(Bearing),Ink,Rust) ]
                    + SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [ SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()[ Words(Angle,"Bold",19,Rust) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,12,0,6)[ Words(Wind,"Regular",16,Ink) ]
                        + SVerticalBox::Slot().AutoHeight()[ Words(Rain,"Regular",16,Ink) ] ] ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,20)[ Rule() ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
                [ Words(Latest.IsEmpty() ? TEXT("FIELD NOTES") : TEXT("LATEST FIELD NOTE"),"Bold",11,Rust,150) ]
                + SVerticalBox::Slot()
                [ Fit(Words(Latest.IsEmpty() ? TEXT("Write your first entry in Field notes.") : Latest,"Italic",16,Ink)) ]
                + SVerticalBox::Slot().AutoHeight()[ Rule() ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)
                [ Words(TEXT("Readings at opening     ·     Notes from all journeys"),"Regular",12,Ink) ]
            ] ];
}
